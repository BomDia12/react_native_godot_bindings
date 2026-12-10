"""What React Native's extension SDK holds, which its ABI id covers.

scripts/package_extension_sdk.sh runs it as a script:

    react_native_sdk.py headers <root>             prints the headers the SDK ships, relative to
                                                   the repository root and each followed by a NUL
    react_native_sdk.py check <root> <record>...   fails when the files the SDK ships changed
                                                   since a react_native_abi.json was written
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


def shipped_files_digest(root):
    """Hashes the headers and build files the SDK ships."""
    digest = hashlib.sha256()
    for path in headers(root) + BUILD_FILES:
        digest.update(path.encode("utf-8") + b"\0")
        with open(os.path.join(root, path), "rb") as file:
            digest.update(file.read())
    return digest.hexdigest()


def abi_id(root, env, fields, shipped_files):
    """Hashes what a library's binary depends on: the digest of the SDK's shipped files, the
    godot-cpp options that change its interface, and the given fields."""
    digest = hashlib.sha256(shipped_files.encode("utf-8"))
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


def stale_records(root, records):
    """The react_native_abi.json records written from other shipped files than root's."""
    current = shipped_files_digest(root)
    stale = []
    for record in records:
        with open(record, encoding="utf-8") as file:
            if json.load(file).get("shipped_files") != current:
                stale.append(record)
    return stale


def main(command, root, *records):
    if command == "headers":
        sys.stdout.write("".join(path + "\0" for path in headers(root)))
        return 0
    stale = stale_records(root, records)
    for record in stale:
        sys.stderr.write("%s hashes other headers or build files than the SDK would ship, so rebuild the extension with scripts/build_extension.sh.\n" % record)
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
