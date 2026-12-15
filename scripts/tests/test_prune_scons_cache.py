import os
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from prune_scons_cache import prune


class PruneSconsCacheTests(unittest.TestCase):
    def test_removes_least_recently_used_files_past_the_limit(self):
        with tempfile.TemporaryDirectory() as directory:
            cache = Path(directory)
            (cache / "config").write_bytes(b"x" * 100)
            ages = {"newest": 10, "middle": 20, "oldest": 30, "older": 25}
            for name, age in ages.items():
                path = cache / name[:2] / name
                path.parent.mkdir(exist_ok=True)
                path.write_bytes(b"x" * 100)
                os.utime(path, (1_000_000 - age, 1_000_000))
            removed = prune(cache, 250)
            self.assertEqual(sorted(path.name for path in removed), ["older", "oldest"])
            self.assertEqual(sorted(path.name for path in cache.glob("*/*")), ["middle", "newest"])
            self.assertTrue((cache / "config").is_file())

    def test_keeps_a_cache_within_the_limit(self):
        with tempfile.TemporaryDirectory() as directory:
            cache = Path(directory)
            (cache / "ab").mkdir()
            (cache / "ab" / "object").write_bytes(b"x" * 100)
            self.assertEqual(prune(cache, 100), [])
            self.assertTrue((cache / "ab" / "object").is_file())


if __name__ == "__main__":
    unittest.main()
