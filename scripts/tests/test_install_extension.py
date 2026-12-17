import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import install_extension


class InstallExtensionTests(unittest.TestCase):
    def test_the_addon_carries_the_license_and_third_party_notices(self):
        with tempfile.TemporaryDirectory() as directory:
            project = Path(directory) / "game"
            bin_dir = Path(directory) / "bin"
            project.mkdir()
            bin_dir.mkdir()
            (project / "project.godot").write_text("", encoding="utf-8")
            (bin_dir / "libreact_native.linux.editor.x86_64.so").write_bytes(b"")
            install_extension.install(project, bin_dir)
            addon = project / install_extension.ADDON
            for name in ("LICENSE", "THIRD_PARTY_NOTICES.txt"):
                self.assertEqual((addon / name).read_bytes(), (install_extension.REPO_ROOT / name).read_bytes())


if __name__ == "__main__":
    unittest.main()
