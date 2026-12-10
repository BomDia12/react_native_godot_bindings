"""What React Native's extension SDK holds, which its ABI id covers.

Run as a script, it prints the headers the SDK ships, relative to the repository root and each
followed by a NUL, for scripts/package_extension_sdk.sh.
"""
import hashlib
import json
import os
import sys

MODULE_DIR = "modules/react_native_bindings"
THIRD_PARTY_DIR = MODULE_DIR + "/thirdparty"
HEADER_DIRS = [
    THIRD_PARTY_DIR + "/react-native/packages/react-native/ReactCommon",
    THIRD_PARTY_DIR + "/react-native/packages/react-native/ReactCxxPlatform",
    THIRD_PARTY_DIR + "/folly",
    THIRD_PARTY_DIR + "/configured",
    THIRD_PARTY_DIR + "/fmt/include",
    THIRD_PARTY_DIR + "/fast_float/include",
    THIRD_PARTY_DIR + "/boost",
    THIRD_PARTY_DIR + "/nlohmann_json/include",
    MODULE_DIR + "/engines/hermes/API",
    MODULE_DIR + "/engines/hermes/public",
    MODULE_DIR + "/engines/hermes/include",
    "extension/godot-cpp/include",
]
HEADER_EXTENSIONS = (".h", ".hpp", ".ipp", ".inc", ".def")
# The build scripts that decide the shims, defines and flags a library compiles with.
BUILD_FILES = ["extension/engine_headers.py", "extension/godot_shims.py", "extension/godot_cpp_options.py", MODULE_DIR + "/react_native_sources.py"]
# godot-cpp options that change the interface a library compiles against, or how it links.
ABI_OPTIONS = ("api_version", "build_profile", "use_hot_reload", "disable_exceptions", "use_static_cpp", "symbols_visibility")
ABI_TAG_PREFIX = "RN_ABI_ID="


def _files(root, directory, skipped=()):
    # Third-party folders may be links to a shared checkout.
    for current, subdirectories, files in os.walk(os.path.join(root, directory), followlinks=True):
        subdirectories[:] = sorted(name for name in subdirectories if os.path.relpath(os.path.join(current, name), root) not in skipped)
        yield from (os.path.relpath(os.path.join(current, name), root) for name in sorted(files))


def headers(root):
    skipped = {MODULE_DIR + "/" + name for name in ("engines", "thirdparty", "tests")}
    module = [path for path in _files(root, MODULE_DIR, skipped) if path.endswith(".h") and not path.endswith(".gen.h")]
    return module + [path for directory in HEADER_DIRS for path in _files(root, directory) if path.endswith(HEADER_EXTENSIONS)]


def abi_options(env):
    return {name: str(env.get(name)) for name in ABI_OPTIONS}


def abi_id(root, env, fields):
    """Hashes what a library's binary depends on: the SDK's headers and build files, the
    godot-cpp options that change its interface, and the given fields."""
    digest = hashlib.sha256()
    for path in headers(root) + BUILD_FILES:
        digest.update(path.encode("utf-8") + b"\0")
        with open(os.path.join(root, path), "rb") as file:
            digest.update(file.read())
    if env.get("build_profile"):
        with open(env["build_profile"], "rb") as profile:
            digest.update(profile.read())
    digest.update(json.dumps([abi_options(env)] + fields).encode("utf-8"))
    return digest.hexdigest()[:16]


def abi_header(abi_id):
    return (
        "#pragma once\n\n"
        '#define RN_ABI_ID "%s"\n'
        '#define RN_ABI_TAG_PREFIX "%s"\n'
        "// Autolinking reads a binary's ABI id from this string.\n"
        "#define RN_ABI_TAG RN_ABI_TAG_PREFIX RN_ABI_ID\n"
        '#define RN_LIBRARY_EXPORT __attribute__((visibility("default")))\n'
    ) % (abi_id, ABI_TAG_PREFIX)


def configure_asan(env):
    # Hermes's -asan variant is built with clang, whose sanitizer runtime GCC's doesn't mix with.
    # scripts/build_extension.sh names the pinned clang through CC and CXX.
    env.Replace(CC=os.environ.get("CC", "clang"), CXX=os.environ.get("CXX", "clang++"))
    # Godot's official binaries carry no sanitizer runtime, so the library links clang's shared
    # one, which also holds UndefinedBehaviorSanitizer's, and Godot runs with it preloaded.
    env.Append(
        CPPDEFINES=["ASAN_ENABLED", "UBSAN_ENABLED"],
        CCFLAGS=["-fsanitize=address,undefined"],
        LINKFLAGS=["-fsanitize=address,undefined", "-shared-libasan"],
    )


if __name__ == "__main__":
    sys.stdout.write("".join(path + "\0" for path in headers(sys.argv[1])))
