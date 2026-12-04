import json
import math
import shutil
import sys
import tempfile
import unittest
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "hud_comparison"))

import analyze  # noqa: E402
import export  # noqa: E402

REPO_ROOT = Path(__file__).resolve().parents[2]
PROTOCOL = json.loads((REPO_ROOT / "samples/hud-comparison/protocol.json").read_text(encoding="utf-8"))
SLOTS = range(12)


def run(arm: str, lane: str, value: float, refresh_ms: float = 1000 / 60) -> dict:
    """Synthetic per-run measures in which every measure scales with value."""
    measures = {"arm": arm, "lane": lane}
    if lane == "unlimited":
        measures.update({"M1": 2.0 * value, "M2": 1.5 * value, "M3": 3.0 * value, "M8": 300e6 * value, "M9": 900 * value, "M13": 40 * value,
                         "M10": {kind: {"p95MeanMs": 1.0 * value, "maxMs": 2.0 * value} for kind in analyze.DURATIONS}})
    else:
        measures.update({"refreshPeriodMs": refresh_ms, "M4": 0.002 * value, "M5": 400 * value, "M6": 250 * value, "M7": 20 * value})
    return measures


def campaign(c_scale, b_scale=lambda slot: 1.0, skip=()) -> dict:
    """A campaign whose C values are c_scale(slot) times A's and B's."""
    measures = {"unlimited": {}, "presented": {}}
    for lane in measures:
        for slot in SLOTS:
            runs = {"A": run("A", lane, 0.9), "B": run("B", lane, b_scale(slot)), "C": run("C", lane, c_scale(slot)), "A-control": run("A", lane, 0.88)}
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
        self.assertEqual(set(first["budgets"]), set(analyze.BUDGETED) | {"M13"})
        self.assertAlmostEqual(first["level"], 1 - 0.025 / 8)

    def test_draw_call_budget_is_the_largest_difference(self):
        measures = campaign(lambda slot: 1.0 + 0.01 * slot)["measures"]
        quantities = analyze.budget_quantities(measures["unlimited"], measures["presented"])
        self.assertAlmostEqual(analyze.budgets(quantities, PROTOCOL)["budgets"]["M13"], 40 * 1.11 - 40)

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
            rows += [f"{n},{n},{n * 2000},{2000 if n % 10 else 30000},{30}" for n in range(PROTOCOL["warmupFrames"] + PROTOCOL["windowFrames"])]
            (run_dir / "frames.csv").write_text("\n".join(rows) + "\n", encoding="utf-8")
            seconds = [{"usec": second * 1_000_000, "scenarioFrame": 300 + second * 500, "processTicks": second * 50, "mainThreadTicks": second * 30, "VmRSS": 1, "VmHWM": 500 + second} for second in range(8)]
            (run_dir / "run.json").write_text(json.dumps({"arm": "B", "seconds": seconds, "startupMs": 800, "refreshRate": 60.0,
                                                          "latencies": [{"frame": 400, "ms": 16.0}, {"frame": 10, "ms": 99.0}]}), encoding="utf-8")
            unlimited = analyze.run_measures(run_dir, "unlimited", PROTOCOL)
            self.assertEqual(unlimited["M2"], 2.0)
            self.assertEqual(unlimited["M3"], 30.0)
            self.assertEqual(unlimited["M8"], 507)
            presented = analyze.run_measures(run_dir, "presented", PROTOCOL)
            self.assertAlmostEqual(presented["M4"], 0.1)
            self.assertAlmostEqual(presented["M5"], 500.0)
            self.assertEqual(presented["M7"], 16.0)


class ModuleFreeTests(unittest.TestCase):
    def test_the_arms_without_react_native_name_no_module_class(self):
        with tempfile.TemporaryDirectory() as directory:
            staged = Path(directory)
            for script in (REPO_ROOT / "samples/hud-comparison").glob("*.gd"):
                if script.name != "arm_react.gd":
                    shutil.copy2(script, staged / script.name)
            for name in export.STATE_SCRIPTS:
                shutil.copy2(REPO_ROOT / "samples/game-ui/game" / name, staged / name)
            self.assertEqual(export.module_dependencies(staged), {})
            shutil.copy2(REPO_ROOT / "samples/game-ui/game/bindings.gd", staged / "bindings.gd")
            self.assertIn("RNSceneBinding", export.module_dependencies(staged)["bindings.gd"])

    def test_strings_and_comments_name_nothing(self):
        with tempfile.TemporaryDirectory() as directory:
            script = Path(directory) / "probe.gd"
            script.write_text('# ReactNativeRootView\nvar host = Engine.get_singleton("ReactNativeHost")\n', encoding="utf-8")
            self.assertEqual(export.script_identifiers(script) & export.module_identifiers(), set())


if __name__ == "__main__":
    unittest.main()
