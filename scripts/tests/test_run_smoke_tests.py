import subprocess
import sys
import tempfile
import time
import unittest
from unittest import mock
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from run_smoke_tests import godot_command, prepare_project_imports, quit_failures, run_captured


class RunSmokeTestsTests(unittest.TestCase):
    def test_editor_smokes_run_their_script_inside_the_editor(self):
        scene = mock.Mock(project_dir=Path("tests/app"), scene="res://smoke/one/Main.tscn", editor=False, cpus=None)
        self.assertEqual(godot_command(Path("/repo"), Path("/godot"), scene), ["/godot", "--headless", "--path", "/repo/tests/app", "res://smoke/one/Main.tscn"])
        editor = mock.Mock(project_dir=Path("tests/app"), scene="res://smoke/one/tools.gd", editor=True, cpus=None)
        self.assertEqual(
            godot_command(Path("/repo"), Path("/godot"), editor),
            ["/godot", "--headless", "--editor", "--path", "/repo/tests/app", "--", "--editor-smoke=res://smoke/one/tools.gd"],
        )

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
    def test_import_preparation_rejects_leaks_from_module_code_only(self, run):
        report = "==1==ERROR: LeakSanitizer: detected memory leaks\n\nDirect leak of 48 byte(s) in 1 object(s) allocated from:\n    #0 0x55d0 %s\n\n"
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            log_dir = root / "logs"
            log_dir.mkdir()
            run.return_value = mock.Mock(returncode=0, stdout="", stderr=report % "(godot.linux.editor.x86_64+0x2)")
            prepare_project_imports(root, Path("/godot"), [mock.Mock(project_dir=Path("sample"))], log_dir)
            run.return_value.stderr = report % "in RNBlobStore::create() /src/extension/react_native_bindings/native_modules/rn_blob_store.cpp:20:3"
            with self.assertRaisesRegex(RuntimeError, "memory allocated by module code leaked"):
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

    def test_timeout_ends_children_that_hold_the_output_open(self) -> None:
        script = "import subprocess, time; subprocess.Popen(['sleep', '60']); time.sleep(60)"
        started = time.monotonic()
        with self.assertRaises(subprocess.TimeoutExpired) as raised:
            run_captured([sys.executable, "-c", script], 0.5)
        self.assertLess(time.monotonic() - started, 30)
        self.assertEqual(raised.exception.stdout, "")

    @mock.patch.dict("os.environ", {"RN_SMOKE_TIMEOUT_SCALE": "2"})
    def test_quitting_has_a_scaled_time_limit(self) -> None:
        log = "RN_SMOKE_OK: one\nRN_SMOKE_QUIT: 100.5\n"
        self.assertEqual(quit_failures(log, 110), [])
        self.assertEqual(quit_failures(log, 111.5), ["quitting took 11.0s, more than 10s"])
        self.assertEqual(quit_failures("RN_SMOKE_OK: one\n", 111.5), [])


if __name__ == "__main__":
    unittest.main()
