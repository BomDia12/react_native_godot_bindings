#!/usr/bin/env python3
"""Fails when a log has sanitizer reports that involve the module's own code."""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check_baseline_log import sanitizer_failures  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    arguments = parser.parse_args()
    lines = arguments.log.read_text(encoding="utf-8", errors="replace").splitlines()
    failures = sanitizer_failures(lines)
    for line_number, finding in failures:
        print(f"{arguments.log}:{line_number}: {finding}: {lines[line_number - 1].strip()}", file=sys.stderr)
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
