import re
import subprocess
import unittest
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[2]
HERMESC = REPO_ROOT / "packages/godot-react-native/node_modules/hermes-compiler/hermesc/linux64-bin/hermesc"
BYTECODE_VERSION = REPO_ROOT / "extension/react_native_bindings/engines/hermes/include/hermes/BCGen/HBC/BytecodeVersion.h"


class HermesBytecodeTests(unittest.TestCase):
    @unittest.skipUnless(HERMESC.is_file() and BYTECODE_VERSION.is_file(), "needs the package's hermes-compiler and the Hermes checkout")
    def test_the_compiler_emits_the_bytecode_the_module_runs(self):
        output = subprocess.run([str(HERMESC), "-version"], capture_output=True, text=True, check=True).stdout
        compiler = int(re.search(r"HBC bytecode version: (\d+)", output).group(1))
        runtime = int(re.search(r"BYTECODE_VERSION = (\d+);", BYTECODE_VERSION.read_text(encoding="utf-8")).group(1))
        self.assertEqual(compiler, runtime)


if __name__ == "__main__":
    unittest.main()
