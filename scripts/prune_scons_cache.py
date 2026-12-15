#!/usr/bin/env python3
"""Prunes an SCons cache to a size limit, removing the least recently used files first.

Godot's builds prune their cache this way with cache_limit, which godot-cpp's lack.
"""
import argparse
from pathlib import Path

GIB = 1024**3


def prune(cache: Path, limit_bytes: int) -> list[Path]:
    """Removes the files past the limit, counting from the most recently used, and returns them."""
    files = sorted((path for path in cache.glob("*/*") if path.is_file()), key=lambda path: path.stat().st_atime, reverse=True)
    kept = 0
    removed = []
    for path in files:
        kept += path.stat().st_size
        if kept > limit_bytes:
            path.unlink()
            removed.append(path)
    return removed


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path, help="SCons cache directory")
    parser.add_argument("limit", type=float, help="size limit in GiB")
    arguments = parser.parse_args()
    removed = prune(arguments.cache, int(arguments.limit * GIB))
    print(f"Pruned {len(removed)} files from {arguments.cache}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
