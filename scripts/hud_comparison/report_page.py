"""Writes report.html: a self-contained page that charts a HUD comparison
campaign, its verdicts and every run, beside report.md.

Standard library only. The page reads the analysis summary and, for the
distributions, each valid run's frames and latencies.
"""
import csv
import json
import math
import statistics
from pathlib import Path

TEMPLATE = Path(__file__).with_name("report_page.html")
DATA_MARKER = "__REPORT_DATA__"
PROBABILITIES = [step / 100 for step in range(1, 100)] + [0.995, 0.999]


def quantiles(values: list[float]) -> list[float]:
    """Nearest-rank quantiles at PROBABILITIES, so every point is an observed value."""
    ordered = sorted(values)
    return [ordered[max(0, math.ceil(p * len(ordered)) - 1)] for p in PROBABILITIES]


def window_frame_ms(run_dir: Path, protocol: dict) -> list[float]:
    start = protocol["warmupFrames"]
    end = start + protocol["windowFrames"]
    with (run_dir / "frames.csv").open(encoding="utf-8") as handle:
        return [int(row["frame_usec"]) / 1000.0 for row in csv.DictReader(handle) if start <= int(row["scenario_frame"]) < end]


def window_latencies(run: dict, protocol: dict) -> list[float]:
    start = protocol["warmupFrames"]
    end = start + protocol["windowFrames"]
    return [sample["ms"] for sample in run["latencies"] if start <= sample["frame"] < end]


def distributions(campaign_dir: Path, attempts: list[dict], protocol: dict) -> dict:
    """Per lane and export: frame-time quantiles over every valid run, the
    median across runs of each window frame (the scenario is the same in every
    run, so frame n is the same moment of it), latency quantiles, and whether
    the presented lane waited for V-Sync or a frame-rate limit."""
    frames: dict = {}
    latencies: dict = {}
    vsync: set[bool] = set()
    for attempt in attempts:
        if not attempt["valid"]:
            continue
        run_dir = campaign_dir / attempt["dir"]
        frames.setdefault(attempt["lane"], {}).setdefault(attempt["export"], []).append(window_frame_ms(run_dir, protocol))
        if attempt["lane"] == "presented":
            run = json.loads((run_dir / "run.json").read_text(encoding="utf-8"))
            latencies.setdefault(attempt["export"], []).extend(window_latencies(run, protocol))
            vsync.add(bool(run["vsync"]))
    result: dict = {"probabilities": PROBABILITIES, "frameQuantiles": {}, "frameTrace": {}, "latencyQuantiles": {},
                    "presentedVsync": vsync != {False}}
    for lane, exports in frames.items():
        result["frameQuantiles"][lane] = {name: quantiles([ms for run in runs for ms in run]) for name, runs in exports.items()}
        result["frameTrace"][lane] = {name: [round(statistics.median(frame), 3) for frame in zip(*runs)] for name, runs in exports.items()}
    result["latencyQuantiles"] = {name: quantiles(samples) for name, samples in latencies.items() if samples}
    return result


def without_nan(value):
    """JSON has no NaN, which the analysis uses for estimates it could not make."""
    if isinstance(value, float) and not math.isfinite(value):
        return None
    if isinstance(value, dict):
        return {str(key): without_nan(item) for key, item in value.items()}
    if isinstance(value, list):
        return [without_nan(item) for item in value]
    return value


def page_data(summary: dict, campaign_dir: Path, protocol: dict) -> dict:
    return without_nan({
        "campaign": summary["campaign"],
        "rehearsal": summary["rehearsal"],
        "warmupFrames": protocol["warmupFrames"],
        "comparison": summary.get("comparison", {}),
        "comparisons": summary.get("comparisons"),
        "description": summary.get("description", {}),
        "budgets": summary.get("budgets"),
        "runs": summary["runs"],
        "attempts": summary["attempts"],
        **distributions(campaign_dir, summary["attempts"], protocol),
    })


def render(data: dict) -> str:
    # "</" inside the JSON would end the script element that holds it.
    payload = json.dumps(data, allow_nan=False, separators=(",", ":")).replace("</", "<\\/")
    return TEMPLATE.read_text(encoding="utf-8").replace(DATA_MARKER, payload)


def write(campaign_dir: Path, summary: dict, protocol: dict) -> Path:
    path = campaign_dir / "report.html"
    path.write_text(render(page_data(summary, campaign_dir, protocol)), encoding="utf-8")
    return path
