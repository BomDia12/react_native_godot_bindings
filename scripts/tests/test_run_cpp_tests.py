import os
import subprocess
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).resolve().parents[1] / "run_cpp_tests.sh"

LEAK_MESSAGES = [
    "WARNING: 11 ObjectDB instances were leaked at exit (run with `--verbose` for details).",
    "WARNING: 1 ObjectDB instance was leaked at exit (run with `--verbose` for details).",
    "ERROR: 2 RID allocations of type 'P12FontAdvanced' were leaked at exit.",
    "ERROR: 3 resources still in use at exit.",
]


class RunCppTestsTests(unittest.TestCase):
    def run_with_output(self, output: str, exit_code: int = 0) -> subprocess.CompletedProcess[str]:
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / "bin" / "godot.linuxbsd.editor.dev.x86_64.react_native"
            binary.parent.mkdir()
            binary.write_text(f"#!/bin/sh\ncat <<'LOG'\n{output}\nLOG\nexit {exit_code}\n", encoding="utf-8")
            binary.chmod(0o755)
            return subprocess.run(
                [str(SCRIPT)],
                env={**os.environ, "GODOT_SOURCE_DIR": directory},
                capture_output=True,
                text=True,
                check=False,
            )

    def test_passes_a_clean_log(self):
        result = self.run_with_output("[doctest] Status: SUCCESS!")
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_fails_on_each_leak_message(self):
        for message in LEAK_MESSAGES:
            with self.subTest(message=message):
                result = self.run_with_output("[doctest] Status: SUCCESS!\n" + message)
                self.assertEqual(result.returncode, 1)
                self.assertIn(message, result.stderr)

    def test_fails_on_undefined_behavior_in_module_code_only(self):
        module = "/src/modules/react_native_bindings/host/rn_host_instance.cpp:901:8: runtime error: member call on address 0x1"
        result = self.run_with_output("[doctest] Status: SUCCESS!\n" + module)
        self.assertEqual(result.returncode, 1)
        self.assertIn(module, result.stderr)
        for elsewhere in (
            "modules/gdscript/gdscript.cpp:1985:18: runtime error: implicit conversion",
            "/src/modules/react_native_bindings/thirdparty/folly/folly/Conv.h:10:2: runtime error: implicit conversion",
        ):
            with self.subTest(report=elsewhere):
                self.assertEqual(self.run_with_output("[doctest] Status: SUCCESS!\n" + elsewhere).returncode, 0)

    def test_fails_on_data_races_through_module_code_only(self):
        race = "WARNING: ThreadSanitizer: data race (pid=1)\n    #0 {frame}\nSUMMARY: ThreadSanitizer: data race"
        module = race.format(frame="RNMainThreadQueue::drain() /src/modules/react_native_bindings/host/rn_main_thread_queue.cpp:40:3")
        engine = race.format(frame="google::RawLog__SetLastTime() /src/modules/react_native_bindings/thirdparty/glog/src/raw_logging.cc:78:3")
        self.assertEqual(self.run_with_output("[doctest] Status: SUCCESS!\n" + module).returncode, 1)
        self.assertEqual(self.run_with_output("[doctest] Status: SUCCESS!\n" + engine).returncode, 0)

    def test_keeps_the_test_exit_code(self):
        result = self.run_with_output("[doctest] Status: FAILURE!", exit_code=3)
        self.assertEqual(result.returncode, 3)


if __name__ == "__main__":
    unittest.main()
