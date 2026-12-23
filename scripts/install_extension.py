#!/usr/bin/env python3
"""Installs React Native's GDExtension into a Godot project's addons/react_native/, or removes it."""
import argparse
import shutil
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
GDEXTENSION = REPO_ROOT / "extension/react_native.gdextension"
NOTICES = [REPO_ROOT / "LICENSE", REPO_ROOT / "THIRD_PARTY_NOTICES.txt"]
INSTALLED_GDEXTENSION = "res://addons/react_native/react_native.gdextension"
ADDON = Path("addons/react_native")
EXTENSION_LIST = Path(".godot/extension_list.cfg")


def listed_extensions(project: Path) -> list[str]:
    extension_list = project / EXTENSION_LIST
    text = extension_list.read_text(encoding="utf-8") if extension_list.is_file() else ""
    return [line.strip() for line in text.splitlines() if line.strip()]


def write_extension_list(project: Path, entries: list[str]) -> None:
    extension_list = project / EXTENSION_LIST
    if entries:
        extension_list.parent.mkdir(parents=True, exist_ok=True)
        extension_list.write_text("".join(entry + "\n" for entry in entries), encoding="utf-8")
    else:
        extension_list.unlink(missing_ok=True)


def install(project: Path, bin_dir: Path) -> list[Path]:
    if not (project / "project.godot").is_file():
        raise ValueError(f"{project} is not a Godot project: it has no project.godot")
    binaries = sorted(file for file in bin_dir.glob("libreact_native.*") if file.suffix != ".a")
    if not binaries:
        raise ValueError(f"{bin_dir} has no libreact_native binaries. Run scripts/build_extension.sh.")
    addon = project / ADDON
    (addon / "bin").mkdir(parents=True, exist_ok=True)
    for file in [GDEXTENSION] + NOTICES:
        shutil.copy2(file, addon / file.name)
    # The DLLs of MinGW's C++ runtime, which the Windows libraries load.
    runtime = [file for file in bin_dir.glob("*.dll") if file not in binaries]
    for binary in binaries + runtime:
        shutil.copy2(binary, addon / "bin" / binary.name)
    # Godot loads the extensions listed here at startup and only rewrites the list
    # when it imports, so a run that doesn't import first still loads React Native.
    entries = listed_extensions(project)
    if INSTALLED_GDEXTENSION not in entries:
        write_extension_list(project, entries + [INSTALLED_GDEXTENSION])
    return binaries


# An engine with the module built in fails to register React Native's classes a
# second time, so a project goes back to the module build without the extension.
def uninstall(project: Path) -> None:
    shutil.rmtree(project / ADDON, ignore_errors=True)
    write_extension_list(project, [entry for entry in listed_extensions(project) if entry != INSTALLED_GDEXTENSION])


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", type=Path, help="Godot project directory")
    parser.add_argument("--bin", type=Path, default=REPO_ROOT / "extension/bin", help="directory holding libreact_native binaries")
    parser.add_argument("--uninstall", action="store_true", help="remove the extension from the project instead")
    args = parser.parse_args()

    if args.uninstall:
        uninstall(args.project)
        print(f"Removed React Native's extension from {args.project}")
        return 0
    try:
        binaries = install(args.project, args.bin)
    except ValueError as error:
        sys.exit(str(error))
    print(f"Installed {', '.join(binary.name for binary in binaries)} into {args.project / ADDON}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
