import sys
import tempfile
import unittest
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from check_baseline_log import diagnostic_context, validate_log


class CheckBaselineLogTests(unittest.TestCase):
    def setUp(self):
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.allowlist = Path(self.temporary_directory.name) / "allowlist.txt"
        self.allowlist.write_text("", encoding="utf-8")

    def tearDown(self):
        self.temporary_directory.cleanup()

    def test_accepts_one_matching_success_marker(self):
        self.assertEqual(validate_log("RN_SMOKE_OK: case\n", self.allowlist, 0, "case"), [])

    def test_rejects_undefined_behavior_in_module_code_only(self):
        module = "/src/modules/react_native_bindings/native_modules/rn_http_service.cpp:435:6: runtime error: member access"
        engine = "scene/resources/style_box_flat.cpp:442:35: runtime error: division by zero"
        vendored = "/src/modules/react_native_bindings/thirdparty/react-native/HermesInstance.cpp:58:40: runtime error: implicit conversion"
        failures = validate_log(f"RN_SMOKE_OK: case\n{module}\n", self.allowlist, 0, "case")
        self.assertTrue(any("undefined behavior in module code" in failure for failure in failures))
        report = "\n".join([
            vendored,
            "0x7ba2faffc8b0: note: object has invalid vptr",
            "    #0 0x55840c20145f in facebook::react::HermesInstance::create() HermesInstance.cpp:58:40",
            "",
            "SUMMARY: UndefinedBehaviorSanitizer: undefined-behavior /src/modules/react_native_bindings/thirdparty/react-native/HermesInstance.cpp:58:40",
        ])
        self.assertEqual(validate_log(f"RN_SMOKE_OK: case\n{engine}\n{report}\n", self.allowlist, 0, "case"), [])

    def test_rejects_data_races_that_involve_module_code_only(self):
        def race(frame: str) -> str:
            return "\n".join([
                "==================",
                "WARNING: ThreadSanitizer: data race (pid=1)",
                "  Write of size 8 at 0x1 by main thread:",
                "    #0 Control::_size_changed() godot/scene/gui/control.cpp:2235:19 (godot+0x1)",
                "  Previous read of size 8 at 0x1 by thread T3:",
                f"    #0 {frame}",
                "SUMMARY: ThreadSanitizer: data race godot/scene/gui/control.cpp:2235:19 in Control::_size_changed()",
                "==================",
            ])
        engine = race("RichTextLabel::_process_line_caches() godot/scene/gui/rich_text_label.cpp:4189:22 (godot+0x2)")
        module = race("RNTextShaper::shape() /src/modules/react_native_bindings/components/rn_text_shaper.cpp:90:3 (godot+0x3)")
        self.assertEqual(validate_log(f"RN_SMOKE_OK: case\n{engine}\n", self.allowlist, 0, "case"), [])
        failures = validate_log(f"RN_SMOKE_OK: case\n{module}\n", self.allowlist, 0, "case")
        self.assertTrue(any("data race involving module code" in failure for failure in failures))

    def test_rejects_leaks_allocated_by_module_code_only(self):
        def leak(frame: str) -> str:
            return "\n".join([
                "RN_SMOKE_OK: case",
                "==1==ERROR: LeakSanitizer: detected memory leaks",
                "",
                "Direct leak of 48 byte(s) in 1 object(s) allocated from:",
                "    #0 0x7f00 in malloc (libclang_rt.asan-x86_64.so+0x1)",
                f"    #1 0x7f01 in {frame}",
                "",
                "Indirect leak of 8 byte(s) in 1 object(s) allocated from:",
                "    #0 0x7f00 in malloc (libclang_rt.asan-x86_64.so+0x1)",
                "    #1 0x55d0  (godot.linux.editor.x86_64+0x2)",
                "",
                "SUMMARY: AddressSanitizer: 56 byte(s) leaked in 2 allocation(s).",
            ])
        engine = leak(" (godot.linux.editor.x86_64+0x3)")
        module = leak("RNBlobStore::create() /src/modules/react_native_bindings/native_modules/rn_blob_store.cpp:20:3")
        self.assertEqual(validate_log(engine, self.allowlist, 0, "case"), [])
        failures = validate_log(module, self.allowlist, 0, "case")
        self.assertIn("line 4: memory allocated by module code leaked", failures)

    def test_rejects_objects_and_resources_left_at_exit(self):
        for line in [
            "WARNING: ObjectDB instances leaked at exit (run with --verbose for details).",
            "ERROR: 2 resources still in use at exit (run with --verbose for details).",
            'ERROR: 1 RID allocations of type "N10TextServer4FontE" were leaked at exit.',
        ]:
            failures = validate_log(f"RN_SMOKE_OK: case\n{line}\n", self.allowlist, 0, "case")
            self.assertIn("line 2: unallowlisted diagnostic", failures)

    def test_rejects_missing_duplicate_and_wrong_markers(self):
        missing = validate_log("", self.allowlist, 0, "case")
        duplicate = validate_log("RN_SMOKE_OK: case\nRN_SMOKE_OK: case\n", self.allowlist, 0, "case")
        wrong = validate_log("RN_SMOKE_OK: other\n", self.allowlist, 0, "case")
        self.assertTrue(any("exactly one" in failure for failure in missing))
        self.assertTrue(any("exactly one" in failure for failure in duplicate))
        self.assertTrue(any("wrong test ID" in failure for failure in wrong))

    def test_rejects_nonzero_exit_and_failure_marker(self):
        failures = validate_log(
            "RN_SMOKE_OK: case\nRN_SMOKE_FAILED: case: broken\n",
            self.allowlist,
            7,
            "case",
        )
        self.assertTrue(any("status 7" in failure for failure in failures))
        self.assertTrue(any("runtime failure: case: broken" in failure for failure in failures))

    def test_allows_full_line_warning_pattern(self):
        self.allowlist.write_text("WARNING: reviewed [0-9]+\n", encoding="utf-8")
        failures = validate_log("WARNING: reviewed 12\nRN_SMOKE_OK: case\n", self.allowlist, 0, "case")
        self.assertEqual(failures, [])

    def test_structured_compatibility_diagnostic_requires_allowlist(self):
        line = "RN_GODOT_COMPAT: E_UNHANDLED_REJECTION [Promise.onUnhandled] boom rejection=1"
        failures = validate_log(line + "\nRN_SMOKE_OK: case\n", self.allowlist, 0, "case")
        self.assertTrue(any("unallowlisted diagnostic" in failure for failure in failures))
        self.allowlist.write_text("RN_GODOT_COMPAT: E_UNHANDLED_REJECTION .*\n", encoding="utf-8")
        self.assertEqual(validate_log(line + "\nRN_SMOKE_OK: case\n", self.allowlist, 0, "case"), [])

    def test_rejected_diagnostic_has_five_preceding_lines(self):
        lines = [f"line {number}" for number in range(1, 8)] + ["ERROR: rejected"]
        failures = validate_log("\n".join(lines) + "\nRN_SMOKE_OK: case\n", self.allowlist, 0, "case")
        context = next(failure for failure in failures if failure.startswith("diagnostic context"))
        self.assertNotIn(" 2: line 2", context)
        self.assertIn("  3: line 3", context)
        self.assertIn("> 8: ERROR: rejected", context)

    def test_context_at_start_and_overlapping_contexts(self):
        rendered = diagnostic_context(
            ["one", "ERROR: two", "three", "WARNING: four", "five"],
            [2, 4],
        )
        self.assertEqual(rendered.count("  1: one"), 1)
        self.assertNotIn("...", rendered)
        self.assertIn("> 2: ERROR: two", rendered)
        self.assertIn("> 4: WARNING: four", rendered)


if __name__ == "__main__":
    unittest.main()
