#!/usr/bin/env python3
"""Installs React Native's GDExtension into a Godot project's addons/react_native/."""
import argparse
import shutil
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
GDEXTENSION = REPO_ROOT / "extension/react_native.gdextension"
INSTALLED_GDEXTENSION = "res://addons/react_native/react_native.gdextension"


def register(project: Path) -> None:
    # Godot loads the extensions listed here at startup and only rewrites the list
    # when it imports, so a run that doesn't import first still loads React Native.
    extension_list = project / ".godot/extension_list.cfg"
    text = extension_list.read_text(encoding="utf-8") if extension_list.is_file() else ""
    entries = [line.strip() for line in text.splitlines() if line.strip()]
    if INSTALLED_GDEXTENSION not in entries:
        extension_list.parent.mkdir(parents=True, exist_ok=True)
        extension_list.write_text("".join(entry + "\n" for entry in entries + [INSTALLED_GDEXTENSION]), encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", type=Path, help="Godot project directory")
    parser.add_argument("--bin", type=Path, default=REPO_ROOT / "extension/bin", help="directory holding libreact_native binaries")
    args = parser.parse_args()

    if not (args.project / "project.godot").is_file():
        sys.exit(f"{args.project} is not a Godot project: it has no project.godot")
    binaries = sorted(args.bin.glob("libreact_native.*"))
    if not binaries:
        sys.exit(f"{args.bin} has no libreact_native binaries. Run scripts/build_extension.sh.")

    addon = args.project / "addons/react_native"
    (addon / "bin").mkdir(parents=True, exist_ok=True)
    shutil.copy2(GDEXTENSION, addon / GDEXTENSION.name)
    for binary in binaries:
        shutil.copy2(binary, addon / "bin" / binary.name)
    register(args.project)
    print(f"Installed {', '.join(binary.name for binary in binaries)} into {addon}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
