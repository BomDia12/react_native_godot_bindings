#!/usr/bin/env python3
"""Fails when a Linux library needs a newer glibc or libstdc++ than the oldest supported distributions have.

glibc 2.28 and GCC 8's libstdc++ are RHEL 8's, which scripts/build_portable_linux.sh builds for.
Usage: check_portability.py <library>...
"""
import re
import subprocess
import sys

NEWEST = {"GLIBC": (2, 28), "GLIBCXX": (3, 4, 25), "CXXABI": (1, 3, 11)}
VERSIONED_SYMBOL = re.compile(r"\*UND\*.*\((GLIBC|GLIBCXX|CXXABI)_([\d.]+)\)\s+(\S+)")


def newer_symbols(symbol_table: str) -> list[str]:
    """The undefined symbols of an `objdump -T` listing whose version is too new."""
    return [
        f"{symbol} needs {library}_{version}"
        for library, version, symbol in VERSIONED_SYMBOL.findall(symbol_table)
        if tuple(map(int, version.split("."))) > NEWEST[library]
    ]


def main(libraries: list[str]) -> int:
    failed = False
    for library in libraries:
        listing = subprocess.run(["objdump", "-T", library], check=True, capture_output=True, text=True).stdout
        for problem in newer_symbols(listing):
            print(f"{library}: {problem}", file=sys.stderr)
            failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
