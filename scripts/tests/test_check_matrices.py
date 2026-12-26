import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from check_matrices import INDEX, LIMITATIONS, TEST_IDS, check

HEADER = "| ID | Surface | Status | Behavior / limitations | Implementation evidence | Test evidence |\n|---|---|---|---|---|---|\n"
PLATFORM_HEADER = "| ID | Surface | Status | GDExtension | Behavior / limitations | Implementation evidence | Test evidence |\n|---|---|---|---|---|---|---|\n"
SUPPORTED = "| STYLE-GAP | `gap` | supported | Works. | none | [LAYOUT](test-coverage.md) |\n"


class CheckMatricesTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.directory = Path(temporary.name) / "compatibility"
        self.directory.mkdir()
        for name in ("styles.md", "platforms.md"):
            self.write(name, HEADER)
        self.write(TEST_IDS, HEADER + "| LAYOUT | `Layout` | supported | Checks. | none | none |\n")
        self.write(LIMITATIONS, "# Limitations\n\n## `RefreshControl` and pulling\n")
        self.write(INDEX, "")

    def write(self, name, text):
        (self.directory / name).write_text(text, encoding="utf-8")

    def problems(self, styles, matrix="styles.md", header=HEADER):
        self.write(matrix, header + styles)
        _, totals = check(self.directory)
        self.write(INDEX, f"# Compatibility\n\n{totals}\n")
        return check(self.directory)[0]

    def test_accepts_supported_rows_and_linked_pending_rows(self):
        pending = "| STYLE-PULL | `pull` | pending | See [pulling](../limitations.md#refreshcontrol-and-pulling). | none | none |\n"
        self.assertEqual(self.problems(SUPPORTED + pending), [])

    def test_accepts_a_design_decision_without_a_test(self):
        self.assertEqual(self.problems("| STYLE-X | `x` | unsupported by design | Experimental. | none | none |\n"), [])

    def test_rejects_partially_supported(self):
        self.assertIn("'partially supported' is not one of", self.problems(SUPPORTED.replace("supported", "partially supported"))[0])

    def test_rejects_a_pending_row_without_an_entry(self):
        for behavior in ("Missing.", "See [this](../limitations.md#share).", "See [this](test-coverage.md)."):
            with self.subTest(behavior):
                self.assertIn("pending without a link", self.problems(f"| STYLE-X | `x` | pending | {behavior} | none | none |\n")[0])

    def test_rejects_missing_and_unknown_evidence(self):
        self.assertIn("without a link to its test evidence", self.problems(SUPPORTED.replace("[LAYOUT](test-coverage.md)", "none"))[0])
        self.assertIn("LAYOUTS is not a test ID", self.problems(SUPPORTED.replace("LAYOUT", "LAYOUTS"))[0])
        self.assertIn("Gone.png does not exist", self.problems(SUPPORTED.replace("[LAYOUT](test-coverage.md)", "[Gone](Gone.png)"))[0])

    def test_rejects_a_missing_link_of_a_test(self):
        self.write(TEST_IDS, HEADER + "| LAYOUT | `Layout` | supported | Checks. | [layout tests](layout.test.cjs) | Node test exit status |\n")
        self.assertIn("layout.test.cjs does not exist", self.problems(SUPPORTED)[0])

    def test_rejects_a_repeated_id(self):
        self.assertIn("used more than once", self.problems(SUPPORTED + SUPPORTED)[0])

    def test_reads_the_platform_columns(self):
        row = "| PLATFORM-X | `X` | supported | tested | Runs. | none | [LAYOUT](test-coverage.md) |\n"
        self.assertEqual(self.problems(row, "platforms.md", PLATFORM_HEADER), [])

    def test_rejects_stale_totals(self):
        self.assertEqual(self.problems(SUPPORTED), [])
        self.write("styles.md", HEADER + SUPPORTED + SUPPORTED.replace("STYLE-GAP", "STYLE-ROW-GAP"))
        self.assertIn("the totals differ", check(self.directory)[0][0])


if __name__ == "__main__":
    unittest.main()
