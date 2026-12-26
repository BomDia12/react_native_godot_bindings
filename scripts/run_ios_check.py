#!/usr/bin/env python3
"""Exports games for iOS with the official templates and runs them on the simulator, from macOS.

    game       the staged game demo, whose five roots must mount
    consumer   a project created as a developer would, which only looks for Metro in a debug export
    libraries  the native libraries of run_extension_library_check.py, one deriving from another

Godot exports an Xcode project, which xcodebuild builds for the simulator and, without signing it,
for devices. Both must embed exactly the game's native libraries. Nothing runs on a device.

IOS_SIMULATOR names the simulator to use by its identifier, which defaults to the newest iPhone
that runs x86_64 apps, the only ones Godot's simulator templates make. Their AccessKit has no
x86_64 code, which breaks every simulator build (https://github.com/godotengine/godot/issues/118161),
so the check adds it to the Xcode projects from AccessKit's own release.

--release <directory> only checks the consumer project, from the files that scripts/package_addon.py
and scripts/package_npm.sh wrote there.

Needs Xcode 26. Build the extension's macOS editor first, and its template_debug and
template_release for ios-arm64 and ios-simulator, with scripts/build_extension.sh, unless --release
names libraries.
"""
import argparse
import hashlib
import io
import json
import os
import plistlib
import shutil
import subprocess
import sys
import time
import urllib.request
import zipfile
from pathlib import Path

import run_extension_library_check as library_check
from check_baseline_log import validate_log
from godot_release import REPO_ROOT, release_editor
from mobile_export import TEMPLATES, Export, Workspace
from run_extension_editor_check import pack_files

CHECKS = ("game", "consumer", "libraries")
SLICES = ("arm64", "x86_64.simulator")
DEVICE = "iphoneos"
SIMULATOR = "iphonesimulator"
ARCHITECTURES = {DEVICE: "arm64", SIMULATOR: "x86_64"}
RUN_TIMEOUT_SECONDS = 180
# Godot tells its accessibility server that the window has focus before it creates the window there.
WINDOW_ERROR = 'ERROR: Parameter "wd" is null.\n   at: set_window_focused ('
FINISHED = ("RN_SMOKE_OK", "RN_SMOKE_FAILED")
# The simulator doesn't draw with Metal on every Mac, and release exports buffer their log.
SETTINGS = """
[application]

run/flush_stdout_on_print=true

[rendering]

renderer/rendering_method="gl_compatibility"
renderer/rendering_method.mobile="gl_compatibility"
"""
PRESET = """[preset.0]

name="iOS"
platform="iOS"
runnable=false
export_filter="all_resources"
include_filter="{include}"
exclude_filter=""
export_path=""

[preset.0.options]

application/app_store_team_id="0000000000"
application/bundle_identifier="{package}"
application/export_project_only=true
icons/icon_1024x1024="{icon}"
"""
ICON = REPO_ROOT / "samples/hud-comparison/assets/icon.png"


def bundle_identifier(export: Export) -> str:
    return f"org.godotreactnative.{export.test_id.replace('_', '-')}"


def export_environment(workspace: Workspace) -> dict[str, str]:
    """Godot's data folder with the official templates in it."""
    home = workspace.work / "home"
    shutil.rmtree(home, ignore_errors=True)
    templates = home / "Library/Application Support/Godot/export_templates" / (TEMPLATES / "version.txt").read_text(encoding="utf-8").strip()
    templates.parent.mkdir(parents=True)
    templates.symlink_to(TEMPLATES)
    return os.environ | {"GODOT_EDITOR": workspace.editor, "HOME": str(home)}


def simulator_accesskit() -> bytes:
    """AccessKit's static x86_64 library for the simulator, of the version that Godot's templates have."""
    version = library_check.baseline_pin("ACCESSKIT_C_VERSION")
    with urllib.request.urlopen(f"https://github.com/AccessKit/accesskit-c/releases/download/{version}/accesskit-c-{version}.zip", timeout=600) as response:
        archive = response.read()
    if hashlib.sha256(archive).hexdigest() != library_check.baseline_pin("ACCESSKIT_C_SHA256"):
        sys.exit("The AccessKit archive does not match ACCESSKIT_C_SHA256.")
    with zipfile.ZipFile(io.BytesIO(archive)) as files:
        return files.read(f"accesskit-c-{version}/lib/ios-simulator/x86_64/static/libaccesskit.a")


def replace_simulator_accesskit(framework: Path, library: bytes) -> None:
    info = plistlib.loads((framework / "Info.plist").read_bytes())
    slices = [entry for entry in info["AvailableLibraries"] if entry.get("SupportedPlatformVariant") == "simulator"]
    if len(slices) != 1 or slices[0]["SupportedArchitectures"] != ["arm64"]:
        sys.exit("Godot's AccessKit no longer has only arm64 code for the simulator. Remove simulator_accesskit if Godot's simulator builds link.")
    slices[0]["SupportedArchitectures"] = ["x86_64"]
    (framework / slices[0]["LibraryIdentifier"] / slices[0]["LibraryPath"]).write_bytes(library)
    (framework / "Info.plist").write_bytes(plistlib.dumps(info))


def export_xcode_project(export: Export, workspace: Workspace, environment: dict[str, str], accesskit: bytes) -> Path:
    directory = workspace.work / export.name
    shutil.rmtree(directory, ignore_errors=True)
    directory.mkdir()
    preset = PRESET.format(include=export.include, package=bundle_identifier(export), icon=ICON)
    workspace.export(export, "iOS", preset, directory / "game.ipa", environment, SETTINGS)
    project = directory / "game.xcodeproj"
    if not project.is_dir():
        sys.exit(f"{export.name} wrote no Xcode project; see {workspace.logs}/{export.name}-export.log")
    replace_simulator_accesskit(directory / "AccessKit.xcframework", accesskit)
    return project


def build_app(export: Export, workspace: Workspace, project: Path, sdk: str) -> Path:
    configuration = export.template.capitalize()
    products = project.parent / "build"
    signing = ["CODE_SIGN_IDENTITY=-"] if sdk == SIMULATOR else ["CODE_SIGNING_ALLOWED=NO"]
    workspace.run(
        f"{export.name}-{sdk}",
        ["xcodebuild", "-project", str(project), "-scheme", "game", "-configuration", configuration, "-sdk", sdk, "-derivedDataPath", str(products), f"ARCHS={ARCHITECTURES[sdk]}", *signing, "build"],
    )
    return products / "Build/Products" / f"{configuration}-{sdk}" / "game.app"


def check_app(export: Export, app: Path) -> None:
    expected = {f"lib{library}.ios.template_{export.template}.framework" for library in ("react_native", *export.libraries)}
    embedded = {path.name for path in (app / "Frameworks").iterdir()}
    if embedded != expected:
        sys.exit(f"{app} should embed exactly {', '.join(sorted(expected))}, but embeds {', '.join(sorted(embedded))}")
    if export.bundle not in pack_files(app / "game.pck"):
        sys.exit(f"{app} doesn't hold {export.bundle}")


def simctl(*arguments: str) -> str:
    result = subprocess.run(["xcrun", "simctl", *arguments], capture_output=True, text=True, timeout=600)
    if result.returncode != 0:
        sys.exit(f"simctl {' '.join(arguments)} failed: {result.stdout}{result.stderr}")
    return result.stdout.strip()


def boot_simulator() -> str:
    simulator = os.environ.get("IOS_SIMULATOR")
    if simulator is None:
        installed = json.loads(simctl("list", "--json"))
        runtimes = [runtime for runtime in installed["runtimes"] if runtime["isAvailable"] and runtime["platform"] == "iOS" and "x86_64" in runtime["supportedArchitectures"]]
        runtimes.sort(key=lambda runtime: [int(part) for part in runtime["version"].split(".")])
        phones = [device["udid"] for runtime in runtimes for device in installed["devices"].get(runtime["identifier"], []) if device["isAvailable"] and device["name"].startswith("iPhone")]
        if not phones:
            sys.exit("Xcode has no iPhone simulator that runs x86_64 apps. Install one with xcodebuild -downloadPlatform iOS -architectureVariant universal.")
        simulator = phones[-1]
    simctl("bootstatus", simulator, "-b")
    return simulator


def is_running(process: int) -> bool:
    try:
        os.kill(process, 0)
    except ProcessLookupError:
        return False
    return True


def play(export: Export, workspace: Workspace, simulator: str, app: Path) -> tuple[str, int]:
    """Runs a game until its check ends, as iOS games don't quit. Returns its log and an exit code."""
    log = workspace.logs / f"{export.name}.log"
    log.unlink(missing_ok=True)
    simctl("install", simulator, str(app))
    launched = simctl("launch", simulator, bundle_identifier(export), "--log-file", str(log))
    process = int(launched.rsplit(" ", 1)[1])
    output = ""
    deadline = time.monotonic() + RUN_TIMEOUT_SECONDS
    while is_running(process) and time.monotonic() < deadline and not any(line.startswith(FINISHED) for line in output.splitlines()):
        time.sleep(1)
        output = log.read_text(encoding="utf-8", errors="replace") if log.is_file() else ""
    time.sleep(1)
    running = is_running(process)
    if running:
        simctl("terminate", simulator, bundle_identifier(export))
    simctl("uninstall", simulator, bundle_identifier(export))
    output = log.read_text(encoding="utf-8", errors="replace") if log.is_file() else ""
    return output.replace(WINDOW_ERROR, "", 1), int(not running)


def check_run(export: Export, workspace: Workspace, simulator: str, app: Path) -> None:
    output, exit_code = play(export, workspace, simulator, app)
    if export.smoke:
        build = library_check.Build(platform="ios", arch="x86_64.simulator")
        library_check.check_smoke_output(build, f"ios-{export.name}", output, exit_code, export.smoke, f"template_{export.template}")
        return
    failures = validate_log(output, export.allowlist, exit_code, export.test_id)
    if failures:
        sys.exit(f"{export.name} failed; see {workspace.logs}/{export.name}.log\n" + "\n".join(failures))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("checks", nargs="*", metavar="check", help=f"any of {', '.join(CHECKS)}; all of them by default")
    parser.add_argument("--release", metavar="DIRECTORY", type=Path, help="check the consumer project with the packaged release in the directory")
    arguments = parser.parse_args()
    if arguments.release and arguments.checks:
        parser.error("--release only checks the consumer project")
    unknown = [check for check in arguments.checks if check not in CHECKS]
    if unknown:
        parser.error(f"unknown check: {', '.join(unknown)}")
    builds = (library_check.Build(platform="macos", arch="universal"), *(library_check.Build(platform="ios", arch=arch) for arch in SLICES))
    missing = [f"macOS {target}" for target in ("editor",) if target not in builds[0].targets]
    missing += [f"{build.arch} {target}" for build in builds[1:] for target in ("template_debug", "template_release") if target not in build.targets]
    if missing and not arguments.release:
        sys.exit(f"{builds[0].extension_bin} has no libreact_native binary for {', '.join(missing)}. Build it with scripts/build_extension.sh.")

    workspace = Workspace("ios", str(release_editor()), builds)
    checks = ["consumer"] if arguments.release else arguments.checks or CHECKS
    exports = []
    if "game" in checks:
        exports += workspace.prepare_game()
    if "consumer" in checks:
        exports += workspace.prepare_consumer(arguments.release)
    if "libraries" in checks:
        exports += workspace.library_exports(workspace.prepare_library_project())
    environment = export_environment(workspace)
    simulator = boot_simulator()
    accesskit = simulator_accesskit()
    for export in exports:
        project = export_xcode_project(export, workspace, environment, accesskit)
        check_app(export, build_app(export, workspace, project, DEVICE))
        app = build_app(export, workspace, project, SIMULATOR)
        check_app(export, app)
        check_run(export, workspace, simulator, app)
        shutil.rmtree(project.parent)
        print(f"{export.name} passed on the simulator", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
