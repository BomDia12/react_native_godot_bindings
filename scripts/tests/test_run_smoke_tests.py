import contextlib
import io
import subprocess
import sys
import tempfile
import time
import unittest
from unittest import mock
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import os

from run_smoke_tests import SmokeResult, find_godot_binary, godot_command, prepare_project_imports, run_captured, run_repeated, select_manifests, summarize, timeout_scale


class RunSmokeTestsTests(unittest.TestCase):
    def test_finds_only_editor_binary(self):
        with tempfile.TemporaryDirectory() as directory:
            godot_dir = Path(directory)
            binary = self._create_binary(godot_dir, "godot.linuxbsd.editor.x86_64.react_native")
            self.assertEqual(find_godot_binary(godot_dir), binary)

    def test_prefers_dev_editor_when_release_editor_exists(self):
        with tempfile.TemporaryDirectory() as directory:
            godot_dir = Path(directory)
            self._create_binary(godot_dir, "godot.linuxbsd.editor.x86_64.react_native")
            dev_binary = self._create_binary(godot_dir, "godot.linuxbsd.editor.dev.x86_64.react_native")
            self.assertEqual(find_godot_binary(godot_dir), dev_binary)

    def test_editor_smokes_run_their_script_inside_the_editor(self):
        scene = mock.Mock(project_dir=Path("samples/app"), scene="res://smoke/one/Main.tscn", editor=False, cpus=None)
        self.assertEqual(godot_command(Path("/repo"), Path("/godot"), scene), ["/godot", "--headless", "--path", "/repo/samples/app", "res://smoke/one/Main.tscn"])
        editor = mock.Mock(project_dir=Path("samples/app"), scene="res://smoke/one/tools.gd", editor=True, cpus=None)
        self.assertEqual(
            godot_command(Path("/repo"), Path("/godot"), editor),
            ["/godot", "--headless", "--editor", "--path", "/repo/samples/app", "--", "--editor-smoke=res://smoke/one/tools.gd"],
        )

    def test_pinned_smokes_run_under_taskset(self):
        pinned = mock.Mock(project_dir=Path("samples/app"), scene="res://smoke/one/Main.tscn", editor=False, cpus="0,1")
        self.assertEqual(
            godot_command(Path("/repo"), Path("/godot"), pinned),
            ["taskset", "-c", "0,1", "/godot", "--headless", "--path", "/repo/samples/app", "res://smoke/one/Main.tscn"],
        )

    def test_selects_tests_by_id_and_rejects_unknown_ids(self):
        manifests = [mock.Mock(id="first"), mock.Mock(id="second")]
        self.assertEqual(select_manifests(manifests, []), manifests)
        self.assertEqual(select_manifests(manifests, ["second"]), [manifests[1]])
        with self.assertRaisesRegex(ValueError, "unknown smoke test ids: third"):
            select_manifests(manifests, ["third"])

    def test_timeout_scale_comes_from_the_environment(self):
        with mock.patch.dict(os.environ, {"RN_SMOKE_TIMEOUT_SCALE": "3"}):
            self.assertEqual(timeout_scale(), 3)
        with mock.patch.dict(os.environ, {}, clear=True):
            self.assertEqual(timeout_scale(), 1)
        with mock.patch.dict(os.environ, {"RN_SMOKE_TIMEOUT_SCALE": "0.5"}), self.assertRaises(ValueError):
            timeout_scale()

    @mock.patch("run_smoke_tests.run_test")
    def test_repeat_stops_at_the_first_failure(self, run_test):
        passing = SmokeResult("case", 1.0, 0, Path("case.log"), ())
        failing = SmokeResult("case", 1.0, 1, Path("case.log"), ("leaked a font",))
        run_test.side_effect = [passing, failing, passing]
        result = run_repeated(Path("/repo"), Path("/godot"), mock.Mock(), Path("/logs"), mock.Mock(), 3)
        self.assertEqual(run_test.call_count, 2)
        self.assertEqual(result.failures, ("failed on run 2 of 3", "leaked a font"))
        run_test.reset_mock(side_effect=True)
        run_test.return_value = passing
        self.assertEqual(run_repeated(Path("/repo"), Path("/godot"), mock.Mock(), Path("/logs"), mock.Mock(), 3).failures, ())
        self.assertEqual(run_test.call_count, 3)

    def test_summary_reports_every_failure(self):
        results = [
            SmokeResult("first", 1.2, 1, Path("first.log"), ("first failure",)),
            SmokeResult("second", 1.4, 2, Path("second.log"), ("second failure",)),
        ]
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            passed = summarize(results)
        self.assertFalse(passed)
        self.assertIn("first failure", output.getvalue())
        self.assertIn("second failure", output.getvalue())

    @mock.patch("run_smoke_tests.run_captured")
    def test_import_preparation_runs_once_per_project_and_writes_logs(self, run):
        run.return_value = mock.Mock(returncode=0, stdout="imported\n", stderr="")
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            log_dir = root / "logs"
            log_dir.mkdir()
            manifests = [
                mock.Mock(project_dir=Path("sample")),
                mock.Mock(project_dir=Path("sample")),
                mock.Mock(project_dir=Path("other")),
            ]
            prepare_project_imports(root, Path("/godot"), manifests, log_dir)
            self.assertEqual(run.call_count, 2)
            self.assertTrue((log_dir / "import-sample.log").is_file())
            self.assertTrue((log_dir / "import-other.log").is_file())

    @mock.patch("run_smoke_tests.run_captured")
    def test_import_preparation_rejects_import_errors(self, run):
        run.return_value = mock.Mock(returncode=0, stdout="ERROR: broken import\n", stderr="")
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            log_dir = root / "logs"
            log_dir.mkdir()
            with self.assertRaisesRegex(RuntimeError, "Godot import failed"):
                prepare_project_imports(root, Path("/godot"), [mock.Mock(project_dir=Path("sample"))], log_dir)

    @mock.patch("run_smoke_tests.run_captured")
    def test_import_preparation_reruns_the_quit_race(self, run):
        race = mock.Mock(returncode=0, stdout='ERROR: Parameter "singleton" is null.\n   at: is_cmdline_mode (editor/editor_node.cpp:6618)\n', stderr="")
        run.side_effect = [race, mock.Mock(returncode=0, stdout="", stderr="")]
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            log_dir = root / "logs"
            log_dir.mkdir()
            prepare_project_imports(root, Path("/godot"), [mock.Mock(project_dir=Path("sample"))], log_dir)
            self.assertEqual(run.call_count, 2)

    def _create_binary(self, godot_dir: Path, name: str) -> Path:
        binary = godot_dir / "bin" / name
        binary.parent.mkdir(parents=True, exist_ok=True)
        binary.touch()
        binary.chmod(0o755)
        return binary

    def test_timeout_ends_children_that_hold_the_output_open(self) -> None:
        script = "import subprocess, time; subprocess.Popen(['sleep', '60']); time.sleep(60)"
        started = time.monotonic()
        with self.assertRaises(subprocess.TimeoutExpired) as raised:
            run_captured([sys.executable, "-c", script], 0.5)
        self.assertLess(time.monotonic() - started, 30)
        self.assertEqual(raised.exception.stdout, "")


if __name__ == "__main__":
    unittest.main()
