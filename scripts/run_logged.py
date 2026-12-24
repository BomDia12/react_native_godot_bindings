#!/usr/bin/env python3
"""Runs a command with its output in a log file, for at most five minutes, and exits as it did.

Usage: scripts/run_logged.py <log> <command> [arguments]
"""
import shutil
import subprocess
import sys

from process_tree import kill_process_tree

TIMEOUT_SECONDS = 300


def main() -> int:
    log, command, *arguments = sys.argv[1:]
    with open(log, "wb") as output:
        # On Windows, npx is npx.cmd, which only its full name starts.
        process = subprocess.Popen([shutil.which(command) or command, *arguments], stdout=output, stderr=subprocess.STDOUT, start_new_session=True)
        try:
            return process.wait(TIMEOUT_SECONDS)
        except subprocess.TimeoutExpired:
            kill_process_tree(process)
            print(f"{command} didn't finish in {TIMEOUT_SECONDS} seconds; see {log}.", file=sys.stderr)
            return 124


if __name__ == "__main__":
    sys.exit(main())
