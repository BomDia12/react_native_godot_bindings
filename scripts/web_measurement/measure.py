#!/usr/bin/env python3
"""Measures the HUD comparison's arms as web exports: download size, startup and frame time.

    measure.py export [A B B-plain C]             writes artifacts/web/hud-<arm>/ with the release template
    measure.py sizes [A B B-plain C]              prints every file raw, with gzip -9 and with brotli -q 11
    measure.py run <arm> <runs> [--uncapped] [--angle gl|vulkan|swiftshader]

A has no HUD, B has Godot's own Controls and C is React Native, so A and B carry no extension.
B-plain is B on web_release.zip, the official template without extension support, which a project
without extensions ships.
--uncapped lets Chrome draw frames as fast as the game makes them, instead of at 60 Hz.
"""
import argparse
import gzip
import json
import os
import re
import shutil
import statistics
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent), str(HERE.parent / "hud_comparison")]
import export as hud_export  # noqa: E402
import run_web_check as web  # noqa: E402

RESULTS = web.WORK / "results"
WARMUP_FRAMES = 300
BUDGET_MS = 16.7
RUN_SECONDS = 150
ANGLE = {
    "vulkan": ("--use-angle=vulkan", "--enable-features=Vulkan", "--ignore-gpu-blocklist", "--enable-gpu"),
    "gl": ("--use-angle=gl", "--ignore-gpu-blocklist", "--enable-gpu"),
    "gl-egl": ("--use-angle=gl-egl", "--ignore-gpu-blocklist", "--enable-gpu"),
    "swiftshader": ("--enable-unsafe-swiftshader",),
}
UNCAPPED = ("--disable-frame-rate-limit", "--disable-gpu-vsync")


def export_directory(arm: str) -> Path:
    return web.WORK / f"hud-{arm}"


def export(arm: str) -> None:
    editor = str(web.release_editor())
    staged = web.WORK / "stage" / arm
    hud_export.stage(arm.removesuffix("-plain"), staged)
    shutil.copy2(HERE / "frame_probe.gd", staged / "frame_probe.gd")
    if arm == "C":
        web.run("hud-extension", ["node", str(web.REPO_ROOT / "scripts/install_extension.cjs"), str(staged)])
    web.import_project(editor, staged)
    head = f"<script>{(HERE / 'page.js').read_text(encoding='utf-8')}</script>"
    web.export(editor, staged, export_directory(arm), "release", "", extensions=not arm.endswith("-plain"), head=head)
    web.report_exit(export_directory(arm))


def sizes(arm: str) -> dict[str, tuple[int, int, int]]:
    found = {}
    for path in sorted(export_directory(arm).iterdir()):
        data = path.read_bytes()
        brotli = subprocess.run(["brotli", "-q", "11", "-w", "24", "-c", str(path)], capture_output=True, check=True).stdout
        found[path.name] = (len(data), len(gzip.compress(data, 9)), len(brotli))
    return found


def percentile(values: list[float], fraction: float) -> float:
    return sorted(values)[min(len(values) - 1, round(fraction * (len(values) - 1)))]


def summary(values: list[float]) -> dict[str, float]:
    return {
        "median": round(statistics.median(values), 2),
        "p95": round(percentile(values, 0.95), 2),
        "p99": round(percentile(values, 0.99), 2),
        "max": round(max(values), 2),
        "within": round(sum(value <= BUDGET_MS for value in values) / len(values), 4),
    }


class MeasuredHandler(web.IsolatedHandler):
    measured: dict = {}

    def do_POST(self) -> None:
        MeasuredHandler.measured = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        self.send_response(204)
        self.end_headers()


def run(arm: str, number: int, chrome_arguments: tuple[str, ...], label: str) -> dict:
    MeasuredHandler.measured = {}
    load = os.getloadavg()[0]
    lines, finished = web.play(export_directory(arm), re.compile("^WEB_FINISHED"), RUN_SECONDS, chrome_arguments)
    RESULTS.mkdir(parents=True, exist_ok=True)
    (RESULTS / f"{arm}-{label}-{number}.log").write_text("\n".join(lines) + "\n", encoding="utf-8")
    if not finished:
        sys.exit(f"{arm} did not finish; see {RESULTS}/{arm}-{label}-{number}.log\n" + "\n".join(lines[-15:]))
    measured = MeasuredHandler.measured
    started, held = measured["started"][WARMUP_FRAMES:], measured["held"][WARMUP_FRAMES:]
    intervals = [after - before for before, after in zip(started, started[1:])]
    result = {
        "arm": arm,
        "run": number,
        "label": label,
        "renderer": measured["renderer"],
        "load": load,
        "mounted_ms": round(measured["mountedAt"]),
        "loaded_ms": round(max((entry["responseEnd"] for entry in measured["entries"] if entry["name"].endswith((".wasm", ".pck"))), default=0)),
        "interval": summary(intervals),
        "held": summary(held),
        "frames": len(held),
    }
    (RESULTS / f"{arm}-{label}-{number}.json").write_text(json.dumps(result | {"raw": measured}), encoding="utf-8")
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("export", "sizes"):
        commands.add_parser(name).add_argument("arms", nargs="*", default=["A", "B", "B-plain", "C"])
    runner = commands.add_parser("run")
    runner.add_argument("arm")
    runner.add_argument("runs", type=int)
    runner.add_argument("--uncapped", action="store_true")
    runner.add_argument("--angle", choices=ANGLE, default="vulkan")
    arguments = parser.parse_args()
    web.LOGS.mkdir(parents=True, exist_ok=True)
    web.IsolatedHandler = MeasuredHandler
    if arguments.command == "export":
        for arm in arguments.arms:
            export(arm)
            print(f"Exported {export_directory(arm)}", flush=True)
    elif arguments.command == "sizes":
        for arm in arguments.arms:
            files = sizes(arm)
            for name, (raw, gzipped, brotli) in (files | {"total": tuple(map(sum, zip(*files.values())))}).items():
                print(f"{arm} {name:55} {raw:>10} {gzipped:>10} {brotli:>10}", flush=True)
    else:
        label = arguments.angle + ("-uncapped" if arguments.uncapped else "")
        chrome = ANGLE[arguments.angle] + (UNCAPPED if arguments.uncapped else ())
        for number in range(arguments.runs):
            print(json.dumps(run(arguments.arm, number, chrome, label)), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
