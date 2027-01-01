#!/usr/bin/env python3
"""Checks React Native's GDExtension editor library in the official Godot editor.

Runs on a copy of tests/game-ui in artifacts/extension+editor/: imports it,
builds its bundle, runs scripts/extension_editor_check.gd in the editor,
starts and quits the editor, and exports a pack that must hold no JavaScript
source apart from the bundle and a segment its non-resource filter names, and
none of the files that only the JavaScript tooling reads.
On Linux, also runs scripts/editor_panel_check.gd in an editor with a display,
which is Xvfb unless COMPONENT_DISPLAY_READY is 1.
Build the editor library first with scripts/build_extension.sh editor.
GODOT_EDITOR picks the editor, which defaults to the one
scripts/fetch_godot_release.sh fetches.
"""
import os
import shutil
import struct
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import quote

from godot_release import release_editor

REPO_ROOT = Path(__file__).resolve().parents[1]
SAMPLE = REPO_ROOT / "tests/game-ui"
# Two levels below the repository, as the sample is, so the relative links
# node_modules holds to the repository's packages still resolve.
# Metro names its project in a header that keeps the + of its path.
PROJECT = REPO_ROOT / "artifacts/extension+editor"
LOGS = REPO_ROOT / "artifacts/extension-editor-logs"
SOURCE_EXTENSIONS = {".js", ".jsx", ".ts", ".tsx", ".mjs", ".cjs"}
ENTRY = "gallery.entry"
BUNDLE_FILES = {"dist/godot.bundle.js"}
# A segment that ships only because the preset's non-resource filter names it.
LISTED_SEGMENT = "dlc/shop.segment.js"
# The preset's filter names every JSON file and source map, so only the export
# plugin can leave the tooling's out.
INCLUDE_FILTER = f"{LISTED_SEGMENT}, *.json, *.map"
PROJECT_FILES = {"package.json", "package-lock.json", "tsconfig.json"}
TOOLING_SUFFIXES = (".map", ".dependencies.json", "assets-manifest.json")
GAME_JSON = "data/package.json"
TYPED_SOURCE = "const valid: number = 1;\nconst wrong: number = 'text';\nexport default [valid, wrong];\n"
IMPORT_ATTEMPTS = 3


def attempt(name: str, command: list[str], env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    result = subprocess.run(command, cwd=PROJECT, env=env, capture_output=True, encoding="utf-8", errors="replace", timeout=600)
    (LOGS / f"{name}.log").write_text(result.stdout + result.stderr, encoding="utf-8")
    return result


def run(name: str, command: list[str], env: dict[str, str] | None = None) -> str:
    result = attempt(name, command, env)
    if result.returncode != 0:
        sys.exit(f"{name} exited with {result.returncode}; see {LOGS / name}.log")
    return result.stdout + result.stderr


def copy_sample() -> None:
    shutil.rmtree(PROJECT, ignore_errors=True)
    shutil.copytree(SAMPLE, PROJECT, symlinks=True, ignore=lambda directory, names: [name for name in names if directory == str(SAMPLE) and (name in {".godot", "dist"} or name.startswith(".dist-build-"))])
    for check in ("extension_editor_check.gd", "editor_panel_check.gd"):
        shutil.copy2(REPO_ROOT / "scripts" / check, PROJECT)
    presets = (REPO_ROOT / "scripts/consumer_export_presets.cfg").read_text(encoding="utf-8")
    (PROJECT / "export_presets.cfg").write_text(presets.replace('include_filter=""', f'include_filter="{INCLUDE_FILTER}"'), encoding="utf-8")
    (PROJECT / LISTED_SEGMENT).parent.mkdir()
    (PROJECT / LISTED_SEGMENT).write_text("globalThis.shop = true;\n", encoding="utf-8")
    (PROJECT / GAME_JSON).parent.mkdir()
    (PROJECT / GAME_JSON).write_text("{}\n", encoding="utf-8")
    (PROJECT / "typed.ts").write_text(TYPED_SOURCE, encoding="utf-8")
    (PROJECT / "tsconfig.json").write_text('{"compilerOptions": {"strict": true}, "files": ["typed.ts"]}\n', encoding="utf-8")
    (PROJECT / "node_modules/typescript").symlink_to(REPO_ROOT / "packages/godot-react-native/node_modules/typescript")
    settings = PROJECT / "project.godot"
    settings.write_text(settings.read_text(encoding="utf-8").replace("[react_native]\n", f'[react_native]\n\ndev_server/entry="{ENTRY}"\n'), encoding="utf-8")
    subprocess.run(["node", str(REPO_ROOT / "scripts/install_extension.cjs"), str(PROJECT)], check=True)


def import_project(editor: str) -> None:
    # Godot's documentation thread can crash an --import run as it quits.
    for _ in range(IMPORT_ATTEMPTS):
        if attempt("import", [editor, "--headless", "--editor", "--import", "--path", "."]).returncode == 0:
            return
    sys.exit(f"Importing the project failed {IMPORT_ATTEMPTS} times; see {LOGS}/import.log")


def pack_files(pack: Path) -> list[str]:
    with pack.open("rb") as file:
        magic, version = struct.unpack("<4sI", file.read(8))
        if magic != b"GDPC" or version < 3:
            sys.exit(f"{pack} isn't a version 3 or later Godot pack")
        file.read(12)
        (flags,) = struct.unpack("<I", file.read(4))
        if flags & 1:
            sys.exit(f"{pack} has an encrypted directory")
        _, directory = struct.unpack("<QQ", file.read(16))
        file.seek(directory)
        (count,) = struct.unpack("<I", file.read(4))
        files = []
        for _ in range(count):
            (length,) = struct.unpack("<I", file.read(4))
            files.append(file.read(length).rstrip(b"\0").decode("utf-8").removeprefix("res://"))
            file.read(8 + 8 + 16 + 4)
        return files


# Answers Metro's first status probe for one project and the others for the next.
def start_metro(first: Path, then: Path) -> ThreadingHTTPServer:
    projects = [first]

    class Status(BaseHTTPRequestHandler):
        def do_GET(self) -> None:
            body = b"packager-status:running"
            self.send_response(200)
            self.send_header("X-React-Native-Project-Root", quote(str(projects.pop() if projects else then), safe="/+"))
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, format: str, *arguments: object) -> None:
            pass

    server = ThreadingHTTPServer(("127.0.0.1", 0), Status)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server


def check_panel(editor: str) -> None:
    server = start_metro(REPO_ROOT / "tests/view-text", PROJECT)
    display = [] if os.environ.get("COMPONENT_DISPLAY_READY") == "1" else ["xvfb-run", "-a", "-s", "-screen 0 1280x960x24 -nolisten tcp"]
    environment = os.environ | {"EDITOR_PANEL_METRO_PORT": str(server.server_port)}
    if display:
        environment["LIBGL_ALWAYS_SOFTWARE"] = "1"
    output = run("editor-panel", [*display, editor, "--rendering-method", "gl_compatibility", "--rendering-driver", "opengl3", "--audio-driver", "Dummy", "--editor", "--path", ".", "--", "--editor-smoke=res://editor_panel_check.gd"], env=environment)
    server.shutdown()
    if "RN_SMOKE_OK: editor-panel" not in output:
        sys.exit(f"The editor panel check didn't pass; see {LOGS}/editor-panel.log")


def main() -> int:
    editor = str(release_editor())
    LOGS.mkdir(parents=True, exist_ok=True)
    copy_sample()
    import_project(editor)
    run("bundle", [shutil.which("npm"), "run", "build:gallery"], env=os.environ | {"GODOT_EDITOR": editor})

    output = run("editor-check", [editor, "--headless", "--editor", "--path", ".", "--", "--editor-smoke=res://extension_editor_check.gd"])
    if "RN_SMOKE_OK: extension-editor" not in output:
        sys.exit(f"The editor check didn't pass; see {LOGS}/editor-check.log")

    if sys.platform == "linux":
        check_panel(editor)

    output = run("editor-quit", [editor, "--headless", "--editor", "--quit", "--path", "."])
    if "ERROR:" in output or "WARNING:" in output:
        sys.exit(f"The editor reported problems starting and quitting; see {LOGS}/editor-quit.log")

    # The release build that the export runs removes the images of LogBox.
    run("development-bundle", [shutil.which("node"), "node_modules/godot-react-native/scripts/build.cjs", "--project-root", ".", "--dev", "true"])
    import_project(editor)
    pack = LOGS / "game.pck"
    output = run("export", [editor, "--headless", "--path", ".", "--export-pack", "Linux", str(pack)])
    if "Can't open file" in output:
        sys.exit(f"The export looked for files that its build removed; see {LOGS}/export.log")
    files = pack_files(pack)
    if not BUNDLE_FILES <= set(files):
        sys.exit(f"The export doesn't hold the bundle: {', '.join(sorted(BUNDLE_FILES))}")
    if LISTED_SEGMENT not in files:
        sys.exit(f"The export doesn't hold {LISTED_SEGMENT}, which its non-resource filter names")
    if GAME_JSON not in files:
        sys.exit(f"The export doesn't hold {GAME_JSON}, which its non-resource filter names")
    tooling = [file for file in files if file in PROJECT_FILES or file.startswith("dist/") and file.endswith(TOOLING_SUFFIXES)]
    if tooling:
        sys.exit(f"The export holds JavaScript tooling files: {', '.join(tooling)}")
    sources = [file for file in files if Path(file).suffix in SOURCE_EXTENSIONS and file not in BUNDLE_FILES | {LISTED_SEGMENT}]
    if sources:
        sys.exit(f"The export holds JavaScript sources: {', '.join(sources)}")
    print("The extension's editor passed its checks.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
