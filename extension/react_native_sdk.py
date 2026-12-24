"""What React Native's extension SDK holds, which its ABI id covers.

scripts/package_extension_sdk.sh runs it as a script:

    react_native_sdk.py headers <root>             prints the headers the SDK ships, relative to
                                                   the repository root and each followed by a NUL
    react_native_sdk.py check <root> <binary>...   fails when a libreact_native binary isn't the
                                                   build its react_native_abi.json records, or the
                                                   files the SDK ships changed since that build
"""
import hashlib
import json
import os
import re
import sys

import xcframework

MODULE_DIR = "extension/react_native_bindings"
THIRD_PARTY_DIR = MODULE_DIR + "/thirdparty"
HEADER_DIRS = [
    THIRD_PARTY_DIR + "/react-native/packages/react-native/ReactCommon",
    THIRD_PARTY_DIR + "/react-native/packages/react-native/ReactCxxPlatform",
    THIRD_PARTY_DIR + "/folly",
    THIRD_PARTY_DIR + "/configured",
    THIRD_PARTY_DIR + "/glog/src/windows",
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
BUILD_FILES = ["extension/engine_headers.py", "extension/godot_shims.py", "extension/godot_cpp_options.py", "extension/xcframework.py", MODULE_DIR + "/react_native_sources.py"]
# godot-cpp options that change the interface a library compiles against, how it links, or
# which systems it runs on.
ABI_OPTIONS = ("api_version", "build_profile", "use_hot_reload", "disable_exceptions", "use_static_cpp", "symbols_visibility", "macos_deployment_target", "ios_min_version")
ABI_TAG_PREFIX = "RN_ABI_ID="


def _files(root, directory, skipped=()):
    # Third-party folders may be links to a shared checkout.
    for current, subdirectories, files in os.walk(os.path.join(root, directory), followlinks=True):
        subdirectories[:] = sorted(name for name in subdirectories if os.path.relpath(os.path.join(current, name), root) not in skipped)
        yield from (os.path.relpath(os.path.join(current, name), root) for name in sorted(files))


def headers(root):
    skipped = {MODULE_DIR + "/" + name for name in ("engines", "thirdparty")}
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
        # Without dllexport, a library that links another's import library wouldn't export the
        # entry points they both define.
        "#ifdef _WIN32\n"
        "#define RN_LIBRARY_EXPORT __declspec(dllexport)\n"
        "#else\n"
        '#define RN_LIBRARY_EXPORT __attribute__((visibility("default")))\n'
        "#endif\n\n"
        "// Whether a class is bound, which GDCLASS keeps in each library that derives from it.\n"
        "struct RNClassFlag {\n\tconst char *name;\n\tbool *value;\n};\n"
    ) % (abi_id, ABI_TAG_PREFIX)


# Windows has no global symbol scope, and Android's loader ignores RTLD_GLOBAL for a library
# that is already open. So there, a library calls React Native's copy of the function through
# which memnew tells Wrapped's constructor its class. The forced include keeps that call from
# being inlined, where the linker couldn't redirect it.
CONSTRUCT_INFO_PLATFORMS = ("windows", "android")
CONSTRUCT_INFO_FLAG = "-Wl,--wrap=_ZN5godot7Wrapped19_get_construct_infoEv"
CONSTRUCT_INFO_SOURCE = """extern "C" void *rn_construct_info();
extern "C" void *__wrap__ZN5godot7Wrapped19_get_construct_infoEv() { return rn_construct_info(); }
"""
CONSTRUCT_INFO_HEADER = """#pragma once

#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/templates/list.hpp>
#include <godot_cpp/templates/vector.hpp>

#pragma clang attribute push(__attribute__((noinline)), apply_to = function(is_member))
#include <godot_cpp/classes/wrapped.hpp>
#pragma clang attribute pop
"""

CLASS_FLAG = re.compile(r"^(?:__imp_)?(_ZZ\w+16initialize_classEvE11initialized) ", re.MULTILINE)


def class_flags(symbols):
    """The GDCLASS flags in what nm -P prints, which an import library's symbols prefix with __imp_."""
    return set(CLASS_FLAG.findall(symbols))


def class_flags_source(names):
    """Lets React Native set a library's copies of the flags of the classes it derives from."""
    return (
        '#include "react_native_abi.h"\n\n'
        + "".join('extern bool flag_%d __asm__("%s");\n' % (index, name) for index, name in enumerate(names))
        + '\nextern "C" RN_LIBRARY_EXPORT const RNClassFlag *rn_library_class_flags() {\n\tstatic const RNClassFlag flags[] = {\n'
        + "".join('\t\t{ "%s", &flag_%d },\n' % (name, index) for index, name in enumerate(names))
        + "\t\t{},\n\t};\n\treturn flags;\n}\n"
    )


def configure_asan(env):
    # Hermes's -asan variant is built with clang, whose sanitizer runtime GCC's doesn't mix with.
    # scripts/build_extension.sh names the pinned clang through CC and CXX.
    env.Replace(CC=os.environ.get("CC", "clang"), CXX=os.environ.get("CXX", "clang++"))
    # Godot's official binaries carry no sanitizer runtime, so the library links clang's shared
    # one, which also holds UndefinedBehaviorSanitizer's, and Godot runs with it preloaded.
    env.Append(
        CPPDEFINES=["ASAN_ENABLED", "UBSAN_ENABLED"],
        # Line tables name the source files in reports, which tell the module's leaks from others.
        CCFLAGS=["-fsanitize=address,undefined", "-gline-tables-only"],
        LINKFLAGS=["-fsanitize=address,undefined", "-shared-libasan"],
    )
    env.Replace(LINKFLAGS=[flag for flag in env["LINKFLAGS"] if flag != "-s"])


def library_record(dependencies, engine_headers, dependency_records):
    """What ReactNativeLibrary records beside a library's binaries: the packages it depends on,
    and the engine header entries it compiles with. Those include its dependencies' entries,
    as their headers may include those engine headers, and its own take precedence."""
    merged = {}
    for record in dependency_records:
        merged.update(record["engine_headers"])
    merged.update(engine_headers)
    return {"dependencies": dependencies, "engine_headers": merged}


def binaries_by_suffix(path):
    """The binaries of a libreact_native library, which is one unless it is an xcframework."""
    if path.endswith(".xcframework"):
        return xcframework.built_slices(path)
    return {os.path.splitext(os.path.basename(path))[0][len("libreact_native") :]: path}


def binary_record(root, binary, suffix):
    """The react_native_abi.json the build of a libreact_native binary wrote."""
    asan = ".asan" if os.path.basename(os.path.dirname(binary)) == "asan" else ""
    return os.path.join(root, "extension", "build", "abi" + suffix + asan, "react_native_abi.json")


def stale_binaries(root, binaries):
    """Why each libreact_native binary can't ship with its build's record, if it can't."""
    current = shipped_files_digest(root)
    problems = []
    # A DLL's import library holds no ABI id.
    libraries = [path for path in binaries if not path.endswith(".dll.a")]
    for suffix, binary in [entry for path in libraries for entry in binaries_by_suffix(path).items()]:
        record_path = binary_record(root, binary, suffix)
        if not os.path.isfile(record_path):
            problems.append("%s has no %s, so rebuild it with scripts/build_extension.sh." % (binary, record_path))
            continue
        with open(record_path, encoding="utf-8") as file:
            record = json.load(file)
        with open(binary, "rb") as file:
            tag = re.search(rb"%s(\w+)" % ABI_TAG_PREFIX.encode(), file.read())
        if tag is None or tag.group(1).decode() != record["id"]:
            problems.append("%s isn't the build %s records, so rebuild it with scripts/build_extension.sh." % (binary, record_path))
        elif record.get("shipped_files") != current:
            problems.append("%s was built from other headers or build files than the SDK would ship, so rebuild it with scripts/build_extension.sh." % binary)
    return problems


def main(command, root, *binaries):
    if command == "headers":
        sys.stdout.write("".join(path + "\0" for path in headers(root)))
        return 0
    problems = stale_binaries(root, binaries)
    for problem in problems:
        sys.stderr.write(problem + "\n")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
