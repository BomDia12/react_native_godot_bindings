import pathlib
import unittest

EXTENSION = pathlib.Path(__file__).resolve().parents[2] / "extension/react_native_bindings"
SCHEDULER = "react/renderer/runtimescheduler/RuntimeScheduler_Modern.cpp"


# The code after the includes, without comments on their own line and whitespace.
def code(path):
    lines = path.read_text().split("namespace facebook::react {", 1)[1].splitlines()
    return "".join("".join(line.split()) for line in lines if not line.strip().startswith("//"))


class ReplacedSourcesTest(unittest.TestCase):
    def test_scheduler_differs_from_upstream_only_in_keeping_its_queues(self):
        upstream = code(EXTENSION / "thirdparty/react-native/packages/react-native/ReactCommon" / SCHEDULER)
        call = "clearQueues();onTaskError_(runtime,error);"
        self.assertEqual(upstream.count(call), 1)
        start = upstream.index("voidRuntimeScheduler_Modern::clearQueues(){")
        end = upstream.index("voidRuntimeScheduler_Modern::markYieldingOpportunity(")
        expected = (upstream[:start] + upstream[end:]).replace(call, "onTaskError_(runtime,error);")
        self.assertEqual(code(EXTENSION / "react_platform" / SCHEDULER), expected)


if __name__ == "__main__":
    unittest.main()
