#!/usr/bin/env python3
"""Checks native libraries built against the extension SDK in the official Godot editor.

Packages the SDK and builds the example library and the libraries in
samples/engine-tests/native/ against it for the editor and template_debug, after checking
that the build refuses godot-cpp options the ABI id covers and codegen from another
react-native-godot. It links the example library, rn-provider and rn-consumer, which derives
from rn-provider's class, reads its codegen spec and includes a header of rn-provider's that
includes an engine header rn-provider maps, into a copy of samples/view-text in
artifacts/extension-libraries/ that has the extension installed, and copies in rn_wrong_abi,
built with another ABI id, and rn_missing_entry, which lacks an entry point, past
autolinking's checks. There, the editor runs the component-registry and native-module-interop
smokes, which mount the example library's component and call its TurboModule, and so does a
debug export made with the official template. Every run must skip rn_wrong_abi and
rn_missing_entry with errors that name them, initialize rn-provider before rn-consumer at
every level from CORE, and uninitialize them in reverse. Build the extension's editor and
template_debug targets first with scripts/build_extension.sh. GODOT_EDITOR picks the editor,
which defaults to the one scripts/fetch_godot_release.sh fetches. JOBS sets how many compiles
run at once (8 by default).
"""
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

from check_baseline_log import validate_log

REPO_ROOT = Path(__file__).resolve().parents[1]
SAMPLE = REPO_ROOT / "samples/view-text"
PROJECT = REPO_ROOT / "artifacts/extension-libraries"
LOGS = REPO_ROOT / "artifacts/extension-libraries-logs"
SDK = REPO_ROOT / "extension/sdk"
TEMPLATE = REPO_ROOT / "artifacts/godot-release/templates/linux_debug.x86_64"
NATIVE = REPO_ROOT / "samples/engine-tests/native"
EXAMPLE = REPO_ROOT / "samples/libraries/react-native-godot-example/godot/rn_godot_example"
# Built in this order, as rn-consumer links against rn-provider.
LIBRARIES = {
    "react-native-godot-example": EXAMPLE,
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
TARGETS = ("editor", "template_debug")
SMOKES = [SAMPLE / "smoke/tests" / name / "smoke_test.json" for name in ("component_registry", "native_module_interop")]
ENTRY = "godot.entry"
IMPORT_ATTEMPTS = 3


def godot_editor() -> str:
    if "GODOT_EDITOR" in os.environ:
        return os.environ["GODOT_EDITOR"]
    fetched = subprocess.run([str(REPO_ROOT / "scripts/fetch_godot_release.sh")], check=True, capture_output=True, text=True)
    return fetched.stdout.splitlines()[-1]


def attempt(name: str, command: list[str], cwd: Path = PROJECT, env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    result = subprocess.run(command, cwd=cwd, env=env, capture_output=True, text=True, timeout=900)
    (LOGS / f"{name}.log").write_text(result.stdout + result.stderr, encoding="utf-8")
    return result


def run(name: str, command: list[str], cwd: Path = PROJECT, env: dict[str, str] | None = None) -> str:
    result = attempt(name, command, cwd, env)
    if result.returncode != 0:
        sys.exit(f"{name} exited with {result.returncode}; see {LOGS / name}.log")
    return result.stdout + result.stderr


def abi_id(target: str) -> str:
    header = (SDK / f"extension/build/abi.linux.{target}.x86_64/react_native_abi.h").read_text(encoding="utf-8")
    return re.search(r'#define RN_ABI_ID "(\w+)"', header).group(1)


def scons(target: str, *arguments: str) -> list[str]:
    return ["scons", f"-j{os.environ.get('JOBS', '8')}", f"react_native_sdk={SDK}", f"target={target}", "platform=linux", "arch=x86_64", *arguments]


def check_refusal(name: str, command: list[str], cwd: Path, environment: dict[str, str], message: str) -> None:
    result = attempt(name, command, cwd, environment)
    if result.returncode == 0 or message not in result.stdout + result.stderr:
        sys.exit(f"{name} wasn't refused with {message!r}; see {LOGS / name}.log")


def build_libraries() -> None:
    run("sdk", [str(REPO_ROOT / "scripts/package_extension_sdk.sh")], cwd=REPO_ROOT)
    # These libraries don't install react-native-godot, which runs their codegen, or the
    # libraries they depend on.
    environment = os.environ | {"NODE_PATH": os.pathsep.join([str(REPO_ROOT / "packages"), str(NATIVE)])}
    check_refusal("refuse-option", scons("editor", "use_hot_reload=yes"), EXAMPLE, environment, "React Native's ABI id covers these godot-cpp options")
    codegen = ["node", str(SDK / "library_codegen.cjs"), str(EXAMPLE.parents[1]), str(LOGS / "refused-codegen"), "0.0.0-other"]
    check_refusal("refuse-codegen", codegen, REPO_ROOT, environment, "but the SDK is 0.0.0-other")
    for name, directory in LIBRARIES.items():
        for target in TARGETS:
            run(f"build-{name}-{target}", scons(target), cwd=directory, env=environment)


def copy_sample() -> None:
    shutil.rmtree(PROJECT, ignore_errors=True)
    shutil.copytree(SAMPLE, PROJECT, symlinks=True, ignore=lambda directory, names: [name for name in names if directory == str(SAMPLE) and name in {".godot", "dist"}])
    for link in (PROJECT / "node_modules").iterdir():
        if link.is_symlink():
            target = (SAMPLE / "node_modules" / link.name).resolve()
            link.unlink()
            link.symlink_to(os.path.relpath(target, link.parent))
    package = PROJECT / "package.json"
    manifest = json.loads(package.read_text(encoding="utf-8"))
    for name in LINKED_PACKAGES:
        manifest["dependencies"][name] = "file:" + os.path.relpath(NATIVE / name, PROJECT)
        (PROJECT / "node_modules" / name).symlink_to(os.path.relpath(NATIVE / name, PROJECT / "node_modules"))
    package.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    shutil.copy2(REPO_ROOT / "scripts/consumer_export_presets.cfg", PROJECT / "export_presets.cfg")
    settings = PROJECT / "project.godot"
    settings.write_text(settings.read_text(encoding="utf-8").replace("[react_native]\n", f'[react_native]\n\ndev_server/entry="{ENTRY}"\n'), encoding="utf-8")
    subprocess.run([sys.executable, str(REPO_ROOT / "scripts/install_extension.py"), str(PROJECT)], check=True)


def feature_tag(binary: Path) -> str:
    _, platform, target, arch, _ = binary.name.split(".")
    return ".".join([platform, target.removeprefix("template_"), arch])


# Autolinking refuses these libraries, which React Native must also skip as it loads them.
def copy_unlinked_libraries() -> None:
    extension = PROJECT / "addons/react_native/react_native.gdextension"
    text = extension.read_text(encoding="utf-8")
    for name in UNLINKED_LIBRARIES:
        for binary in sorted((NATIVE / name / "godot/bin").glob(f"lib{name}.*")):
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


def wrong_abi_error(target: str) -> str:
    return (
        "ERROR: React Native skipped the native library rn_wrong_abi: it was built for React Native ABI 0, "
        f"but this build's ABI is {abi_id(target)}. Rebuild it against this release's SDK."
    )


MISSING_ENTRY_ERROR = "ERROR: React Native skipped the native library rn_missing_entry: it has no React Native library entry points. Build it with ReactNativeLibrary."


def level_failures(lines: list[str]) -> list[str]:
    events = [match.groups() for match in map(LEVEL_LINE.match, lines) if match]
    levels = [level for library, event, level in events if library == "rn_provider" and event == "initialized"]
    expected = [(library, "initialized", level) for level in levels for library in ("rn_provider", "rn_consumer")]
    expected += [(library, "uninitialized", level) for level in reversed(levels) for library in ("rn_consumer", "rn_provider")]
    failures = []
    if levels[:3] != ["0", "1", "2"]:
        failures.append(f"rn_provider initialized at levels {', '.join(levels)}, not at CORE, SERVERS and SCENE first")
    if events != expected:
        failures.append("rn_provider and rn_consumer didn't initialize in that order and uninitialize in reverse:\n  " + "\n  ".join(" ".join(event) for event in events))
    return failures


def check_smoke(name: str, command: list[str], smoke: dict, target: str, cwd: Path = PROJECT) -> None:
    result = attempt(name, command, cwd)
    output = result.stdout + result.stderr
    lines = output.splitlines()
    errors = [wrong_abi_error(target), MISSING_ENTRY_ERROR]
    allowlist = LOGS / f"{name}.allowlist"
    allowlist.write_text((REPO_ROOT / smoke["allowlist"]).read_text(encoding="utf-8") + "\n" + "".join(re.escape(error) + "\n" for error in errors), encoding="utf-8")
    failures = validate_log(output, allowlist, result.returncode, smoke["id"])
    failures += [f"missing: {line}" for line in errors + CONSUMER_LINES if line not in lines]
    failures += level_failures(lines)
    if failures:
        sys.exit(f"{name} failed; see {LOGS}/{name}.log\n" + "\n".join(failures))


# Official templates take no scene on the command line, so each smoke exports as the main scene.
def check_export(editor: str, smoke: dict) -> None:
    settings = PROJECT / "project.godot"
    settings.write_text(re.sub(r'run/main_scene=".*"', f'run/main_scene="{smoke["scene"]}"', settings.read_text(encoding="utf-8")), encoding="utf-8")
    game = LOGS / f"export-{smoke['id']}/game.x86_64"
    shutil.rmtree(game.parent, ignore_errors=True)
    game.parent.mkdir()
    run(f"export-{smoke['id']}-build", [editor, "--headless", "--path", ".", "--export-debug", "Linux", str(game)])
    for library in ("libreact_native", "librn_godot_example", "librn_provider", "librn_consumer", "librn_wrong_abi", "librn_missing_entry"):
        if not (game.parent / f"{library}.linux.template_debug.x86_64.so").is_file():
            sys.exit(f"The export doesn't hold {library}.linux.template_debug.x86_64.so")
    check_smoke(f"export-{smoke['id']}", [str(game), "--headless"], smoke, "template_debug", game.parent)


def main() -> int:
    editor = godot_editor()
    LOGS.mkdir(parents=True, exist_ok=True)
    build_libraries()
    copy_sample()
    environment = os.environ | {"GODOT_EDITOR": editor}
    run("autolink", ["npx", "react-native", "autolink-godot"], env=environment)
    copy_unlinked_libraries()
    import_project(editor)
    run("bundle", ["npm", "run", "build:godot"], env=environment)
    smokes = [json.loads(path.read_text(encoding="utf-8")) for path in SMOKES]

    for smoke in smokes:
        check_smoke(f"editor-{smoke['id']}", [editor, "--headless", "--path", ".", smoke["scene"]], smoke, "editor")

    presets = PROJECT / "export_presets.cfg"
    presets.write_text(presets.read_text(encoding="utf-8").replace('custom_template/debug=""', f'custom_template/debug="{TEMPLATE}"'), encoding="utf-8")
    for smoke in smokes:
        check_export(editor, smoke)
    print("Native libraries built against the extension SDK passed their checks.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
