import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "extension"))

import react_native_sdk

OPTIONS = {"api_version": "4.7", "build_profile": None, "use_hot_reload": False, "disable_exceptions": False, "use_static_cpp": False, "symbols_visibility": "visible"}


class ReactNativeSdkTests(unittest.TestCase):
    def setUp(self):
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary_directory.name)
        for path in [
            "extension/react_native_bindings/host/rn_host.h",
            "extension/react_native_bindings/host/rn_host.cpp",
            "extension/react_native_bindings/rn_api_enum_names.gen.h",
            "extension/react_native_bindings/thirdparty/folly/folly/Format.h",
            "extension/react_native_bindings/thirdparty/folly/folly/Format.cpp",
            "extension/godot-cpp/include/godot_cpp/core/object.hpp",
            *react_native_sdk.BUILD_FILES,
        ]:
            self.write(path, "")

    def tearDown(self):
        self.temporary_directory.cleanup()

    def write(self, path, content):
        (self.root / path).parent.mkdir(parents=True, exist_ok=True)
        (self.root / path).write_text(content, encoding="utf-8")

    def abi_id(self, options=OPTIONS):
        return react_native_sdk.abi_id(str(self.root), options, ["0.1.0", "linux.editor.x86_64"], react_native_sdk.shipped_files_digest(str(self.root)))

    def test_the_sdk_ships_the_headers_of_the_module_and_its_dependencies(self):
        self.assertEqual(
            react_native_sdk.headers(str(self.root)),
            [
                "extension/react_native_bindings/host/rn_host.h",
                "extension/react_native_bindings/thirdparty/folly/folly/Format.h",
                "extension/godot-cpp/include/godot_cpp/core/object.hpp",
            ],
        )

    def test_the_abi_id_changes_with_a_shipped_header_or_build_file(self):
        original = self.abi_id()
        self.write("extension/react_native_bindings/thirdparty/folly/folly/Format.h", "struct Format;\n")
        changed_header = self.abi_id()
        self.write("extension/engine_headers.py", "ENGINE_HEADERS = {}\n")
        self.assertEqual(len({original, changed_header, self.abi_id()}), 3)

    def test_the_abi_id_ignores_what_the_sdk_does_not_ship(self):
        original = self.abi_id()
        self.write("extension/react_native_bindings/host/rn_host.cpp", "int host;\n")
        self.assertEqual(self.abi_id(), original)

    def test_the_abi_id_changes_with_the_godot_cpp_options_that_change_the_interface(self):
        changes = [("use_hot_reload", True), ("disable_exceptions", True), ("api_version", "4.6"), ("use_static_cpp", True), ("symbols_visibility", "hidden")]
        ids = {self.abi_id(OPTIONS | {name: value}) for name, value in changes}
        self.write("profile.json", '{"enabled_classes": ["Node"]}')
        ids.add(self.abi_id(OPTIONS | {"build_profile": str(self.root / "profile.json")}))
        self.assertEqual(len(ids | {self.abi_id()}), len(changes) + 2)

    def test_the_abi_id_covers_the_godot_cpp_options_the_sdk_pins(self):
        self.assertIn("extension/godot_cpp_options.py", react_native_sdk.BUILD_FILES)
        pinned = {}
        exec((Path(__file__).resolve().parents[2] / "extension/godot_cpp_options.py").read_text(encoding="utf-8"), pinned)
        self.assertLessEqual({name for name in pinned if not name.startswith("__")}, set(react_native_sdk.ABI_OPTIONS))

    def test_a_library_compiles_with_its_dependencies_engine_headers_and_its_own_first(self):
        provider = react_native_sdk.library_record([], {"scene/main/timer.h": ["godot_cpp/classes/timer.hpp"]}, [])
        consumer = react_native_sdk.library_record(
            ["rn-provider"],
            {"scene/main/timer.h": ["consumer/timer.hpp"], "scene/main/window.h": ["godot_cpp/classes/window.hpp"]},
            [provider],
        )
        self.assertEqual(consumer["dependencies"], ["rn-provider"])
        self.assertEqual(consumer["engine_headers"], {"scene/main/timer.h": ["consumer/timer.hpp"], "scene/main/window.h": ["godot_cpp/classes/window.hpp"]})
        chained = react_native_sdk.library_record(["rn-consumer"], {}, [consumer])
        self.assertEqual(chained["engine_headers"], consumer["engine_headers"])

    def packaging_problems(self, binary_id, record_id, record_dir="abi.linux.editor.x86_64", binary_dir="extension/bin"):
        binary = self.root / binary_dir / "libreact_native.linux.editor.x86_64.so"
        self.write(str(binary.relative_to(self.root)), "\0RN_ABI_ID=%s\0" % binary_id)
        record = {"id": record_id, "shipped_files": react_native_sdk.shipped_files_digest(str(self.root))}
        self.write("extension/build/%s/react_native_abi.json" % record_dir, json.dumps(record))
        return react_native_sdk.stale_binaries(str(self.root), [str(binary)])

    def test_packaging_ships_a_binary_with_the_record_its_build_wrote(self):
        self.assertEqual(self.packaging_problems("e1", "e1"), [])
        self.assertEqual(self.packaging_problems("e1", "e1", "abi.linux.editor.x86_64.asan", "extension/bin/asan"), [])

    def test_packaging_refuses_a_binary_its_record_does_not_describe(self):
        self.assertRegex(self.packaging_problems("e0", "e1")[0], "isn't the build .* records")

    def test_packaging_refuses_headers_changed_after_the_build(self):
        self.packaging_problems("e1", "e1")
        self.write("extension/react_native_bindings/host/rn_host.h", "struct Host;\n")
        binary = self.root / "extension/bin/libreact_native.linux.editor.x86_64.so"
        self.assertRegex(react_native_sdk.stale_binaries(str(self.root), [str(binary)])[0], "other headers or build files")

    def test_packaging_checks_each_slice_of_an_xcframework(self):
        self.packaging_problems("e1", "e1")
        path = self.root / "extension/bin/libreact_native.ios.template_debug.xcframework"
        framework = "libreact_native.ios.template_debug.framework/libreact_native.ios.template_debug"
        record = json.loads((self.root / "extension/build/abi.linux.editor.x86_64/react_native_abi.json").read_text(encoding="utf-8"))
        for slice_name, suffix, abi_id in (("ios-arm64", "arm64", "d1"), ("ios-x86_64-simulator", "x86_64.simulator", "s1")):
            self.write(str((path / slice_name / framework).relative_to(self.root)), "\0RN_ABI_ID=%s\0" % abi_id)
            self.write(f"extension/build/abi.ios.template_debug.{suffix}/react_native_abi.json", json.dumps(record | {"id": "d1"}))
        problems = react_native_sdk.stale_binaries(str(self.root), [str(path)])
        self.assertEqual(len(problems), 1)
        self.assertRegex(problems[0], "simulator.* isn't the build .* records")

    def test_class_flags_come_from_objects_and_import_libraries(self):
        flag = "_ZZN14RNProviderNode16initialize_classEvE11initialized"
        for symbols in (f"{flag} V 0 1\n", f"rn.dll[a.o]:\n__imp_{flag} D 0 0\n"):
            self.assertEqual(react_native_sdk.class_flags(f"_ZN14RNProviderNode16initialize_classEv W 0 40\n{symbols}"), {flag})


if __name__ == "__main__":
    unittest.main()
