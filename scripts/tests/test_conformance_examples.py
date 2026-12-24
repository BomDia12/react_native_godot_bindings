import re
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
UPSTREAM_LIST = "extension/react_native_bindings/thirdparty/react-native/packages/rn-tester/js/utils/RNTesterList.android.js"
KEY = re.compile(r"^  (?:'([^']+)'|(\w+)):", re.MULTILINE)


def keys(source: str, name: str) -> list[str]:
    literal = source.split(f"export const {name} = {{", 1)[1].split("\n};", 1)[0]
    return [quoted or plain for quoted, plain in KEY.findall(literal)]


class ConformanceExamplesTests(unittest.TestCase):
    def test_every_upstream_example_runs_or_has_a_reason_not_to(self):
        upstream = re.findall(r"key: '([^']+)'", (REPO_ROOT / UPSTREAM_LIST).read_text(encoding="utf-8"))
        ours = (REPO_ROOT / "tests/conformance/example_list.js").read_text(encoding="utf-8")
        self.assertGreater(len(upstream), 70)
        self.assertCountEqual(keys(ours, "examples") + keys(ours, "excluded"), upstream)


if __name__ == "__main__":
    unittest.main()
