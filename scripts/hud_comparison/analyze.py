#!/usr/bin/env python3
"""Analyzes a HUD comparison campaign against its pre-registered protocol.

Standard library only. Every number the verdicts depend on comes from the
protocol file.
"""
import argparse
import csv
import itertools
import json
import math
import random
import statistics
import sys
from pathlib import Path

import report_page

REPO_ROOT = Path(__file__).resolve().parents[2]
PROTOCOL = REPO_ROOT / "samples/hud-comparison/protocol.json"
EXPORTS = REPO_ROOT / "artifacts/hud-comparison/exports.json"
CLOCK_TICKS_PER_SECOND = 100
MEASURES = {
    "M1": "p95 frame time (ms)",
    "M2": "median frame time (ms)",
    "M3": "p99 frame time (ms)",
    "M4": "share of long frames",
    "M5": "process CPU ms per second",
    "M6": "main-thread CPU ms per second",
    "M7": "median input latency (ms)",
    "M8": "peak RSS (bytes)",
    "M9": "startup (ms)",
}
LANE_OF = {"M1": "unlimited", "M2": "unlimited", "M3": "unlimited", "M4": "presented", "M5": "presented",
           "M6": "presented", "M7": "presented", "M8": "unlimited", "M9": "unlimited"}
DURATIONS = ("commit", "layout", "mount")
# What a budget check measures and prints. The protocol names the ones with a
# budget. M16 is the share of presented frames over 1.2 periods, C − A, and M17
# C's share of damage updates over one period.
QUANTITIES = ["M1", "M3", "M4", "M7", "M8", "M9"] + [f"M10.{kind}" for kind in DURATIONS] + ["M13", "M16", "M17"]
# Parity compares the HUDs' frames at a quarter of their size: a pixel differs
# when one of its channels differs by more than PIXEL_TOLERANCE, and a frame
# when more than FRAME_TOLERANCE of its pixels do.
PIXEL_TOLERANCE = 16
FRAME_TOLERANCE = 0.01


def percentile(values: list[float], fraction: float) -> float:
    """The nearest-rank percentile, which only ever returns an observed value."""
    ordered = sorted(values)
    return ordered[max(0, math.ceil(fraction * len(ordered)) - 1)]


# Per-run measures


def read_frames(run_dir: Path, protocol: dict) -> tuple[list[float], list[int]]:
    start = protocol["warmupFrames"]
    end = start + protocol["windowFrames"]
    frame_ms: list[float] = []
    draw_calls: list[int] = []
    with (run_dir / "frames.csv").open(encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            if start <= int(row["scenario_frame"]) < end:
                frame_ms.append(int(row["frame_usec"]) / 1000.0)
                draw_calls.append(int(row["draw_calls"]))
    return frame_ms, draw_calls


def window_seconds(run: dict, protocol: dict) -> list[dict]:
    start = protocol["warmupFrames"]
    end = start + protocol["windowFrames"]
    return [second for second in run["seconds"] if start <= second["scenarioFrame"] < end]


def cpu_ms_per_second(seconds: list[dict], key: str) -> float:
    first, last = seconds[0], seconds[-1]
    elapsed = (last["usec"] - first["usec"]) / 1e6
    return (last[key] - first[key]) * 1000.0 / CLOCK_TICKS_PER_SECOND / elapsed


def duration_measures(seconds: list[dict]) -> dict:
    """M10: per kind, the p95 of each second's mean duration and the largest
    per-second maximum, from the telemetry totals."""
    result = {}
    readings = [second["telemetry"] for second in seconds if "telemetry" in second]
    for kind in DURATIONS:
        means = []
        maxima = []
        for previous, current in zip(readings, readings[1:]):
            count = current[kind]["count"] - previous[kind]["count"]
            if count > 0:
                means.append((current[kind]["total_usec"] - previous[kind]["total_usec"]) / count / 1000.0)
            maxima.append(current[kind]["max_usec"] / 1000.0)
        if means:
            result[kind] = {"p95MeanMs": percentile(means, 0.95), "maxMs": max(maxima)}
    return result


def run_measures(run_dir: Path, lane: str, protocol: dict) -> dict:
    run = json.loads((run_dir / "run.json").read_text(encoding="utf-8"))
    frame_ms, draw_calls = read_frames(run_dir, protocol)
    seconds = window_seconds(run, protocol)
    measures: dict = {"arm": run["arm"], "lane": lane}
    if lane == "unlimited":
        measures["M1"] = percentile(frame_ms, 0.95)
        measures["M2"] = statistics.median(frame_ms)
        measures["M3"] = percentile(frame_ms, 0.99)
        measures["M8"] = max(second["VmHWM"] for second in run["seconds"])
        measures["M9"] = run["startupMs"]
        measures["M13"] = statistics.median(draw_calls)
    else:
        # The unlimited lane's window can end before the second of the readings these compare.
        measures["M10"] = duration_measures(seconds)
        period_ms = 1000.0 / run["refreshRate"]
        measures["refreshPeriodMs"] = period_ms
        measures["M4"] = sum(1 for value in frame_ms if value > 1.5 * period_ms) / len(frame_ms)
        measures["M16"] = sum(1 for value in frame_ms if value > 1.2 * period_ms) / len(frame_ms)
        measures["M5"] = cpu_ms_per_second(seconds, "processTicks")
        measures["M6"] = cpu_ms_per_second(seconds, "mainThreadTicks")
        start = protocol["warmupFrames"]
        latencies = [sample["ms"] for sample in run["latencies"] if start <= sample["frame"] < start + protocol["windowFrames"]]
        if latencies:
            measures["M7"] = statistics.median(latencies)
            measures["M17"] = sum(1 for value in latencies if value > period_ms) / len(latencies)
    return measures


# Paired statistics


def signed_rank_distribution(ranks: list[float]) -> list[float]:
    """W+ for every sign assignment of the ranks, which is exact for n up to ~20."""
    return [sum(rank for rank, positive in zip(ranks, signs) if positive) for signs in itertools.product((False, True), repeat=len(ranks))]


def midranks(values: list[float]) -> list[float]:
    order = sorted(range(len(values)), key=lambda index: values[index])
    ranks = [0.0] * len(values)
    position = 0
    while position < len(order):
        end = position
        while end + 1 < len(order) and values[order[end + 1]] == values[order[position]]:
            end += 1
        for index in order[position:end + 1]:
            ranks[index] = (position + end) / 2 + 1
        position = end + 1
    return ranks


def wilcoxon_below(differences: list[float], margin: float) -> float:
    """One-sided exact p-value of H0: shift >= margin. Ties get mid-ranks, and
    zeros are ranked and then dropped from the sum (Pratt's method)."""
    shifted = [value - margin for value in differences]
    ranks = midranks([abs(value) for value in shifted])
    kept = [(rank, value) for rank, value in zip(ranks, shifted) if value != 0]
    if not kept:
        return 1.0
    observed = sum(rank for rank, value in kept if value > 0)
    distribution = signed_rank_distribution([rank for rank, _ in kept])
    return sum(1 for statistic in distribution if statistic <= observed + 1e-9) / len(distribution)


def walsh_averages(differences: list[float]) -> list[float]:
    return sorted((differences[i] + differences[j]) / 2 for i in range(len(differences)) for j in range(i, len(differences)))


def hodges_lehmann(differences: list[float], level: float) -> tuple[float, float, float]:
    """The estimate and the exact interval from the Walsh averages."""
    averages = walsh_averages(differences)
    n = len(differences)
    distribution = sorted(signed_rank_distribution(list(range(1, n + 1))))
    tail = (1 - level) / 2
    # The largest c with P(W+ < c) <= tail.
    critical = 0
    for c in range(0, len(averages) + 1):
        if sum(1 for statistic in distribution if statistic < c) / len(distribution) <= tail:
            critical = c
        else:
            break
    critical = max(critical, 1)
    return statistics.median(averages), averages[critical - 1], averages[len(averages) - critical]


def holm(p_values: dict[str, float]) -> dict[str, float]:
    ordered = sorted(p_values, key=lambda key: p_values[key])
    adjusted = {}
    running = 0.0
    for position, key in enumerate(ordered):
        running = max(running, min(1.0, (len(ordered) - position) * p_values[key]))
        adjusted[key] = running
    return adjusted


LOG_RATIO_MEASURES = ("M1", "M2", "M3", "M5", "M6")


def paired_value(measure: str, c_value: float, other: float) -> float:
    return math.log(c_value / other) if measure in LOG_RATIO_MEASURES else c_value - other


def margin_for(measure: str, protocol: dict, b_values: list[float], refresh_period_ms: float) -> float:
    margin = protocol["margins"][measure]
    if "ratio" in margin:
        value = math.log(margin["ratio"])
        if "floorMs" in margin:
            b_median = statistics.median(b_values)
            value = max(value, math.log((b_median + margin["floorMs"]) / b_median))
        return value
    if "refreshPeriods" in margin:
        return margin["refreshPeriods"] * refresh_period_ms
    return margin["absolute"]


# Campaign


def load_campaign(campaign: Path, protocol: dict) -> dict:
    """Every valid run's measures, by lane, slot and arm. Invalid runs and their
    redos are listed but not measured."""
    attempts = json.loads((campaign / "attempts.json").read_text(encoding="utf-8"))
    measures: dict = {"unlimited": {}, "presented": {}}
    for attempt in attempts:
        if not attempt["valid"]:
            continue
        lane = attempt["lane"]
        run = run_measures(campaign / attempt["dir"], lane, protocol)
        measures[lane].setdefault(attempt["slot"], {})[attempt["export"]] = run
    return {"attempts": attempts, "measures": measures}


def complete_slots(lane_measures: dict, arms: tuple[str, ...]) -> list[int]:
    return sorted(slot for slot, runs in lane_measures.items() if all(arm in runs for arm in arms))


def compare(campaign: dict, protocol: dict) -> dict:
    results = {}
    refresh = []
    for slot_runs in campaign["measures"]["presented"].values():
        refresh += [run["refreshPeriodMs"] for run in slot_runs.values() if "refreshPeriodMs" in run]
    refresh_period = statistics.median(refresh) if refresh else 1000.0 / 60
    for measure in [protocol["primary"]] + protocol["secondary"]:
        lane = campaign["measures"][LANE_OF[measure]]
        slots = [slot for slot in complete_slots(lane, ("B", "C")) if measure in lane[slot]["B"] and measure in lane[slot]["C"]]
        b_values = [lane[slot]["B"][measure] for slot in slots]
        differences = [paired_value(measure, lane[slot]["C"][measure], lane[slot]["B"][measure]) for slot in slots]
        margin = margin_for(measure, protocol, b_values, refresh_period)
        estimate, lower, upper = hodges_lehmann(differences, 0.95) if len(differences) > 1 else (float("nan"),) * 3
        results[measure] = {
            "name": MEASURES[measure],
            "slots": slots,
            "differences": differences,
            "margin": margin,
            "estimate": estimate,
            "interval": [lower, upper],
            "p": wilcoxon_below(differences, margin) if differences else 1.0,
            "medians": {arm: statistics.median(lane[slot][arm][measure] for slot in slots) for arm in ("B", "C")} if slots else {},
        }
    alpha = protocol["alpha"]
    primary = results[protocol["primary"]]
    primary["verdict"] = "non-inferior" if primary["p"] < alpha else ("worse" if primary["interval"][0] > primary["margin"] else "inconclusive")
    adjusted = holm({measure: results[measure]["p"] for measure in protocol["secondary"]})
    for measure in protocol["secondary"]:
        result = results[measure]
        result["adjustedP"] = adjusted[measure]
        if adjusted[measure] < alpha:
            result["verdict"] = "non-inferior"
        elif result["interval"][0] > result["margin"]:
            result["verdict"] = "worse"
        else:
            result["verdict"] = "inconclusive"
    return results


def describe(campaign: dict) -> dict:
    """M10, M13 and the C - A differences: medians and intervals only."""
    unlimited, presented = campaign["measures"]["unlimited"], campaign["measures"]["presented"]
    description: dict = {"M10": {}, "M13": {}, "C-A": {}}
    for kind in DURATIONS:
        values = [presented[slot]["C"]["M10"][kind] for slot in complete_slots(presented, ("C",)) if kind in presented[slot]["C"]["M10"]]
        if values:
            description["M10"][kind] = {"p95MeanMs": statistics.median(v["p95MeanMs"] for v in values), "maxMs": max(v["maxMs"] for v in values)}
    slots = complete_slots(unlimited, ("B", "C"))
    description["M13"] = {
        "perSlot": {slot: unlimited[slot]["C"]["M13"] - unlimited[slot]["B"]["M13"] for slot in slots},
        "medians": {arm: statistics.median(unlimited[slot][arm]["M13"] for slot in slots) for arm in ("A", "B", "C") if slots and all(arm in unlimited[slot] for slot in slots)},
    }
    for measure in ("M1", "M2", "M3", "M4", "M5", "M6", "M8", "M9"):
        lane = campaign["measures"][LANE_OF[measure]]
        slots = complete_slots(lane, ("A", "C"))
        if len(slots) > 1:
            differences = [paired_value(measure, lane[slot]["C"][measure], lane[slot]["A"][measure]) for slot in slots]
            estimate, lower, upper = hodges_lehmann(differences, 0.95)
            description["C-A"][measure] = {"estimate": estimate, "interval": [lower, upper], "scale": "log ratio" if measure in ("M1", "M2", "M3", "M5", "M6") else "difference"}
    return description


# Descriptive comparisons


DRAW_CALLS = "median draw calls per frame"


def comparison_value(measure: str, runs: dict, comparison: dict) -> float:
    """One slot's paired value of the pair, less the minus pair's, so that a
    template's own effect on both cancels."""
    def paired(pair: list[str]) -> float:
        return paired_value(measure, runs[pair[0]][measure], runs[pair[1]][measure])
    value = paired(comparison["pair"])
    return value - paired(comparison["minus"]) if "minus" in comparison else value


def describe_comparisons(campaign: dict, protocol: dict) -> dict:
    """Each comparison's estimate and interval per measure, over the slots
    where every export it names measured it. Arm A has no latency, so a
    comparison with an A export has no M7."""
    results: dict = {}
    for comparison in protocol["comparisons"]:
        named = comparison["pair"] + comparison.get("minus", [])
        rows = results[comparison["name"]] = {}
        for measure in protocol["measures"]:
            lane = campaign["measures"]["unlimited" if measure == "M13" else LANE_OF[measure]]
            slots = [slot for slot in complete_slots(lane, tuple(named)) if all(measure in lane[slot][export] for export in named)]
            if len(slots) < 2:
                continue
            values = [comparison_value(measure, lane[slot], comparison) for slot in slots]
            estimate, lower, upper = hodges_lehmann(values, protocol["level"])
            rows[measure] = {
                "name": MEASURES.get(measure, DRAW_CALLS),
                "scale": "log ratio" if measure in LOG_RATIO_MEASURES else "difference",
                "slots": slots,
                "values": values,
                "estimate": estimate,
                "interval": [lower, upper],
                "medians": {export: statistics.median(lane[slot][export][measure] for slot in slots) for export in dict.fromkeys(named)},
            }
    return {"level": protocol["level"], "results": results}


# Budgets


def differing_share(first: bytes, second: bytes) -> float:
    """The share of two RGB frames' pixels that differ."""
    pixels = range(0, len(first), 3)
    differing = sum(1 for i in pixels if max(abs(a - b) for a, b in zip(first[i:i + 3], second[i:i + 3])) > PIXEL_TOLERANCE)
    return differing / len(pixels)


def budget_quantities(unlimited: dict, presented: dict) -> dict[str, dict[int, float]]:
    """Each quantity by slot: C against A, or C's own value."""
    quantities: dict[str, dict[int, float]] = {name: {} for name in QUANTITIES}
    for slot in complete_slots(unlimited, ("A", "C")):
        a, c = unlimited[slot]["A"], unlimited[slot]["C"]
        quantities["M1"][slot] = math.log(c["M1"] / a["M1"])
        quantities["M3"][slot] = math.log(c["M3"] / a["M3"])
        quantities["M8"][slot] = c["M8"] - a["M8"]
        quantities["M9"][slot] = c["M9"] - a["M9"]
    for slot in complete_slots(presented, ("A", "C")):
        a, c = presented[slot]["A"], presented[slot]["C"]
        for kind in DURATIONS:
            if kind in c["M10"]:
                quantities[f"M10.{kind}"][slot] = c["M10"][kind]["p95MeanMs"]
        quantities["M4"][slot] = c["M4"] - a["M4"]
        quantities["M16"][slot] = c["M16"] - a["M16"]
        if "M7" in c:
            quantities["M7"][slot] = c["M7"]
            quantities["M17"][slot] = c["M17"]
    for slot in complete_slots(unlimited, ("C",)):
        quantities["M13"][slot] = unlimited[slot]["C"]["M13"]
    return quantities


def budgets(quantities: dict[str, dict[int, float]], protocol: dict) -> dict:
    """Prediction bounds of the protocol's budgeted quantities for a check of
    slotsPerCheck slots. Draw calls don't drift with load, so their budget is
    the most C issued."""
    settings = protocol["budgetBootstrap"]
    generator = random.Random(protocol["seed"])
    level = 1 - 0.025 / len([name for name in protocol["budgeted"] if name != "M13"])
    result = {}
    for name in protocol["budgeted"]:
        values = list(quantities[name].values())
        if not values:
            continue
        if name == "M13":
            result[name] = max(values)
            continue
        medians = [statistics.median(generator.choices(values, k=settings["slotsPerCheck"])) for _ in range(settings["resamples"])]
        result[name] = percentile(medians, level)
    return {"level": level, "slotsPerCheck": settings["slotsPerCheck"], "budgets": result}


def check_against(quantities: dict[str, dict[int, float]], budget: dict) -> dict[str, bool]:
    """Whether each budgeted quantity's median over the check's slots exceeds
    its budget. Draw calls fail when any slot exceeds."""
    exceeded = {}
    for name, bound in budget["budgets"].items():
        values = list(quantities.get(name, {}).values())
        if not values:
            continue
        exceeded[name] = (max(values) if name == "M13" else statistics.median(values)) > bound
    return exceeded


def check_round(quantities: dict[str, dict[int, float]], budget: dict, failing: set[str] | None) -> tuple[str, set[str]]:
    """One round of a budget check, given what failed the round before. Returns
    ("passed", set()), ("repeat", the quantities still over budget), or a
    failure: ("unmeasured", what no valid slot measured), or ("draw calls",
    {"M13"}), which don't drift with load and so fail without a repeat."""
    missing = {name for name in budget["budgets"] if not quantities.get(name)}
    if missing:
        return "unmeasured", missing
    over = {name for name, value in check_against(quantities, budget).items() if value}
    if "M13" in over:
        return "draw calls", {"M13"}
    failing = over if failing is None else failing & over
    return ("repeat", failing) if failing else ("passed", set())


# Probe self-check


def self_check(result: dict) -> list[str]:
    """Each busy loop must add its own length, within 10% plus 0.2 ms, to the
    median frame time."""
    medians = [statistics.median(times) / 1000.0 for times in result["frameUsec"]]
    failures = []
    for loop, median in zip(result["loopsMs"][1:], medians[1:]):
        added = median - medians[0]
        if abs(added - loop) > 0.1 * loop + 0.2:
            failures.append(f"a {loop} ms loop added {added:.2f} ms")
    return failures


# Report


def comparisons_markdown(comparisons: dict) -> list[str]:
    lines = ["## Comparisons", "", f"| Comparison | Measure | Name | Scale | Estimate | {comparisons['level']:.0%} interval | Slots | Medians |", "|---|---|---|---|---|---|---|---|"]
    for name, rows in comparisons["results"].items():
        for measure, row in rows.items():
            medians = ", ".join(f"{export} {value:.4g}" for export, value in row["medians"].items())
            lines.append(
                f"| {name} | {measure} | {row['name']} | {row['scale']} | {row['estimate']:.4g} | "
                f"[{row['interval'][0]:.4g}, {row['interval'][1]:.4g}] | {len(row['slots'])} | {medians} |"
            )
    return lines + ["", "A minus comparison subtracts the second pair's value from the first's in each slot.", ""]


def report_markdown(summary: dict) -> str:
    lines = ["# HUD comparison report", ""]
    if summary.get("rehearsal"):
        lines += ["Rehearsal: no verdicts.", ""]
    if "comparisons" in summary:
        lines += comparisons_markdown(summary["comparisons"])
    else:
        lines += verdicts_markdown(summary)
    lines += ["## Descriptive measures", "", "```json", json.dumps(summary.get("description", {}), indent=2), "```", ""]
    if "budgets" in summary:
        lines += ["## Budgets", "", "```json", json.dumps(summary["budgets"], indent=2), "```", ""]
    lines += runs_markdown(summary)
    return "\n".join(lines) + "\n"


def verdicts_markdown(summary: dict) -> list[str]:
    lines = ["## Verdicts (C against B)", "", "| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |", "|---|---|---|---|---|---|---|---|"]
    for measure, result in summary.get("comparison", {}).items():
        lines.append(
            f"| {measure} | {result['name']} | {result['margin']:.4g} | {result['estimate']:.4g} | "
            f"[{result['interval'][0]:.4g}, {result['interval'][1]:.4g}] | {result['p']:.4g} | "
            f"{result.get('adjustedP', float('nan')):.4g} | {result.get('verdict', '-')} |"
        )
    lines += ["", "Ratio measures are compared as log ratios; the margin column is on the same scale.", ""]
    lines += ["## Medians by arm", ""]
    for measure, result in summary.get("comparison", {}).items():
        medians = ", ".join(f"{arm} {value:.4g}" for arm, value in result["medians"].items())
        lines.append(f"- {measure} ({result['name']}): {medians}")
    return lines + [""]


def runs_markdown(summary: dict) -> list[str]:
    lines = ["## Runs", "", "| Lane | Slot | Export | " + " | ".join(MEASURES) + " | M13 |", "|---|---|---|" + "---|" * (len(MEASURES) + 1)]
    for lane, slots in summary["runs"].items():
        for slot, runs in sorted(slots.items()):
            for export, run in runs.items():
                cells = [f"{run[measure]:.4g}" if measure in run else "" for measure in list(MEASURES) + ["M13"]]
                lines.append(f"| {lane} | {slot} | {export} | " + " | ".join(cells) + " |")
    lines += [""]
    lines += ["## Attempts", "", "| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |", "|---|---|---|---|---|---|---|---|---|"]
    for attempt in summary["attempts"]:
        host = attempt.get("host", {})
        lines.append(
            f"| {attempt['lane']} | {attempt['slot']} | {attempt['export']} | {attempt['attempt']} | {attempt['valid']} | "
            f"{attempt.get('reason', '')} | {host.get('load', '')} | {host.get('governor', '')} | {host.get('temperatureC', '')} |"
        )
    return lines


def analyze(campaign_dir: Path, protocol: dict, rehearsal: bool, exports: Path = EXPORTS) -> dict:
    campaign = load_campaign(campaign_dir, protocol)
    summary: dict = {"campaign": campaign_dir.name, "rehearsal": rehearsal, "attempts": campaign["attempts"], "runs": campaign["measures"]}
    if not rehearsal and "comparisons" in protocol:
        summary["comparisons"] = describe_comparisons(campaign, protocol)
    elif not rehearsal:
        summary["comparison"] = compare(campaign, protocol)
        summary["description"] = describe(campaign)
    if not rehearsal and "budgeted" in protocol:
        quantities = budget_quantities(campaign["measures"]["unlimited"], campaign["measures"]["presented"])
        summary["budgets"] = budgets(quantities, protocol)
    if exports.is_file():
        summary.setdefault("description", {})["M12"] = json.loads(exports.read_text(encoding="utf-8"))["exports"]
    return summary


def budgets_file(protocol: dict) -> Path:
    if "budgets" not in protocol:
        raise SystemExit("The protocol names no budgets.")
    return REPO_ROOT / protocol["budgets"]


def write_budgets(summary: dict, protocol: dict) -> None:
    file = budgets_file(protocol)
    missing = set(protocol["budgeted"]) - set(summary.get("budgets", {}).get("budgets", {}))
    if missing:
        raise SystemExit(f"The campaign measured no budget for {', '.join(sorted(missing))}.")
    file.write_text(json.dumps(summary["budgets"], indent=2) + "\n", encoding="utf-8")


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("campaign", type=Path)
    parser.add_argument("--protocol", type=Path, default=PROTOCOL)
    parser.add_argument("--rehearsal", action="store_true", help="write the report without verdicts")
    parser.add_argument("--exports", type=Path, default=EXPORTS, help="the export.py manifest whose sizes the report lists")
    parser.add_argument("--write-budgets", action="store_true", help="write the campaign's budgets to the file the protocol names")
    arguments = parser.parse_args(argv)
    protocol = json.loads(arguments.protocol.read_text(encoding="utf-8"))
    summary = analyze(arguments.campaign, protocol, arguments.rehearsal, arguments.exports)
    (arguments.campaign / "report.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    (arguments.campaign / "report.md").write_text(report_markdown(summary), encoding="utf-8")
    if arguments.write_budgets:
        write_budgets(summary, protocol)
    page = report_page.write(arguments.campaign, summary, protocol)
    print(f"Wrote {arguments.campaign / 'report.md'} and {page}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
