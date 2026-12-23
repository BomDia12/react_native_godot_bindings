"""The official Godot editor that React Native's GDExtension runs on."""
import os
import subprocess
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]


def release_editor() -> Path:
    """GODOT_EDITOR, or the official editor scripts/fetch_godot_release.sh downloads."""
    if "GODOT_EDITOR" in os.environ:
        return Path(os.environ["GODOT_EDITOR"]).resolve()
    fetched = subprocess.run(["bash", str(REPO_ROOT / "scripts/fetch_godot_release.sh")], check=True, capture_output=True, text=True)
    return Path(fetched.stdout.splitlines()[-1])
