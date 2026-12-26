import json
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import package_addon

EXTENSION = """[configuration]
entry_symbol = "react_native_library_init"

[libraries]
linux.editor.x86_64 = "bin/libreact_native.linux.editor.x86_64.so"
linux.release.x86_64 = "bin/libreact_native.linux.template_release.x86_64.so"
windows.editor.x86_64 = "bin/libreact_native.windows.editor.x86_64.dll"
ios.debug = "bin/libreact_native.ios.template_debug.xcframework"

[dependencies]
windows.editor.x86_64 = {"bin/libc++.dll": "", "bin/libunwind.dll": ""}
"""


class PackageAddonTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        for file, text in {
            "packages/godot-react-native/package.json": json.dumps({"version": "0.2.0"}),
            "extension/react_native.gdextension": EXTENSION,
            "LICENSE": "MIT",
            "THIRD_PARTY_NOTICES.txt": "notices",
        }.items():
            (self.root / file).parent.mkdir(parents=True, exist_ok=True)
            (self.root / file).write_text(text, encoding="utf-8")
        for patch in (mock.patch.object(package_addon, "REPO_ROOT", self.root), mock.patch.object(package_addon, "write_sdk"), mock.patch.object(package_addon, "checkout_build", return_value="0123456789ab"), mock.patch.object(sys, "argv", ["package_addon.py"])):
            patch.start()
            self.addCleanup(patch.stop)

    def build(self, *files: str) -> None:
        for file in files:
            (self.root / "extension/bin" / file).parent.mkdir(parents=True, exist_ok=True)
            (self.root / "extension/bin" / file).write_bytes(b"library")

    def archive(self, name: str) -> dict[str, str]:
        with zipfile.ZipFile(self.root / "artifacts/release" / name) as archive:
            return {file.removeprefix("addons/react_native/"): archive.read(file).decode() for file in archive.namelist()}

    def test_each_archive_holds_and_lists_the_built_files_of_its_targets(self):
        self.build("libreact_native.linux.editor.x86_64.so", "libreact_native.windows.editor.x86_64.dll", "libc++.dll", "libunwind.dll", "libreact_native.ios.template_debug.xcframework/ios-arm64/libreact_native")
        package_addon.main()
        linux = self.archive("react_native-0.2.0-linux.zip")
        self.assertEqual(set(linux), {"react_native.gdextension", "LICENSE", "THIRD_PARTY_NOTICES.txt", "bin/libreact_native.linux.editor.x86_64.so"})
        self.assertEqual(linux["react_native.gdextension"], '[configuration]\nversion = "0.2.0"\nbuild = "0123456789ab"\nentry_symbol = "react_native_library_init"\n\n[libraries]\nlinux.editor.x86_64 = "bin/libreact_native.linux.editor.x86_64.so"\n\n[dependencies]\n')
        self.assertIn("bin/libreact_native.ios.template_debug.xcframework/ios-arm64/libreact_native", self.archive("react_native-0.2.0-ios.zip"))
        self.assertIn("bin/libunwind.dll", self.archive("react_native-0.2.0-windows.zip"))

        everything = self.archive("react_native-0.2.0.zip")
        self.assertEqual([line.split(".")[0] for line in everything["react_native.gdextension"].splitlines() if '"bin/' in line], ["linux", "windows", "ios", "windows"])
        sums = (self.root / "artifacts/release/SHA512-SUMS.txt").read_text(encoding="utf-8").splitlines()
        self.assertEqual([line.split("  ")[1] for line in sums], [f"react_native-0.2.0{target}.zip" for target in ("-ios", "-linux", "-windows", "")])

    def test_packaging_fails_without_a_file_the_libraries_depend_on(self):
        self.build("libreact_native.windows.editor.x86_64.dll", "libc++.dll")
        with self.assertRaisesRegex(SystemExit, "The windows libraries depend on bin/libunwind.dll"):
            package_addon.main()

    def test_packaging_fails_without_a_license_or_the_notices(self):
        self.build("libreact_native.linux.editor.x86_64.so")
        for notice in package_addon.NOTICES:
            text = (self.root / notice).read_text(encoding="utf-8")
            (self.root / notice).unlink()
            with self.assertRaisesRegex(SystemExit, f"The archives need {notice}"):
                package_addon.main()
            (self.root / notice).write_text(text, encoding="utf-8")
        package_addon.main()


if __name__ == "__main__":
    unittest.main()
