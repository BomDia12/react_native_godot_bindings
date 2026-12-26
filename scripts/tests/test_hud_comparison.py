import json
import math
import shutil
import sys
import tempfile
import unittest
from unittest import mock
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "hud_comparison"))

import analyze  # noqa: E402
import export  # noqa: E402
import report_page  # noqa: E402
import run as hud_run  # noqa: E402

REPO_ROOT = Path(__file__).resolve().parents[2]
PROTOCOL = json.loads((REPO_ROOT / "samples/hud-comparison/protocol.json").read_text(encoding="utf-8"))
REACT_UI_PROTOCOL = json.loads((REPO_ROOT / "samples/hud-comparison/protocol-react-ui.json").read_text(encoding="utf-8"))
STRESS_PROTOCOL = json.loads((REPO_ROOT / "samples/hud-comparison/protocol-stress.json").read_text(encoding="utf-8"))
SLOTS = range(12)


def run(arm: str, lane: str, value: float, refresh_ms: float = 1000 / 60) -> dict:
    """Synthetic per-run measures in which every measure scales with value."""
    measures = {"arm": arm, "lane": lane}
    if lane == "unlimited":
        measures.update({"M1": 2.0 * value, "M2": 1.5 * value, "M3": 3.0 * value, "M8": 300e6 * value, "M9": 900 * value, "M13": 40 * value})
    else:
        measures.update({"refreshPeriodMs": refresh_ms, "M4": 0.002 * value, "M5": 400 * value, "M6": 250 * value, "M7": 20 * value,
                         "M16": 0.003 * value, "M17": 0.01 * value,
                         "M10": {kind: {"p95MeanMs": 1.0 * value, "maxMs": 2.0 * value} for kind in analyze.DURATIONS}})
    return measures


def campaign(c_scale, b_scale=lambda slot: 1.0, skip=()) -> dict:
    """A campaign whose C values are c_scale(slot) times A's and B's."""
    measures = {"unlimited": {}, "presented": {}}
    for lane in measures:
        for slot in SLOTS:
            runs = {"A": run("A", lane, 0.9), "B": run("B", lane, b_scale(slot)), "C": run("C", lane, c_scale(slot))}
            for export_name in skip:
                if export_name[0] == slot:
                    runs.pop(export_name[1])
            measures[lane][slot] = runs
    return {"attempts": [], "measures": measures}


class StatisticsTests(unittest.TestCase):
    def test_exact_wilcoxon_matches_the_table_for_twelve_slots(self):
        # With ranks 1..12, W+ = 13 has P(W+ <= 13) = 87/4096, the table's
        # one-sided 2.5% critical value for n = 12.
        positive_ranks = {1, 12}  # W+ = 13
        differences = [rank if rank in positive_ranks else -rank for rank in range(1, 13)]
        self.assertAlmostEqual(analyze.wilcoxon_below(differences, 0), 87 / 4096)
        self.assertAlmostEqual(analyze.wilcoxon_below([-1.0] * 12, 0), 1 / 4096)

    def test_ties_get_midranks_and_zeros_are_dropped_after_ranking(self):
        self.assertEqual(analyze.midranks([3.0, 1.0, 3.0, 2.0]), [3.5, 1.0, 3.5, 2.0])
        # The zero takes rank 1 and leaves the sum; the positive value keeps rank 2.
        self.assertAlmostEqual(analyze.wilcoxon_below([0.0, 1.0, -2.0], 0), 0.5)

    def test_hodges_lehmann_interval_agrees_with_the_test(self):
        differences = [0.01 * slot - 0.2 for slot in SLOTS]
        estimate, lower, upper = analyze.hodges_lehmann(differences, 0.95)
        self.assertLess(lower, estimate)
        self.assertLess(estimate, upper)
        self.assertEqual(analyze.wilcoxon_below(differences, upper + 1e-9) < 0.025, True)
        self.assertEqual(analyze.wilcoxon_below(differences, upper - 0.02) < 0.025, False)

    def test_holm_orders_and_caps_the_adjusted_values(self):
        adjusted = analyze.holm({"a": 0.01, "b": 0.04, "c": 0.03})
        self.assertAlmostEqual(adjusted["a"], 0.03)
        self.assertAlmostEqual(adjusted["c"], 0.06)
        self.assertAlmostEqual(adjusted["b"], 0.06)
        self.assertEqual(analyze.holm({"a": 0.9, "b": 0.8})["a"], 1.0)

    def test_every_margin_kind(self):
        self.assertAlmostEqual(analyze.margin_for("M2", PROTOCOL, [10.0, 10.0], 16.7), math.log(1.10))
        # A 1 ms frame: the 0.25 ms floor is wider than 10%.
        self.assertAlmostEqual(analyze.margin_for("M2", PROTOCOL, [1.0, 1.0], 16.7), math.log(1.25))
        self.assertAlmostEqual(analyze.margin_for("M7", PROTOCOL, [], 6.944), 6.944)
        self.assertEqual(analyze.margin_for("M9", PROTOCOL, [], 16.7), 250)


class VerdictTests(unittest.TestCase):
    def test_clearly_worse(self):
        results = analyze.compare(campaign(lambda slot: 1.5 + 0.01 * slot), PROTOCOL)
        self.assertEqual(results["M1"]["verdict"], "worse")
        self.assertEqual(results["M5"]["verdict"], "worse")

    def test_within_the_margin(self):
        results = analyze.compare(campaign(lambda slot: 1.0 + 0.001 * (slot - 6)), PROTOCOL)
        self.assertEqual(results["M1"]["verdict"], "non-inferior")
        for measure in PROTOCOL["secondary"]:
            self.assertEqual(results[measure]["verdict"], "non-inferior", measure)

    def test_inconclusive(self):
        # Slots straddle the 10% margin of a measure without a floor.
        results = analyze.compare(campaign(lambda slot: 1.1 + (0.05 if slot % 2 else -0.05)), PROTOCOL)
        self.assertEqual(results["M5"]["verdict"], "inconclusive")

    def test_an_excluded_slot_leaves_the_paired_analysis(self):
        results = analyze.compare(campaign(lambda slot: 1.0, skip=[(3, "C")]), PROTOCOL)
        self.assertNotIn(3, results["M1"]["slots"])
        self.assertEqual(len(results["M1"]["slots"]), 11)

    def test_secondary_verdicts_use_holm_adjusted_values(self):
        results = analyze.compare(campaign(lambda slot: 1.0), PROTOCOL)
        adjusted = analyze.holm({measure: results[measure]["p"] for measure in PROTOCOL["secondary"]})
        for measure in PROTOCOL["secondary"]:
            self.assertEqual(results[measure]["adjustedP"], adjusted[measure])


class BudgetTests(unittest.TestCase):
    def test_budgets_are_reproducible_from_the_seed(self):
        measures = campaign(lambda slot: 1.0 + 0.01 * slot)["measures"]
        quantities = analyze.budget_quantities(measures["unlimited"], measures["presented"])
        first = analyze.budgets(quantities, PROTOCOL)
        second = analyze.budgets(quantities, PROTOCOL)
        self.assertEqual(first, second)
        self.assertEqual(set(first["budgets"]), set(PROTOCOL["budgeted"]))
        self.assertAlmostEqual(first["level"], 1 - 0.025 / 8)

    def test_the_committed_budgets_cover_what_the_protocol_names(self):
        committed = json.loads(analyze.budgets_file(PROTOCOL).read_text(encoding="utf-8"))
        self.assertEqual(set(committed["budgets"]), set(PROTOCOL["budgeted"]))
        self.assertEqual(committed["slotsPerCheck"], PROTOCOL["budgetBootstrap"]["slotsPerCheck"])

    def test_draw_call_budget_is_the_most_draw_calls_c_issued(self):
        measures = campaign(lambda slot: 1.0 + 0.01 * slot, b_scale=lambda slot: 2.0)["measures"]
        quantities = analyze.budget_quantities(measures["unlimited"], measures["presented"])
        self.assertAlmostEqual(analyze.budgets(quantities, PROTOCOL)["budgets"]["M13"], 40 * 1.11)

    def test_reported_quantities_are_printed_without_a_budget(self):
        measures = campaign(lambda slot: 2.0)["measures"]
        quantities = analyze.budget_quantities(measures["unlimited"], measures["presented"])
        self.assertAlmostEqual(quantities["M16"][0], 0.003 * 2.0 - 0.003 * 0.9)
        self.assertAlmostEqual(quantities["M17"][0], 0.01 * 2.0)
        self.assertNotIn("M16", analyze.budgets(quantities, PROTOCOL)["budgets"])
        budget = {"budgets": {"M9": 2000.0}}
        self.assertEqual(analyze.check_round(quantities, budget, None), ("passed", set()))

    def test_a_check_fails_only_the_quantities_over_budget(self):
        budget = {"budgets": {"M9": 100.0, "M13": 5.0}}
        exceeded = analyze.check_against({"M9": {0: 90.0, 1: 120.0, 2: 95.0}, "M13": {0: 4.0, 1: 6.0}}, budget)
        self.assertEqual(exceeded, {"M9": False, "M13": True})

    def test_a_round_without_a_measured_quantity_fails(self):
        budget = {"budgets": {"M7": 17.0, "M9": 100.0}}
        self.assertEqual(analyze.check_round({"M7": {}, "M9": {0: 90.0}}, budget, None), ("unmeasured", {"M7"}))
        self.assertEqual(analyze.check_round({}, budget, None), ("unmeasured", {"M7", "M9"}))

    def test_draw_calls_fail_without_a_repeat(self):
        budget = {"budgets": {"M9": 100.0, "M13": 5.0}}
        self.assertEqual(analyze.check_round({"M9": {0: 90.0}, "M13": {0: 6.0}}, budget, None), ("draw calls", {"M13"}))

    def test_a_quantity_over_budget_fails_only_when_it_repeats(self):
        budget = {"budgets": {"M7": 17.0, "M9": 100.0}}
        over = {"M7": {0: 18.0}, "M9": {0: 120.0}}
        self.assertEqual(analyze.check_round(over, budget, None), ("repeat", {"M7", "M9"}))
        self.assertEqual(analyze.check_round({"M7": {0: 18.0}, "M9": {0: 90.0}}, budget, {"M7", "M9"}), ("repeat", {"M7"}))
        self.assertEqual(analyze.check_round({"M7": {0: 16.0}, "M9": {0: 120.0}}, budget, {"M7"}), ("passed", set()))


class SelfCheckTests(unittest.TestCase):
    def test_recomputes_the_self_check(self):
        baseline = [2000] * 300
        good = {"loopsMs": [0, 2, 5], "frameUsec": [baseline, [4050] * 300, [7100] * 300]}
        self.assertEqual(analyze.self_check(good), [])
        bad = {"loopsMs": [0, 2, 5], "frameUsec": [baseline, [4050] * 300, [9000] * 300]}
        self.assertEqual(len(analyze.self_check(bad)), 1)


class RunMeasureTests(unittest.TestCase):
    def test_reads_a_recorded_run(self):
        with tempfile.TemporaryDirectory() as directory:
            run_dir = Path(directory)
            rows = ["frame,scenario_frame,usec,frame_usec,draw_calls"]
            rows += [f"{n},{n},{n * 2000},{30000 if n % 10 == 0 else 22000 if n % 20 == 5 else 2000},{30}" for n in range(PROTOCOL["warmupFrames"] + PROTOCOL["windowFrames"])]
            (run_dir / "frames.csv").write_text("\n".join(rows) + "\n", encoding="utf-8")
            seconds = [{"usec": second * 1_000_000, "scenarioFrame": 300 + second * 500, "processTicks": second * 50, "mainThreadTicks": second * 30, "VmRSS": 1, "VmHWM": 500 + second,
                        "telemetry": {kind: {"count": second * 10, "total_usec": second * 400, "max_usec": 90} for kind in analyze.DURATIONS}} for second in range(8)]
            (run_dir / "run.json").write_text(json.dumps({"arm": "B", "seconds": seconds, "startupMs": 800, "refreshRate": 60.0,
                                                          "latencies": [{"frame": 400, "ms": 16.0}, {"frame": 500, "ms": 20.0}, {"frame": 600, "ms": 12.0}, {"frame": 10, "ms": 99.0}]}),
                                                          encoding="utf-8")
            unlimited = analyze.run_measures(run_dir, "unlimited", PROTOCOL)
            self.assertEqual(unlimited["M2"], 2.0)
            self.assertEqual(unlimited["M3"], 30.0)
            self.assertEqual(unlimited["M8"], 507)
            self.assertNotIn("M10", unlimited)
            presented = analyze.run_measures(run_dir, "presented", PROTOCOL)
            self.assertAlmostEqual(presented["M4"], 0.1)
            self.assertAlmostEqual(presented["M16"], 0.15)
            self.assertAlmostEqual(presented["M17"], 1 / 3)
            self.assertAlmostEqual(presented["M5"], 500.0)
            self.assertEqual(presented["M7"], 16.0)
            self.assertAlmostEqual(presented["M10"]["mount"]["p95MeanMs"], 0.04)


def react_ui_campaign(scale: dict) -> dict:
    """A campaign of the godot-react-ui protocol whose exports' values are
    scale[export](slot)."""
    measures = {"unlimited": {}, "presented": {}}
    for lane in measures:
        for slot in SLOTS:
            measures[lane][slot] = {name: run(name[0], lane, value(slot)) for name, value in scale.items()}
            for name in ("A", "A-js"):
                measures[lane][slot][name].pop("M7", None)
    return {"attempts": [], "measures": measures}


class ReactUiProtocolTests(unittest.TestCase):
    def test_slots_balance_positions_and_first_order_carryover(self):
        exports = REACT_UI_PROTOCOL["exports"]
        slots = REACT_UI_PROTOCOL["slots"]
        repeats = len(slots) // len(exports)
        for order in slots:
            self.assertEqual(sorted(order), sorted(exports))
        for position in range(len(exports)):
            column = [order[position] for order in slots]
            self.assertEqual({column.count(name) for name in exports}, {repeats})
        followers = [(order[i], order[i + 1]) for order in slots for i in range(len(order) - 1)]
        for first in exports:
            for second in exports:
                if first != second:
                    self.assertEqual(followers.count((first, second)), repeats, (first, second))

    def test_describes_a_pair_and_a_minus_comparison(self):
        scale = {"A": lambda slot: 0.9, "B": lambda slot: 1.0, "C": lambda slot: 1.2, "A-js": lambda slot: 1.0,
                 "B-js": lambda slot: 1.1 + 0.01 * slot, "D": lambda slot: 1.5 * (1.1 + 0.01 * slot)}
        results = analyze.describe_comparisons(react_ui_campaign(scale), REACT_UI_PROTOCOL)["results"]
        self.assertAlmostEqual(results["D − B"]["M1"]["estimate"], math.log(1.5))
        self.assertAlmostEqual(results["D − C, each over its own B"]["M1"]["estimate"], math.log(1.5) - math.log(1.2))
        # The latency difference is 20 * 0.5 * B-js's value, whose median is 1.155.
        self.assertAlmostEqual(results["D − B"]["M7"]["estimate"], 10 * 1.155)
        self.assertAlmostEqual(results["D − B"]["M13"]["medians"]["D"], 40 * 1.5 * 1.155)
        self.assertNotIn("M7", results["D − A"])
        self.assertEqual(len(results["C − A"]["M1"]["slots"]), 12)


class LibraryFreeTests(unittest.TestCase):
    def test_the_arms_without_react_native_name_no_library_class(self):
        with tempfile.TemporaryDirectory() as directory:
            staged = Path(directory)
            for script in (REPO_ROOT / "samples/hud-comparison").glob("*.gd"):
                if script.name != "arm_react.gd":
                    shutil.copy2(script, staged / script.name)
            for name in export.STATE_SCRIPTS:
                shutil.copy2(REPO_ROOT / "samples/game-ui/game" / name, staged / name)
            self.assertEqual(export.library_dependencies(staged), {})
            shutil.copy2(REPO_ROOT / "samples/game-ui/game/bindings.gd", staged / "bindings.gd")
            self.assertIn("RNSceneBinding", export.library_dependencies(staged)["bindings.gd"])

    def test_strings_and_comments_name_nothing(self):
        with tempfile.TemporaryDirectory() as directory:
            script = Path(directory) / "probe.gd"
            script.write_text('# ReactNativeRootView\nvar host = Engine.get_singleton("ReactNativeHost")\n', encoding="utf-8")
            self.assertEqual(export.script_identifiers(script) & export.library_identifiers(), set())


class ExportTests(unittest.TestCase):
    def test_only_the_react_huds_ship_a_library(self):
        libraries = {name: export.native_library(name) for name in export.EXPORTS}
        self.assertEqual({name: library for name, library in libraries.items() if library}, {"C": export.EXTENSION_LIBRARY, "D": export.REACT_UI_LIBRARY})


class FrameParityTests(unittest.TestCase):
    def test_a_pixel_differs_past_the_channel_tolerance(self):
        tolerance = analyze.PIXEL_TOLERANCE
        first = bytes([0, 0, 0] * 4)
        second = bytes([tolerance, 0, 0, 0, tolerance + 1, 0, 0, 0, 0, 255, 255, 255])
        self.assertEqual(analyze.differing_share(first, second), 0.5)

    def write_frame(self, directory: Path, export_name: str, frame: int, pixels: bytes) -> None:
        (directory / export_name).mkdir(parents=True, exist_ok=True)
        (directory / export_name / f"checkpoint-{frame}.rgb").write_bytes(pixels)

    def test_each_hud_is_compared_with_the_first_at_every_checkpoint(self):
        with tempfile.TemporaryDirectory() as directory:
            parity_dir = Path(directory)
            same, other = bytes(300), bytes([255] * 3) + bytes(297)
            for frame in (900, 1500):
                self.write_frame(parity_dir, "B", frame, same)
            self.write_frame(parity_dir, "C", 900, same)
            self.write_frame(parity_dir, "C", 1500, other)
            shares, failures = hud_run.frame_failures(parity_dir, ["B", "C"], [900, 1500])
            self.assertEqual(shares, {"C": {900: 0.0, 1500: 0.01}})
            self.assertEqual(failures, [])
            self.write_frame(parity_dir, "C", 1500, bytes([255] * 9) + bytes(291))
            shares, failures = hud_run.frame_failures(parity_dir, ["B", "C"], [900, 1500, 2100])
            self.assertEqual(len(failures), 2)
            self.assertIn("checkpoint 1500 differs", failures[0])
            self.assertIn("no frame at checkpoint 2100", failures[1])


class StressProtocolTests(unittest.TestCase):
    def test_every_run_gets_the_protocol_arguments(self):
        with tempfile.TemporaryDirectory() as directory:
            out = Path(directory) / "run"
            completed = mock.Mock(stdout="", stderr="")
            with mock.patch.object(hud_run.subprocess, "run", return_value=completed) as run:
                hud_run.run_game("C", "unlimited", out, "display", STRESS_PROTOCOL["arguments"])
            command = run.call_args.args[0]
            self.assertEqual(command[command.index("--") + 1:], [f"--out={out}", "--rows=1000"])

    def test_the_stress_comparison_describes_c_against_b(self):
        results = analyze.describe_comparisons(campaign(lambda slot: 1.2), STRESS_PROTOCOL)["results"]
        self.assertAlmostEqual(results["C − B"]["M1"]["estimate"], math.log(1.2))
        self.assertEqual(len(results["C − B"]["M1"]["slots"]), 12)

    def test_the_stress_budgets_cover_p99_frame_time_and_peak_memory(self):
        measures = campaign(lambda slot: 1.2)["measures"]
        quantities = analyze.budget_quantities(measures["unlimited"], measures["presented"])
        budget = analyze.budgets(quantities, STRESS_PROTOCOL)
        self.assertEqual(set(budget["budgets"]), {"M3", "M8"})
        self.assertAlmostEqual(budget["budgets"]["M3"], math.log(1.2 / 0.9))
        self.assertAlmostEqual(budget["level"], 1 - 0.025 / 2)

    def test_budgets_are_written_to_the_file_the_protocol_names(self):
        summary = {"budgets": {"level": 0.9875, "budgets": {"M3": 0.3, "M8": 1e8}}}
        with tempfile.TemporaryDirectory() as directory, mock.patch.object(analyze, "REPO_ROOT", Path(directory)):
            file = Path(directory) / "documentation/performance/budgets-stress.json"
            file.parent.mkdir(parents=True)
            analyze.write_budgets(summary, STRESS_PROTOCOL)
            self.assertEqual(json.loads(file.read_text(encoding="utf-8")), summary["budgets"])
            with self.assertRaises(SystemExit):
                analyze.write_budgets({"budgets": {"budgets": {"M3": 0.3}}}, STRESS_PROTOCOL)


class CampaignExportsTests(unittest.TestCase):
    MANIFEST = {"exports": {name: {"arm": name[0], "binary": {"sha256": name}} for name in ("A", "B", "C", "D")}}

    def test_a_missing_export_stops_the_campaign(self):
        with self.assertRaises(SystemExit):
            hud_run.campaign_exports({"exports": {"A": {}}}, ["A", "B"])

    def test_a_resumed_campaign_keeps_its_exports(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            campaign = output / "campaign"
            campaign.mkdir()

            def record(binary: str, resume: bool) -> None:
                exports = {**self.MANIFEST["exports"], "C": {"arm": "C", "binary": {"sha256": binary}}}
                (output / "exports.json").write_text(json.dumps({"exports": exports}), encoding="utf-8")
                hud_run.record_exports(campaign, ["A", "B", "C"], resume)

            with mock.patch.object(hud_run, "OUTPUT", output):
                record("first", False)
                record("first", True)
                with self.assertRaises(SystemExit):
                    record("second", True)
                record("second", False)
            recorded = json.loads((campaign / "exports.json").read_text(encoding="utf-8"))["exports"]
            self.assertEqual(set(recorded), {"A", "B", "C"})
            self.assertEqual(recorded["C"]["binary"]["sha256"], "second")


class ReportPageTests(unittest.TestCase):
    def write_run(self, run_dir: Path, frame_ms: float, latency_ms: float) -> None:
        run_dir.mkdir(parents=True)
        rows = ["frame,scenario_frame,usec,frame_usec,draw_calls"]
        rows += [f"{n},{n},0,{int(frame_ms * 1000) if n % 2 else 1000},30" for n in range(PROTOCOL["warmupFrames"] + PROTOCOL["windowFrames"])]
        (run_dir / "frames.csv").write_text("\n".join(rows) + "\n", encoding="utf-8")
        latencies = [{"frame": 10, "ms": 999.0}, {"frame": 400, "ms": latency_ms}]
        (run_dir / "run.json").write_text(json.dumps({"latencies": latencies, "vsync": 0}), encoding="utf-8")

    def test_charts_every_valid_run_and_no_nan(self):
        with tempfile.TemporaryDirectory() as directory:
            campaign_dir = Path(directory)
            attempts = []
            for slot, (frame_ms, valid) in enumerate([(3.0, True), (5.0, True), (90.0, False)]):
                run_dir = f"presented/slot{slot:02d}/C-attempt1"
                self.write_run(campaign_dir / run_dir, frame_ms, 10.0 * (slot + 1))
                attempts.append({"lane": "presented", "slot": slot, "export": "C", "attempt": 1, "dir": run_dir, "valid": valid})
            summary = {"campaign": "test", "rehearsal": True, "attempts": attempts, "runs": {"presented": {}},
                       "comparison": {"M1": {"estimate": float("nan"), "interval": [float("nan"), float("nan")]}}}
            data = report_page.page_data(summary, campaign_dir, PROTOCOL)
            self.assertEqual(data["frameTrace"]["presented"]["C"][:2], [1.0, 4.0])
            self.assertEqual(len(data["frameTrace"]["presented"]["C"]), PROTOCOL["windowFrames"])
            self.assertEqual(data["frameQuantiles"]["presented"]["C"][-1], 5.0)
            self.assertEqual(data["latencyQuantiles"]["C"][0], 10.0)
            self.assertEqual(data["latencyQuantiles"]["C"][-1], 20.0)
            self.assertIsNone(data["comparison"]["M1"]["estimate"])
            self.assertFalse(data["presentedVsync"])
            page = report_page.render({"campaign": "</script>"})
            self.assertNotIn("</script>\"", page)
            self.assertNotIn(report_page.DATA_MARKER, page)


if __name__ == "__main__":
    unittest.main()
