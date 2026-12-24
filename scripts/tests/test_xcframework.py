import plistlib
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "extension"))

import xcframework

FRAMEWORK = "librn_meter.ios.template_debug.framework"
BINARY = f"{FRAMEWORK}/librn_meter.ios.template_debug"


def environment(platform="ios", suffix=".ios.template_debug.arm64"):
    return {"platform": platform, "target": "template_debug", "suffix": suffix, "SHLIBSUFFIX": ".dylib", "ios_min_version": "15.0"}


class XcframeworkTests(unittest.TestCase):
    def setUp(self):
        temporary_directory = tempfile.TemporaryDirectory()
        self.addCleanup(temporary_directory.cleanup)
        self.directory = Path(temporary_directory.name)
        self.xcframework = self.directory / "librn_meter.ios.template_debug.xcframework"

    def build(self, env):
        binary = Path(xcframework.library_path(env, str(self.directory), "rn_meter"))
        binary.parent.mkdir(parents=True)
        binary.write_text("binary", encoding="utf-8")
        xcframework.write_info([binary.parent / "Info.plist"], [binary], env)
        return binary

    def test_a_library_is_one_file_except_on_ios(self):
        self.assertEqual(xcframework.library_path(environment("macos", ".macos.template_debug.universal"), "bin", "rn_meter"), "bin/librn_meter.macos.template_debug.universal.dylib")
        self.assertEqual(xcframework.library_path(environment(), "bin", "rn_meter"), f"bin/{self.xcframework.name}/ios-arm64/{BINARY}")

    def test_an_xcframework_describes_the_slices_built_so_far(self):
        device, simulator = environment(), environment(suffix=".ios.template_debug.x86_64.simulator")
        self.build(device)
        self.assertEqual(xcframework.library_names(device, str(self.directory)), ["rn_meter"])
        self.assertEqual(xcframework.library_names(simulator, str(self.directory)), [])
        binary = self.build(simulator)
        libraries = plistlib.loads((self.xcframework / "Info.plist").read_bytes())["AvailableLibraries"]
        self.assertEqual([library["LibraryIdentifier"] for library in libraries], ["ios-arm64", "ios-x86_64-simulator"])
        self.assertEqual([library.get("SupportedPlatformVariant") for library in libraries], [None, "simulator"])
        self.assertEqual({library["BinaryPath"] for library in libraries}, {BINARY})
        self.assertEqual(plistlib.loads((binary.parent / "Info.plist").read_bytes())["CFBundleExecutable"], binary.name)


if __name__ == "__main__":
    unittest.main()
