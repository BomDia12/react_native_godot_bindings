#!/usr/bin/env python3
"""Checks native libraries built against the extension SDK in the official Godot editor.

Packages the SDK, builds the example library and samples/engine-tests/native/rn_wrong_abi
against it for the editor and template_debug, and links both into a copy of samples/view-text
in artifacts/extension-libraries/ that has the extension installed. There, the editor runs
the component-registry and native-module-interop smokes, which mount the example library's
component and call its TurboModule, and so does a debug export made with the official
template. Every run must skip rn_wrong_abi with an error that names both ABI ids. Build the
extension's editor and template_debug targets first with scripts/build_extension.sh.
GODOT_EDITOR picks the editor, which defaults to the one scripts/fetch_godot_release.sh
fetches. JOBS sets how many compiles run at once (8 by default).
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
LIBRARIES = {
    "react-native-godot-example": REPO_ROOT / "samples/libraries/react-native-godot-example/godot/rn_godot_example",
    "rn-wrong-abi": REPO_ROOT / "samples/engine-tests/native/rn_wrong_abi",
}
WRONG_ABI_PACKAGE = REPO_ROOT / "samples/engine-tests/native/rn_wrong_abi"
TARGETS = ("editor", "template_debug")
SMOKES = [SAMPLE / "smoke/tests" / name / "smoke_test.json" for name in ("component_registry", "native_module_interop")]
ENTRY = "godot.entry"
IMPORT_ATTEMPTS = 3


def godot_editor() -> str:
    if "GODOT_EDITOR" in os.environ:
        return os.environ["GODOT_EDITOR"]
    fetched = subprocess.run([str(REPO_ROOT / "scripts/fetch_godot_release.sh")], check=True, capture_output=True, text=True)
    return next(line.removeprefix("GODOT_EDITOR=") for line in fetched.stdout.splitlines() if line.startswith("GODOT_EDITOR="))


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


def build_libraries() -> None:
    run("sdk", [str(REPO_ROOT / "scripts/package_extension_sdk.sh")], cwd=REPO_ROOT)
    # react-native-godot runs the libraries' codegen, and these libraries don't install it.
    environment = os.environ | {"NODE_PATH": str(REPO_ROOT / "packages")}
    for name, directory in LIBRARIES.items():
        for target in TARGETS:
            command = ["scons", f"-j{os.environ.get('JOBS', '8')}", f"react_native_sdk={SDK}", f"target={target}", "platform=linux", "arch=x86_64"]
            run(f"build-{name}-{target}", command, cwd=directory, env=environment)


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
    manifest["dependencies"]["rn-wrong-abi"] = "file:" + os.path.relpath(WRONG_ABI_PACKAGE, PROJECT)
    package.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    (PROJECT / "node_modules/rn-wrong-abi").symlink_to(os.path.relpath(WRONG_ABI_PACKAGE, PROJECT / "node_modules"))
    shutil.copy2(REPO_ROOT / "scripts/consumer_export_presets.cfg", PROJECT / "export_presets.cfg")
    settings = PROJECT / "project.godot"
    settings.write_text(settings.read_text(encoding="utf-8").replace("[react_native]\n", f'[react_native]\n\ndev_server/entry="{ENTRY}"\n'), encoding="utf-8")
    subprocess.run([sys.executable, str(REPO_ROOT / "scripts/install_extension.py"), str(PROJECT)], check=True)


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


def check_smoke(name: str, command: list[str], smoke: dict, target: str, cwd: Path = PROJECT) -> None:
    result = attempt(name, command, cwd)
    output = result.stdout + result.stderr
    allowlist = LOGS / f"{name}.allowlist"
    allowlist.write_text((REPO_ROOT / smoke["allowlist"]).read_text(encoding="utf-8") + "\n" + re.escape(wrong_abi_error(target)) + "\n", encoding="utf-8")
    failures = validate_log(output, allowlist, result.returncode, smoke["id"])
    if wrong_abi_error(target) not in output.splitlines():
        failures.append("rn_wrong_abi wasn't skipped with an error naming both ABI ids")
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
    for library in ("libreact_native", "librn_godot_example", "librn_wrong_abi"):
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
