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
            "modules/react_native_bindings/host/rn_host.h",
            "modules/react_native_bindings/host/rn_host.cpp",
            "modules/react_native_bindings/rn_api_enum_names.gen.h",
            "modules/react_native_bindings/tests/test_host.h",
            "modules/react_native_bindings/thirdparty/folly/folly/Format.h",
            "modules/react_native_bindings/thirdparty/folly/folly/Format.cpp",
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
                "modules/react_native_bindings/host/rn_host.h",
                "modules/react_native_bindings/thirdparty/folly/folly/Format.h",
                "extension/godot-cpp/include/godot_cpp/core/object.hpp",
            ],
        )

    def test_the_abi_id_changes_with_a_shipped_header_or_build_file(self):
        original = self.abi_id()
        self.write("modules/react_native_bindings/thirdparty/folly/folly/Format.h", "struct Format;\n")
        changed_header = self.abi_id()
        self.write("extension/engine_headers.py", "ENGINE_HEADERS = {}\n")
        self.assertEqual(len({original, changed_header, self.abi_id()}), 3)

    def test_the_abi_id_ignores_what_the_sdk_does_not_ship(self):
        original = self.abi_id()
        self.write("modules/react_native_bindings/host/rn_host.cpp", "int host;\n")
        self.write("modules/react_native_bindings/tests/test_host.h", "struct TestHost;\n")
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

    def test_packaging_finds_records_written_from_other_shipped_files(self):
        record = self.root / "extension/build/abi.linux.editor.x86_64/react_native_abi.json"
        self.write(str(record.relative_to(self.root)), json.dumps({"shipped_files": react_native_sdk.shipped_files_digest(str(self.root))}))
        self.assertEqual(react_native_sdk.stale_records(str(self.root), [str(record)]), [])
        self.write("modules/react_native_bindings/host/rn_host.h", "struct Host;\n")
        self.assertEqual(react_native_sdk.stale_records(str(self.root), [str(record)]), [str(record)])


if __name__ == "__main__":
    unittest.main()
