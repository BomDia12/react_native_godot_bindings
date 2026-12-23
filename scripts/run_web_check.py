#!/usr/bin/env python3
"""Exports smoke tests of tests/view-text for the web with the official templates and runs them in headless Chrome.

Needs Google Chrome, the web_dlink_debug.zip and web_dlink_release.zip templates in
artifacts/godot-release/templates, and the extension's Linux editor and its web template_debug
or template_release, from scripts/build_extension.sh.
"""
import argparse
import functools
import http.server
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

from check_baseline_log import validate_log
from godot_release import release_editor
from smoke_manifest import SmokeManifest, load_manifest

REPO_ROOT = Path(__file__).resolve().parents[1]
SAMPLE = REPO_ROOT / "tests/view-text"
WORK = REPO_ROOT / "artifacts/web"
LOGS = REPO_ROOT / "artifacts/web-logs"
TEMPLATES = REPO_ROOT / "artifacts/godot-release/templates"
INCLUDE = "dist/*,smoke/tests/*.js"
SMOKES = ("baseline_mount", "pressable_interaction")
IMPORT_ATTEMPTS = 3
START_SECONDS = 30
# A thread past the pool only starts once the main thread returns to the browser. With Godot's
# default of 8, stopping React Native waits for a thread that can't start.
THREADS = 16
EXIT = re.compile(r"^RN_WEB_EXIT: (\d+)")
CONSOLE = re.compile(r'^\[[^\]]*:(?:INFO|WARNING|ERROR):CONSOLE(?::\d+|\(\d+\))\] "(.*)$', re.DOTALL)
CONSOLE_END = re.compile(r'", source: \S* \(\d+\)$')
PRESET = """[preset.0]

name="Web"
platform="Web"
runnable=true
export_filter="all_resources"
include_filter="{include}"
exclude_filter=""
export_path=""

[preset.0.options]

custom_template/debug="{templates}/{archive}_debug.zip"
custom_template/release="{templates}/{archive}_release.zip"
variant/extensions_support={extensions}
variant/thread_support=true
threads/emscripten_pool_size={threads}
vram_texture_compression/for_desktop=true
html/canvas_resize_policy=2
html/head_include="{head}"
"""


class IsolatedHandler(http.server.SimpleHTTPRequestHandler):
    """Serves with cross-origin isolation, without which browsers have no SharedArrayBuffer for threads."""

    def end_headers(self) -> None:
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        super().end_headers()

    def log_message(self, *_) -> None:
        pass


def serve(directory: Path) -> http.server.ThreadingHTTPServer:
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(IsolatedHandler, directory=str(directory)))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server


@dataclass
class Console:
    """Chrome's console, whose messages can span lines of its log."""

    lines: list[str] = field(default_factory=list)
    message: str | None = None

    def feed(self, line: str) -> list[str]:
        start = CONSOLE.match(line)
        if start:
            self.message = start[1]
        elif self.message is not None:
            self.message += "\n" + line
        if self.message is None or not CONSOLE_END.search(self.message):
            return []
        added = CONSOLE_END.sub("", self.message).split("\n")
        self.message = None
        self.lines += added
        return added


def run(name: str, command: list[str], **options) -> None:
    with (LOGS / f"{name}.log").open("w", encoding="utf-8") as log:
        if subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=1800, **options).returncode != 0:
            sys.exit(f"{name} failed; see {LOGS / name}.log")


def import_project(editor: str, project: Path) -> None:
    # Godot's documentation thread can crash an --import run as it quits.
    command = [editor, "--headless", "--editor", "--import", "--path", str(project)]
    for _ in range(IMPORT_ATTEMPTS):
        with (LOGS / "import.log").open("w", encoding="utf-8") as log:
            if subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=1800).returncode == 0:
                return
    sys.exit(f"The import failed; see {LOGS}/import.log")


def prepare_project(editor: str) -> Path:
    project = WORK / "view-text"
    shutil.rmtree(project, ignore_errors=True)
    run("bundle", ["npm", "--prefix", str(SAMPLE), "run", "build:godot"], env=os.environ | {"GODOT_EDITOR": editor})
    shutil.copytree(SAMPLE, project, ignore=lambda directory, names: [name for name in names if directory == str(SAMPLE) and name in {".godot", "node_modules", "android", "addons"}])
    run("extension", ["node", str(REPO_ROOT / "scripts/install_extension.cjs"), str(project)])
    import_project(editor, project)
    return project


def export(editor: str, project: Path, directory: Path, template: str, settings: str, include: str = "", extensions: bool = True, head: str = "") -> None:
    project_settings = project / "project.godot"
    original = project_settings.read_text(encoding="utf-8")
    project_settings.write_text(f"{original}\n{settings}", encoding="utf-8")
    (project / "export_presets.cfg").write_text(PRESET.format(templates=TEMPLATES, threads=THREADS, include=include, archive="web_dlink" if extensions else "web", extensions=str(extensions).lower(), head=head.replace('"', '\\"')), encoding="utf-8")
    shutil.rmtree(directory, ignore_errors=True)
    directory.mkdir(parents=True)
    try:
        run(f"{directory.name}-export", [editor, "--headless", "--path", str(project), f"--export-{template}", "Web", str(directory / "index.html")])
    finally:
        project_settings.write_text(original, encoding="utf-8")
    if not (directory / "index.wasm").is_file():
        sys.exit(f"The export wrote no game; see {LOGS}/{directory.name}-export.log")


def report_exit(directory: Path) -> None:
    """Prints the game's exit code to the console, as browsers have no process to report it."""
    page = directory / "index.html"
    config = "const GODOT_CONFIG = {"
    page.write_text(page.read_text(encoding="utf-8").replace(config, config + "onExit: code => console.log(`RN_WEB_EXIT: ${code}`), "), encoding="utf-8")


def play(directory: Path, last_line: re.Pattern[str], timeout: float, chrome_arguments: tuple[str, ...] = ("--enable-unsafe-swiftshader",)) -> tuple[list[str], bool]:
    """Runs an export until a console line matches. Returns the console and whether one did."""
    server = serve(directory)
    console = Console()
    found = False
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as profile:
        command = ["google-chrome-stable", "--headless=new", f"--user-data-dir={profile}", "--no-first-run", "--enable-logging=stderr", "--v=0", "--window-size=1280,807"]
        chrome = subprocess.Popen(
            [*command, *chrome_arguments, f"http://127.0.0.1:{server.server_port}/index.html"], stderr=subprocess.PIPE, stdout=subprocess.DEVNULL, text=True, errors="replace"
        )
        stop = threading.Timer(timeout, chrome.terminate)
        stop.start()
        for line in chrome.stderr:
            if any(last_line.search(added) for added in console.feed(line.rstrip("\n"))):
                found = True
                chrome.terminate()
        stop.cancel()
        chrome.wait()
    server.shutdown()
    return console.lines, found


def check_smoke(directory: Path, smoke: SmokeManifest) -> bool:
    started = time.monotonic()
    lines, quit_itself = play(directory, EXIT, START_SECONDS + smoke.timeout_seconds)
    log = "\n".join(lines) + "\n"
    (LOGS / f"{directory.name}.log").write_text(log, encoding="utf-8")
    failures = validate_log(log, smoke.allowlist, int(EXIT.match(lines[-1])[1]) if quit_itself else 1, smoke.id)
    print(f"{directory.name} {'failed' if failures else 'passed'} in {time.monotonic() - started:.1f} s", *failures, sep="\n", flush=True)
    return not failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("smokes", nargs="*", default=list(SMOKES), help=f"folders of tests/view-text/smoke/tests; {' and '.join(SMOKES)} by default")
    parser.add_argument("--template", choices=("debug", "release"), default="debug")
    parser.add_argument("--jobs", type=int, default=1, help="how many browsers run at once")
    arguments = parser.parse_args()
    LOGS.mkdir(parents=True, exist_ok=True)
    WORK.mkdir(parents=True, exist_ok=True)
    editor = str(release_editor())
    smokes = [load_manifest(REPO_ROOT, SAMPLE / "smoke/tests" / name / "smoke_test.json") for name in arguments.smokes]
    project = prepare_project(editor)
    directories = [WORK / f"{smoke.id}-{arguments.template}" for smoke in smokes]
    for smoke, directory in zip(smokes, directories):
        export(editor, project, directory, arguments.template, f'[application]\n\nrun/main_scene="{smoke.scene}"\n', include=INCLUDE)
        report_exit(directory)
    with ThreadPoolExecutor(arguments.jobs) as browsers:
        return 0 if all(list(browsers.map(check_smoke, directories, smokes))) else 1


if __name__ == "__main__":
    sys.exit(main())
