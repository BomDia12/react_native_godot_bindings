import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from check_portability import newer_symbols


class CheckPortabilityTests(unittest.TestCase):
    def test_symbols_newer_than_the_oldest_supported_system_are_reported(self):
        listing = """
0000000000000000      DF *UND*	0000000000000000 (GLIBC_2.28) fcntl64
0000000000000000  w   DF *UND*	0000000000000000 (GLIBC_2.38) __isoc23_strtol
0000000000000000      DF *UND*	0000000000000000 (GLIBCXX_3.4.25) older
0000000000000000      DF *UND*	0000000000000000 (GLIBCXX_3.4.32) newer
0000000001a7da2c g    DO .rodata	0000000000000004  Base        defined
"""
        self.assertEqual(newer_symbols(listing), ["__isoc23_strtol needs GLIBC_2.38", "newer needs GLIBCXX_3.4.32"])


if __name__ == "__main__":
    unittest.main()
