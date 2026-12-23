"""Prints how Emscripten compiles its C++ runtime with WebAssembly exceptions and threads, as JSON.

Godot's web templates export a C++ runtime that is built without exceptions, whose functions abort
instead of throwing. The extension therefore links its own, with every symbol hidden so that nothing
binds to the engine's.
"""
import json
import os
import shutil
import sys

LIBRARIES = ("libc++-mt-legacyexcept", "libc++abi-mt-legacyexcept", "libunwind-mt-legacyexcept")


def libraries():
    sys.path.insert(0, os.path.dirname(os.path.realpath(shutil.which("emcc"))))
    from tools import system_libs

    found = {}
    for library_class in system_libs.Library.get_inheritance_tree():
        if library_class.name not in ("libc++", "libc++abi", "libunwind"):
            continue
        for options in library_class.variations():
            library = library_class(**options)
            if library.get_base_name() in LIBRARIES:
                library.build_dir = "."
                found[library.get_base_name()] = {"flags": library.get_cflags(), "sources": library.get_files()}
    return found


if __name__ == "__main__":
    json.dump(libraries(), sys.stdout)
