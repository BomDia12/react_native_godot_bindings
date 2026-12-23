#!/usr/bin/env python3
"""Checks native libraries built against the extension SDK in the official Godot editor.

Packages the SDK and builds the example library and the libraries in
tests/native-libraries/ against it for each target extension/bin holds, after checking
that the build refuses godot-cpp options the ABI id covers and codegen from another
godot-react-native. It links the example library, rn-provider and rn-consumer, which derives
from rn-provider's class, reads its codegen spec and includes a header of rn-provider's that
includes an engine header rn-provider's build maps to godot-cpp by its name, into a copy of tests/view-text in
artifacts/extension-libraries/ that has the extension installed, and copies in rn_wrong_abi,
built with another ABI id, and rn_missing_entry, which lacks an entry point, past
autolinking's checks. There, the editor opens the project and runs the component-registry and
native-module-interop smokes, which mount the example library's component and call its TurboModule, and so does a
debug export made with the official template, installed as Godot's default template, which
must not warn about custom templates. Every run must skip rn_wrong_abi and
rn_missing_entry with errors that name them, initialize rn-provider before rn-consumer at
every level from CORE, and uninitialize them in reverse. Build at least the extension's
editor and template_debug targets first with scripts/build_extension.sh. GODOT_EDITOR picks
the editor, which defaults to the one scripts/fetch_godot_release.sh fetches. JOBS sets how
many compiles run at once (8 by default).

With --asan, the libraries build with asan=yes against the AddressSanitizer editor library
that scripts/build_extension.sh editor --asan writes into extension/bin/asan/, with the pinned
clang, and only the editor runs them: no official template carries a sanitizer runtime.
GODOT_EDITOR must then name an editor that loads that library, with clang's ASan runtime.

With --platform windows, it checks the Windows binaries. Linux builds the libraries for them
with --build-only, and Windows, where the pinned toolchain doesn't run, checks those with
--prebuilt.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path

from check_baseline_log import validate_log
from godot_release import release_editor
from smoke_manifest import SmokeManifest, load_manifest

REPO_ROOT = Path(__file__).resolve().parents[1]
SAMPLE = REPO_ROOT / "tests/view-text"
PROJECT = REPO_ROOT / "artifacts/extension-libraries"
LOGS = REPO_ROOT / "artifacts/extension-libraries-logs"
SDK = REPO_ROOT / "extension/sdk"
TEMPLATES = REPO_ROOT / "artifacts/godot-release/templates"
NATIVE = REPO_ROOT / "tests/native-libraries"
EXAMPLE = REPO_ROOT / "samples/libraries/godot-react-native-example/godot/rn_godot_example"
# Built in this order, as rn-consumer links against rn-provider.
LIBRARIES = {
    "godot-react-native-example": EXAMPLE,
    "rn-provider": NATIVE / "rn-provider/godot/rn_provider",
    "rn-consumer": NATIVE / "rn-consumer/godot/rn_consumer",
    "rn_wrong_abi": NATIVE / "rn_wrong_abi",
    "rn_missing_entry": NATIVE / "rn_missing_entry",
}
LINKED_PACKAGES = ("rn-provider", "rn-consumer")
UNLINKED_LIBRARIES = ("rn_wrong_abi", "rn_missing_entry")
LEVEL_LINE = re.compile(r"^(rn_provider|rn_consumer) (initialized|uninitialized) at level (\d)$")
CONSUMER_LINES = [
    "rn_consumer made an RNConsumerNode that is an RNProviderNode: yes, and provides 42",
    "rn_consumer read the default size 7 from rn_provider's spec",
    "rn_consumer made a Timer through rn_provider",
]
SUFFIXES = {"linux": ".so", "android": ".so", "windows": ".dll"}
EXPORT_PRESETS = {"linux": "Linux", "windows": "Windows Desktop"}
EXPORT_TEMPLATES = {"linux": "linux_debug.x86_64", "windows": "windows_debug_x86_64.exe"}
EXPORTED_GAMES = {"linux": "game.x86_64", "windows": "game.exe"}
TARGETS = ("editor", "template_debug", "template_release")
SMOKES = [SAMPLE / "smoke/tests" / name / "smoke_test.json" for name in ("component_registry", "native_module_interop")]
ENTRY = "godot.entry"
IMPORT_ATTEMPTS = 3


def baseline_pin(name: str) -> str:
    return re.search(rf"^{name}=(\S+)$", (REPO_ROOT / "baseline.env").read_text(encoding="utf-8"), re.MULTILINE).group(1)


@dataclass(frozen=True)
class Build:
    asan: bool = False
    platform: str = "linux"
    arch: str = "x86_64"

    @property
    def extension_bin(self) -> Path:
        return REPO_ROOT / "extension/bin" / ("asan" if self.asan else "")

    def react_native_binary(self, target: str) -> Path:
        return self.extension_bin / self.binary_name("react_native", target)

    def binary_name(self, library: str, target: str) -> str:
        return f"lib{library}.{self.platform}.{target}.{self.arch}{SUFFIXES[self.platform]}"

    @property
    def targets(self) -> tuple[str, ...]:
        return tuple(target for target in TARGETS if self.react_native_binary(target).is_file())

    @property
    def required_targets(self) -> tuple[str, ...]:
        return ("editor",) if self.asan else ("editor", "template_debug")

    # The Windows binaries load the DLLs of MinGW's C++ runtime.
    @property
    def extension_files(self) -> list[Path]:
        runtime = [file for file in self.extension_bin.glob("*.dll") if not file.name.startswith("libreact_native.")] if self.platform == "windows" else []
        return [self.react_native_binary(target) for target in self.targets] + runtime

    def scons(self, target: str, *arguments: str) -> list[str]:
        command = ["scons", f"-j{os.environ.get('JOBS', '8')}", f"react_native_sdk={SDK}", f"target={target}", f"platform={self.platform}", f"arch={self.arch}"]
        if self.asan:
            command.append("asan=yes")
        if self.platform == "android":
            command.append("ndk_version=" + baseline_pin("ANDROID_NDK_VERSION"))
        if self.platform == "windows":
            command += ["use_mingw=yes", "use_llvm=yes", f"mingw_prefix={REPO_ROOT / 'artifacts/llvm-mingw'}"]
        return command + list(arguments)

    # The pinned clang where it is installed, as scripts/build_extension.sh picks it.
    def environment(self) -> dict[str, str]:
        if not self.asan:
            return {}
        version = baseline_pin("CLANG_VERSION")
        suffix = f"-{version}" if shutil.which(f"clang-{version}") else ""
        return {"CC": f"clang{suffix}", "CXX": f"clang++{suffix}"}

    def abi_id(self, target: str) -> str:
        return re.search(rb"RN_ABI_ID=(\w+)", self.react_native_binary(target).read_bytes()).group(1).decode()

    # ReactNativeLibrary writes ASan builds into asan/, which rn_missing_entry's own build doesn't.
    def library_binary(self, name: str, target: str) -> Path:
        directory = NATIVE / name / "godot/bin"
        candidates = [directory / "asan", directory] if self.asan else [directory]
        return next(path for path in (candidate / self.binary_name(name, target) for candidate in candidates) if path.is_file())


def attempt(name: str, command: list[str], cwd: Path = PROJECT, env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    LOGS.mkdir(parents=True, exist_ok=True)
    result = subprocess.run(command, cwd=cwd, env=env, capture_output=True, encoding="utf-8", errors="replace", timeout=900)
    (LOGS / f"{name}.log").write_text(result.stdout + result.stderr, encoding="utf-8")
    return result


def run(name: str, command: list[str], cwd: Path = PROJECT, env: dict[str, str] | None = None) -> str:
    result = attempt(name, command, cwd, env)
    if result.returncode != 0:
        sys.exit(f"{name} exited with {result.returncode}; see {LOGS / name}.log")
    return result.stdout + result.stderr


def check_refusal(name: str, command: list[str], cwd: Path, environment: dict[str, str], message: str) -> None:
    result = attempt(name, command, cwd, environment)
    if result.returncode == 0 or message not in result.stdout + result.stderr:
        sys.exit(f"{name} wasn't refused with {message!r}; see {LOGS / name}.log")


def build_libraries(*builds: Build) -> None:
    run("sdk", [str(REPO_ROOT / "scripts/package_extension_sdk.sh")], cwd=REPO_ROOT)
    # These libraries don't install godot-react-native, which runs their codegen, or the
    # libraries they depend on.
    build = builds[0]
    environment = os.environ | build.environment() | {"NODE_PATH": os.pathsep.join([str(REPO_ROOT / "packages"), str(NATIVE)])}
    check_refusal("refuse-option", build.scons("editor", "use_hot_reload=yes"), EXAMPLE, environment, "React Native's ABI id covers these godot-cpp options")
    codegen = ["node", str(SDK / "library_codegen.cjs"), str(EXAMPLE.parents[1]), str(LOGS / "refused-codegen"), "0.0.0-other"]
    check_refusal("refuse-codegen", codegen, REPO_ROOT, environment, "but the SDK is 0.0.0-other")
    for name, directory in LIBRARIES.items():
        for build in builds:
            for target in build.targets:
                run(f"build-{name}-{build.platform}-{target}", build.scons(target), cwd=directory, env=environment)


def copy_sample(*builds: Build) -> None:
    shutil.rmtree(PROJECT, ignore_errors=True)
    shutil.copytree(SAMPLE, PROJECT, symlinks=True, ignore=lambda directory, names: [name for name in names if directory == str(SAMPLE) and name in {".godot", "dist"}])
    for link in (PROJECT / "node_modules").iterdir():
        if link.is_symlink():
            target = (SAMPLE / "node_modules" / link.name).resolve()
            link.unlink()
            link.symlink_to(os.path.relpath(target, link.parent), target_is_directory=True)
    package = PROJECT / "package.json"
    manifest = json.loads(package.read_text(encoding="utf-8"))
    for name in LINKED_PACKAGES:
        manifest["dependencies"][name] = "file:" + os.path.relpath(NATIVE / name, PROJECT)
        (PROJECT / "node_modules" / name).symlink_to(os.path.relpath(NATIVE / name, PROJECT / "node_modules"), target_is_directory=True)
    package.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    shutil.copy2(REPO_ROOT / "scripts/consumer_export_presets.cfg", PROJECT / "export_presets.cfg")
    settings = PROJECT / "project.godot"
    settings.write_text(settings.read_text(encoding="utf-8").replace("[react_native]\n", f'[react_native]\n\ndev_server/entry="{ENTRY}"\n'), encoding="utf-8")
    # Autolinking needs a library binary for each libreact_native binary the project holds.
    with tempfile.TemporaryDirectory() as binaries:
        for binary in (file for build in builds for file in build.extension_files):
            (Path(binaries) / binary.name).symlink_to(binary)
        subprocess.run(["node", str(REPO_ROOT / "scripts/install_extension.cjs"), str(PROJECT), "--bin", binaries], check=True)


def feature_tag(binary: Path) -> str:
    _, platform, target, arch, _ = binary.name.split(".")
    return ".".join([platform, target.removeprefix("template_"), arch])


# Autolinking refuses these libraries, which React Native must also skip as it loads them.
def copy_unlinked_libraries(*builds: Build) -> None:
    extension = PROJECT / "addons/react_native/react_native.gdextension"
    text = extension.read_text(encoding="utf-8")
    for name in UNLINKED_LIBRARIES:
        for binary in (build.library_binary(name, target) for build in builds for target in build.targets):
            shutil.copy2(binary, PROJECT / "addons/react_native/bin" / binary.name)
            text = re.sub(rf"^({re.escape(feature_tag(binary))} = \{{.*)\}}$", rf'\1, "bin/{binary.name}": ""}}', text, flags=re.MULTILINE)
    extension.write_text(text, encoding="utf-8")
    settings = PROJECT / "project.godot"
    names = "".join(f', "{name}"' for name in UNLINKED_LIBRARIES)
    settings.write_text(re.sub(r"^(native_libraries=PackedStringArray\(.*)\)$", rf"\1{names})", settings.read_text(encoding="utf-8"), flags=re.MULTILINE), encoding="utf-8")


def import_project(editor: str) -> None:
    # Godot's documentation thread can crash an --import run as it quits.
    for _ in range(IMPORT_ATTEMPTS):
        if attempt("import", [editor, "--headless", "--editor", "--import", "--path", "."]).returncode == 0:
            return
    sys.exit(f"Importing the project failed {IMPORT_ATTEMPTS} times; see {LOGS}/import.log")


def prepare_project(editor: str, *builds: Build) -> None:
    copy_sample(*builds)
    environment = os.environ | {"GODOT_EDITOR": editor}
    run("autolink", [shutil.which("npx"), "react-native", "autolink-godot"], env=environment)
    copy_unlinked_libraries(*builds)
    import_project(editor)
    run("bundle", [shutil.which("npm"), "run", "build:godot"], env=environment)


def wrong_abi_error(build: Build, target: str) -> str:
    return (
        "ERROR: React Native skipped the native library rn_wrong_abi: it was built for React Native ABI 0, "
        f"but this build's ABI is {build.abi_id(target)}. Rebuild it against this release's SDK."
    )


MISSING_ENTRY_ERROR = "ERROR: React Native skipped the native library rn_missing_entry: it has no React Native library entry points. Build it with ReactNativeLibrary."


def skipped_library_errors(build: Build, target: str) -> list[str]:
    return [wrong_abi_error(build, target), MISSING_ENTRY_ERROR]


def level_failures(build: Build, lines: list[str]) -> list[str]:
    events = [match.groups() for match in map(LEVEL_LINE.match, lines) if match]
    levels = [level for library, event, level in events if library == "rn_provider" and event == "initialized"]
    expected = [(library, "initialized", level) for level in levels for library in ("rn_provider", "rn_consumer")]
    # Godot prints to stdout while it quits, which Android discards.
    if build.platform != "android":
        expected += [(library, "uninitialized", level) for level in reversed(levels) for library in ("rn_consumer", "rn_provider")]
    failures = []
    if levels[:3] != ["0", "1", "2"]:
        failures.append(f"rn_provider initialized at levels {', '.join(levels)}, not at CORE, SERVERS and SCENE first")
    if events != expected:
        failures.append("rn_provider and rn_consumer didn't initialize in that order and uninitialize in reverse:\n  " + "\n  ".join(" ".join(event) for event in events))
    return failures


# Windows loads a copy of the extension only here.
def check_editor(build: Build, editor: str) -> None:
    result = attempt("editor-open", [editor, "--headless", "--editor", "--quit", "--path", "."])
    lines = (result.stdout + result.stderr).splitlines()
    expected = [wrong_abi_error(build, "editor"), MISSING_ENTRY_ERROR]
    failures = [] if result.returncode == 0 else [f"exited with {result.returncode}"]
    failures += [f"unexpected: {line}" for line in lines if "ERROR:" in line and line not in expected]
    failures += [f"missing: {line}" for line in expected + CONSUMER_LINES if line not in lines]
    failures += level_failures(build, lines)
    if failures:
        sys.exit(f"Opening the editor failed; see {LOGS}/editor-open.log\n" + "\n".join(failures))


def check_smoke(build: Build, name: str, command: list[str], smoke: SmokeManifest, target: str, cwd: Path = PROJECT) -> None:
    result = attempt(name, command, cwd)
    check_smoke_output(build, name, result.stdout + result.stderr, result.returncode, smoke, target)


def check_smoke_output(build: Build, name: str, output: str, exit_code: int, smoke: SmokeManifest, target: str) -> None:
    lines = output.splitlines()
    errors = skipped_library_errors(build, target)
    allowlist = LOGS / f"{name}.allowlist"
    expected = (REPO_ROOT / smoke.allowlist).read_text(encoding="utf-8") if smoke.allowlist else ""
    allowlist.write_text(expected + "\n" + "".join(re.escape(error) + "\n" for error in errors), encoding="utf-8")
    failures = validate_log(output, allowlist, exit_code, smoke.id)
    failures += [f"missing: {line}" for line in errors + CONSUMER_LINES if line not in lines]
    failures += level_failures(build, lines)
    if failures:
        sys.exit(f"{name} failed; see {LOGS}/{name}.log\n" + "\n".join(failures))


# Installs the official template where Godot looks for its default templates, so exports
# use it as in a project without custom templates.
def install_default_template(build: Build) -> dict[str, str]:
    data = LOGS / "data"
    version = (TEMPLATES / "version.txt").read_text(encoding="utf-8").strip()
    installed = data / ("Godot" if build.platform == "windows" else "godot") / "export_templates" / version
    installed.mkdir(parents=True, exist_ok=True)
    shutil.copy2(TEMPLATES / EXPORT_TEMPLATES[build.platform], installed)
    return os.environ | {"APPDATA" if build.platform == "windows" else "XDG_DATA_HOME": str(data)}


# Official templates take no scene on the command line, so each smoke exports as the main scene.
def check_export(build: Build, editor: str, smoke: SmokeManifest, environment: dict[str, str]) -> None:
    settings = PROJECT / "project.godot"
    settings.write_text(re.sub(r'run/main_scene=".*"', f'run/main_scene="{smoke.scene}"', settings.read_text(encoding="utf-8")), encoding="utf-8")
    game = LOGS / f"export-{smoke.id}" / EXPORTED_GAMES[build.platform]
    shutil.rmtree(game.parent, ignore_errors=True)
    game.parent.mkdir()
    output = run(f"export-{smoke.id}-build", [editor, "--headless", "--path", ".", "--export-debug", EXPORT_PRESETS[build.platform], str(game)], env=environment)
    if "RN_AUTOLINKING" in output:
        sys.exit(f"The export warned about custom templates; see {LOGS}/export-{smoke.id}-build.log")
    for name in ("react_native", "rn_godot_example", "rn_provider", "rn_consumer", "rn_wrong_abi", "rn_missing_entry"):
        library = build.binary_name(name, "template_debug")
        if not (game.parent / library).is_file():
            sys.exit(f"The export doesn't hold {library}")
    check_smoke(build, f"export-{smoke.id}", [str(game), "--headless"], smoke, "template_debug", game.parent)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--asan", action="store_true", help="check libraries built against the AddressSanitizer editor library, in the editor only")
    parser.add_argument("--platform", choices=EXPORT_PRESETS, default="linux", help="the platform whose binaries to check")
    stage = parser.add_mutually_exclusive_group()
    stage.add_argument("--build-only", action="store_true", help="only build the libraries")
    stage.add_argument("--prebuilt", action="store_true", help="check libraries that --build-only built")
    arguments = parser.parse_args()
    build = Build(arguments.asan, arguments.platform)
    missing = [target for target in build.required_targets if target not in build.targets]
    if missing:
        sys.exit(f"{build.extension_bin} has no libreact_native binary for {', '.join(missing)}. Build it with scripts/build_extension.sh.")
    if not arguments.prebuilt:
        build_libraries(build)
    if arguments.build_only:
        return 0
    editor = str(release_editor())
    prepare_project(editor, build)
    check_editor(build, editor)
    smokes = [load_manifest(REPO_ROOT, path) for path in SMOKES]

    for smoke in smokes:
        check_smoke(build, f"editor-{smoke.id}", [editor, "--headless", "--path", ".", smoke.scene], smoke, "editor")
    if build.asan:
        print("Native libraries built against the extension SDK's AddressSanitizer build passed their checks in the editor.")
        return 0

    export_environment = install_default_template(build)
    for smoke in smokes:
        check_export(build, editor, smoke, export_environment)
    print("Native libraries built against the extension SDK passed their checks.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
