#!/usr/bin/env python3
"""Exports games for Android with the official templates and runs them on a device.

Runs on the device or emulator adb finds, for its architecture, or the one ANDROID_SERIAL
names when there are several:

    game       the staged game demo, whose five roots must mount
    consumer   a project created as a developer would, which only looks for Metro in a debug export
    libraries  the native libraries of run_extension_library_check.py, one deriving from another
    phone      touch, the virtual keyboard, back presses, the safe area, rotation, suspension
               and vibration, which tests/view-text/android/phone_check.gd asks for through the log

--by-hand installs the staged game and the phone scene without their checks and leaves them
on the device, for documentation/reference.md's list of what to look at.

Games draw with Vulkan on a device and with OpenGL on an emulator, whose Vulkan Godot can't use.

Every APK must hold exactly its native libraries, its bundle and its permissions. --export-only
<arm64|x86_64> stops there, without a device. --release <directory> only checks the consumer
project, from the files that scripts/package_addon.py and scripts/package_npm.sh wrote there.

Needs ANDROID_HOME with platform-tools, build-tools and, for libraries and phone, the NDK
baseline.env pins, and a JDK with keytool. Build the extension's editor first, and its
template_debug and template_release for the device, with scripts/build_extension.sh, unless
--release names libraries.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
import zipfile
from dataclasses import dataclass
from pathlib import Path

import run_extension_library_check as library_check
from check_baseline_log import validate_log
from godot_release import release_editor
from smoke_manifest import SmokeManifest, load_manifest
from stage_game_demo import stage

REPO_ROOT = Path(__file__).resolve().parents[1]
WORK = REPO_ROOT / "artifacts/android"
LOGS = REPO_ROOT / "artifacts/android-logs"
TEMPLATES = REPO_ROOT / "artifacts/godot-release/templates"
EXTENSION_BIN = REPO_ROOT / "extension/bin"
CHECKS = ("game", "consumer", "libraries", "phone")
ANDROID_ABIS = {"arm64": "arm64-v8a", "x86_64": "x86_64"}
NATIVE_LIBRARIES = ("rn_godot_example", "rn_provider", "rn_consumer", "rn_wrong_abi", "rn_missing_entry")
KEYSTORE_PASSWORD = "android"
RUN_TIMEOUT_SECONDS = 180
SUSPENSION_SECONDS = 5
LOG_TAGS = ("godot:V", "ReactNative:V", "libc:F", "AndroidRuntime:E")
CRASHES = ("Fatal signal", "FATAL EXCEPTION")
ACTION = "RN_ANDROID_ACTION: "
SAFE_AREA = "RN_ANDROID_SAFE_AREA: "
CUTOUT_OVERLAY = "com.android.internal.display.cutout.emulation.tall"
PRESET = """[preset.0]

name="Android"
platform="Android"
runnable=false
export_filter="all_resources"
include_filter="{include}"
exclude_filter=""
export_path=""

[preset.0.options]

{architectures}
package/unique_name="{package}"
{permissions}
"""


@dataclass(frozen=True)
class Export:
    check: str
    test_id: str
    project: Path
    bundle: str
    template: str
    settings: str
    permissions: tuple[str, ...] = ("internet",)
    libraries: tuple[str, ...] = ()
    include: str = ""
    allowlist: Path | None = None
    smoke: SmokeManifest | None = None

    @property
    def name(self) -> str:
        return f"{self.test_id}-{self.template}"

    @property
    def package(self) -> str:
        return f"org.godotreactnative.{self.test_id.replace('-', '_')}"


def attempt(name: str, command: list[str], **options) -> subprocess.CompletedProcess[str]:
    with (LOGS / f"{name}.log").open("w", encoding="utf-8") as log:
        return subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=1800, **options)


def run(name: str, command: list[str], **options) -> None:
    if attempt(name, command, **options).returncode != 0:
        sys.exit(f"{name} failed; see {LOGS / name}.log")


def import_project(name: str, editor: str, project: Path) -> None:
    # Godot's documentation thread can crash an --import run as it quits.
    for _ in range(library_check.IMPORT_ATTEMPTS):
        if attempt(name, [editor, "--headless", "--editor", "--import", "--path", str(project)]).returncode == 0:
            return
    sys.exit(f"{name} failed; see {LOGS / name}.log")


def prepare_game(editor: str) -> Path:
    project = WORK / "game"
    shutil.rmtree(project, ignore_errors=True)
    sample = REPO_ROOT / "samples/game-ui"
    run("game-install", ["npm", "--prefix", str(sample), "ci"])
    run("game-bundle", ["npm", "--prefix", str(sample), "run", "build:godot"], env=os.environ | {"GODOT_EDITOR": editor})
    stage(project)
    shutil.copy2(REPO_ROOT / "scripts/staged_game_check.gd", project)
    run("game-extension", ["node", str(REPO_ROOT / "scripts/install_extension.cjs"), str(project)])
    import_project("game-import", editor, project)
    return project


def prepare_consumer(editor: str, release: Path | None) -> Path:
    project = WORK / "consumer"
    shutil.rmtree(project, ignore_errors=True)
    project.mkdir()
    if release is None:
        release = REPO_ROOT / "artifacts/release"
        run("consumer-addon", [sys.executable, str(REPO_ROOT / "scripts/package_addon.py")])
        run("consumer-package", [str(REPO_ROOT / "scripts/package_npm.sh")])
    run("consumer-create", [str(REPO_ROOT / "scripts/run_consumer.sh"), str(release)], env=os.environ | {"GODOT_EDITOR": editor, "RN_CONSUMER_PROJECT": str(project)})
    return project


def main_loop(name: str) -> str:
    return f'[application]\n\nrun/main_loop_type.template="{name}"\n'


def main_scene(scene: str) -> str:
    return f'[application]\n\nrun/main_scene="{scene}"\n'


def prepare(checks: list[str], editor: str, arch: str, by_hand: bool, release: Path | None) -> list[Export]:
    exports = []
    if "game" in checks:
        # The game names its bundle in a script, where the export doesn't see it.
        exports.append(Export("game", "game-staged", prepare_game(editor), "dist/game.bundle.js", "release", "" if by_hand else main_loop("StagedGameCheck"), include="dist/game.bundle.js"))
    if "consumer" in checks:
        project = prepare_consumer(editor, release)
        for template, allowlist in (("debug", REPO_ROOT / "scripts/consumer_expected_warnings.txt"), ("release", None)):
            exports.append(Export("consumer", "consumer", project, "react_native/dist/index.bundle.js", template, main_loop("ConsumerCheck"), allowlist=allowlist))
    if "libraries" in checks or "phone" in checks:
        builds = (library_check.Build(), library_check.Build(platform="android", arch=arch))
        library_check.build_libraries(*builds)
        library_check.prepare_project(editor, *builds)
        bundled = {"project": library_check.PROJECT, "bundle": "dist/godot.bundle.js", "template": "debug", "libraries": NATIVE_LIBRARIES}
        if "libraries" in checks:
            for smoke in (load_manifest(REPO_ROOT, path) for path in library_check.SMOKES):
                exports.append(Export("libraries", smoke.id, settings=main_scene(smoke.scene), smoke=smoke, **bundled))
        if "phone" in checks:
            settings = main_scene("res://android/Phone.tscn" if by_hand else "res://android/PhoneCheck.tscn") + "\n[display]\n\nwindow/handheld/orientation=6\n"
            exports.append(Export("phone", "android-phone", settings=settings, permissions=("internet", "vibrate"), **bundled))
    return exports


def export_environment(editor: str) -> dict[str, str]:
    """The official templates, a signing key and fresh editor settings, which take the SDKs' paths from the environment."""
    home = WORK / "home"
    shutil.rmtree(home, ignore_errors=True)
    templates = home / "data/godot/export_templates" / (TEMPLATES / "version.txt").read_text(encoding="utf-8").strip()
    templates.parent.mkdir(parents=True)
    templates.symlink_to(TEMPLATES)
    java = shutil.which("java")
    if "JAVA_HOME" not in os.environ and java is None:
        sys.exit("Install a JDK or set JAVA_HOME.")
    java_home = os.environ.get("JAVA_HOME") or str(Path(java).resolve().parents[1])
    keystore = home / "check.keystore"
    run("keystore", [f"{java_home}/bin/keytool", "-genkeypair", "-keyalg", "RSA", "-alias", "check", "-dname", "CN=check", "-storepass", KEYSTORE_PASSWORD, "-keystore", str(keystore)])
    signing = {f"GODOT_ANDROID_KEYSTORE_{template}_{name}": value for template in ("DEBUG", "RELEASE") for name, value in (("PATH", str(keystore)), ("USER", "check"), ("PASSWORD", KEYSTORE_PASSWORD))}
    return os.environ | signing | {"GODOT_EDITOR": editor, "JAVA_HOME": java_home, "XDG_DATA_HOME": str(home / "data"), "XDG_CONFIG_HOME": str(home / "config")}


def build_apk(export: Export, editor: str, arch: str, environment: dict[str, str], renderer: str) -> Path:
    settings = export.project / "project.godot"
    original = settings.read_text(encoding="utf-8")
    settings.write_text(f"{original}\n{export.settings}\n[rendering]\n\nrenderer/rendering_method.mobile=\"{renderer}\"\ntextures/vram_compression/import_etc2_astc=true\n", encoding="utf-8")
    architectures = "\n".join(f"architectures/{abi}={'true' if abi == ANDROID_ABIS[arch] else 'false'}" for abi in ("armeabi-v7a", "arm64-v8a", "x86", "x86_64"))
    permissions = "\n".join(f"permissions/{permission}=true" for permission in export.permissions)
    (export.project / "export_presets.cfg").write_text(PRESET.format(include=export.include, architectures=architectures, package=export.package, permissions=permissions), encoding="utf-8")
    apk = WORK / f"{export.name}.{arch}.apk"
    apk.unlink(missing_ok=True)
    try:
        run(f"{export.name}-export", [editor, "--headless", "--path", str(export.project), f"--export-{export.template}", "Android", str(apk)], env=environment)
    finally:
        settings.write_text(original, encoding="utf-8")
    if not apk.is_file():
        sys.exit(f"{export.name} wrote no APK; see {LOGS}/{export.name}-export.log")
    return apk


def build_tool(name: str) -> str:
    found = sorted(Path(os.environ["ANDROID_HOME"]).glob(f"build-tools/*/{name}"), key=lambda path: [int(part) for part in re.findall(r"\d+", path.parent.name)])
    if not found:
        sys.exit(f"ANDROID_HOME has no build-tools with {name}.")
    return str(found[-1])


def check_apk(export: Export, apk: Path, arch: str) -> None:
    binaries = [f"lib{library}.android.template_{export.template}.{arch}.so" for library in ("react_native", *export.libraries)]
    expected = {f"lib/{ANDROID_ABIS[arch]}/{library}" for library in ("libgodot_android.so", "libc++_shared.so", *binaries)}
    with zipfile.ZipFile(apk) as archive:
        files = set(archive.namelist())
    libraries = {file for file in files if file.startswith("lib/")}
    if libraries != expected:
        sys.exit(f"{apk} should hold exactly the libraries\n  " + "\n  ".join(sorted(expected)) + "\nbut holds\n  " + "\n  ".join(sorted(libraries)))
    if f"assets/{export.bundle}" not in files:
        sys.exit(f"{apk} doesn't hold {export.bundle}")
    badging = subprocess.run([build_tool("aapt2"), "dump", "permissions", str(apk)], check=True, capture_output=True, text=True).stdout
    permissions = set(re.findall(r"uses-permission: name='android\.permission\.(\w+)'", badging))
    if permissions != {permission.upper() for permission in export.permissions}:
        sys.exit(f"{apk} asks for {', '.join(sorted(permissions))}, not {', '.join(export.permissions)}")


def adb(*arguments: str) -> str:
    result = subprocess.run(["adb", *arguments], capture_output=True, text=True, timeout=300)
    if result.returncode != 0:
        sys.exit(f"adb {' '.join(arguments)} failed: {result.stdout}{result.stderr}")
    return result.stdout.strip()


def shell(*arguments: str) -> str:
    return adb("shell", *arguments)


def is_running(package: str) -> bool:
    return subprocess.run(["adb", "shell", "pidof", package], capture_output=True).returncode == 0


def start(package: str) -> None:
    shell("am", "start", "-W", "-n", f"{package}/com.godot.game.GodotAppLauncher")


def perform(action: str, package: str) -> None:
    name, *arguments = action.split()
    if name in ("tap", "text"):
        shell("input", name, *arguments)
    elif name == "back":
        shell("input", "keyevent", "KEYCODE_BACK")
    elif name == "rotate":
        shell("settings", "put", "system", "user_rotation", "1")
    elif name == "suspend":
        shell("input", "keyevent", "KEYCODE_HOME")
        time.sleep(SUSPENSION_SECONDS)
        start(package)
    else:
        sys.exit(f"Unknown action: {action}")


class PhoneSettings:
    """What the phone check needs from the device, which gets its own settings back."""

    values = {("system", "accelerometer_rotation"): "0", ("system", "user_rotation"): "0", ("secure", "show_ime_with_hard_keyboard"): "1"}

    def __init__(self, emulator: bool):
        self.emulator = emulator

    def __enter__(self) -> None:
        self.previous = {setting: shell("settings", "get", *setting) for setting in self.values}
        for setting, value in self.values.items():
            shell("settings", "put", *setting, value)
        if self.emulator:
            shell("cmd", "overlay", "enable", CUTOUT_OVERLAY)

    def __exit__(self, *_) -> None:
        for setting, value in self.previous.items():
            shell("settings", *(("delete", *setting) if value == "null" else ("put", *setting, value)))
        if self.emulator:
            shell("cmd", "overlay", "disable", CUTOUT_OVERLAY)


def play(export: Export) -> tuple[str, int]:
    """Runs an installed game until it quits. Returns its log and an exit code, which Android doesn't report."""
    lines = []
    logcat = subprocess.Popen(["adb", "logcat", "-b", "main,crash", "-T", shell("date", "+%s.000"), "-v", "raw", "-s", *LOG_TAGS], stdout=subprocess.PIPE, text=True, encoding="utf-8", errors="replace")

    def read() -> None:
        for line in logcat.stdout:
            lines.append(line.rstrip("\n"))
            if line.startswith(ACTION):
                perform(line.removeprefix(ACTION), export.package)

    reader = threading.Thread(target=read, daemon=True)
    reader.start()
    start(export.package)
    deadline = time.monotonic() + RUN_TIMEOUT_SECONDS
    while is_running(export.package) and time.monotonic() < deadline:
        time.sleep(1)
    quit_itself = not is_running(export.package)
    shell("am", "force-stop", export.package)
    time.sleep(1)
    logcat.terminate()
    reader.join()
    crashed = any(line.startswith(CRASHES) for line in lines)
    return "\n".join(lines) + "\n", int(crashed or not quit_itself)


def install(package: str, apk: Path) -> None:
    subprocess.run(["adb", "uninstall", package], capture_output=True)
    adb("install", str(apk))


def check_run(export: Export, apk: Path, arch: str, emulator: bool) -> None:
    install(export.package, apk)
    try:
        if export.check == "phone":
            with PhoneSettings(emulator):
                output, exit_code = play(export)
        else:
            output, exit_code = play(export)
    finally:
        adb("uninstall", export.package)
    (LOGS / f"{export.name}.log").write_text(output, encoding="utf-8")
    if export.smoke:
        library_check.check_smoke_output(library_check.Build(platform="android", arch=arch), f"android-{export.name}", output, exit_code, export.smoke, f"template_{export.template}")
        return
    allowlist = export.allowlist
    if export.libraries:
        allowlist = LOGS / f"{export.name}.allowlist"
        errors = library_check.skipped_library_errors(library_check.Build(platform="android", arch=arch), f"template_{export.template}")
        allowlist.write_text("".join(re.escape(error) + "\n" for error in errors), encoding="utf-8")
    failures = validate_log(output, allowlist, exit_code, export.test_id)
    if export.check == "phone" and emulator:
        insets = [json.loads(line.removeprefix(SAFE_AREA)) for line in output.splitlines() if line.startswith(SAFE_AREA)]
        if not any(any(edges.values()) for edges in insets):
            failures.append("the emulated cutout left the safe area without insets")
    if failures:
        sys.exit(f"{export.name} failed; see {LOGS}/{export.name}.log\n" + "\n".join(failures))


def device_arch() -> str:
    devices = [line.split("\t")[0] for line in adb("devices").splitlines() if line.endswith("\tdevice")]
    if "ANDROID_SERIAL" not in os.environ and len(devices) != 1:
        sys.exit(f"adb finds {len(devices)} devices. Connect one with USB debugging on, or name one with ANDROID_SERIAL.")
    abi = shell("getprop", "ro.product.cpu.abi")
    arch = next((arch for arch, name in ANDROID_ABIS.items() if name == abi), None)
    if arch is None:
        sys.exit(f"The device runs {abi}, but React Native's extension builds for {', '.join(ANDROID_ABIS.values())}.")
    return arch


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("checks", nargs="*", metavar="check", help=f"any of {', '.join(CHECKS)}; all of them by default")
    parser.add_argument("--by-hand", action="store_true", help="install the games to try by hand instead of checking them")
    parser.add_argument("--export-only", metavar="ARCH", choices=ANDROID_ABIS, help="export and check the APKs for arm64 or x86_64, without a device")
    parser.add_argument("--release", metavar="DIRECTORY", type=Path, help="check the consumer project with the packaged release in the directory")
    arguments = parser.parse_args()
    if arguments.by_hand and (arguments.checks or arguments.export_only or arguments.release):
        parser.error("--by-hand takes no other argument")
    if arguments.release and arguments.checks:
        parser.error("--release only checks the consumer project")
    unknown = [check for check in arguments.checks if check not in CHECKS]
    if unknown:
        parser.error(f"unknown check: {', '.join(unknown)}")
    if "ANDROID_HOME" not in os.environ:
        sys.exit("Set ANDROID_HOME to the Android SDK.")
    arch = arguments.export_only or device_arch()
    binaries = ["linux.editor.x86_64", f"android.template_debug.{arch}", f"android.template_release.{arch}"]
    missing = [binary for binary in binaries if not (EXTENSION_BIN / f"libreact_native.{binary}.so").is_file()]
    if missing and not arguments.release:
        sys.exit(f"{EXTENSION_BIN} has no libreact_native binary for {', '.join(missing)}. Build it with scripts/build_extension.sh.")
    WORK.mkdir(parents=True, exist_ok=True)
    LOGS.mkdir(parents=True, exist_ok=True)

    emulator = not arguments.export_only and "1" in (shell("getprop", "ro.boot.qemu"), shell("getprop", "ro.kernel.qemu"))
    renderer = "gl_compatibility" if emulator else "mobile"
    editor = str(release_editor())
    checks = ["game", "phone"] if arguments.by_hand else ["consumer"] if arguments.release else arguments.checks or list(CHECKS)
    exports = prepare(checks, editor, arch, arguments.by_hand, arguments.release)
    environment = export_environment(editor)
    apks = []
    for export in exports:
        apk = build_apk(export, editor, arch, environment, renderer)
        check_apk(export, apk, arch)
        apks.append(apk)
        print(f"Exported {apk.relative_to(REPO_ROOT)}", flush=True)
    if arguments.export_only:
        return 0
    if arguments.by_hand:
        for export, apk in zip(exports, apks):
            install(export.package, apk)
            print(f"Installed {export.name}", flush=True)
        return 0

    shell("input", "keyevent", "KEYCODE_WAKEUP")
    shell("wm", "dismiss-keyguard")
    for export, apk in zip(exports, apks):
        check_run(export, apk, arch, emulator)
        print(f"{export.name} passed on the device", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
