#!/usr/bin/env python
"""Builds native libraries against React Native for Godot's extension SDK.

scripts/package_extension_sdk.sh copies this script to the SDK's root. A library's
SConstruct reads it and builds with the environment it returns:

    env = SConscript(ARGUMENTS["react_native_sdk"] + "/library.py")
    env.ReactNativeLibrary("rn_my_library", Glob("*.cpp"))

scons takes the SDK directory as react_native_sdk=<dir>, and the platform, target and arch
of the libreact_native binary the library loads into. asan=yes builds against the
AddressSanitizer build of libreact_native, into godot/bin/asan/.
"""
import json
import os
import shutil
import subprocess
import sys

from SCons.Errors import UserError

SDK_DIR = Dir(".").srcnode().abspath
EXTENSION_DIR = os.path.join(SDK_DIR, "extension")
MODULE_DIR = os.path.join(SDK_DIR, "modules", "react_native_bindings")
GODOT_CPP_DIR = os.path.join(EXTENSION_DIR, "godot-cpp")
SHIM_DIR = os.path.join(EXTENSION_DIR, "build", "include")
sys.path[:0] = [EXTENSION_DIR, MODULE_DIR, GODOT_CPP_DIR]

import godot_shims
import react_native_sdk
import react_native_sources
from engine_headers import ENGINE_HEADERS

env = Environment(tools=["default"], PLATFORM="")
env.PrependENVPath("PATH", os.getenv("PATH"))
options = Variables([os.path.join(EXTENSION_DIR, "godot_cpp_options.py")], ARGUMENTS)
options.Add(BoolVariable("asan", "Build against React Native's AddressSanitizer build", False))
# godot-cpp's tool looks for its platform tools in tools/ beside the SConscript that loads it,
# so the SDK keeps them at its root.
godot_cpp = Tool("godotcpp", toolpath=[os.path.join(SDK_DIR, "tools")])
godot_cpp.options(options, env)
options.Update(env)
godot_cpp.generate(env)
env.Append(CPPPATH=[os.path.join(GODOT_CPP_DIR, "include"), os.path.join(GODOT_CPP_DIR, "gen", "include")])

platform = env["platform"]
variant = env["suffix"] + (".asan" if env["asan"] else "")
react_native_binary = os.path.join(EXTENSION_DIR, "bin", "asan" if env["asan"] else "", "libreact_native%s%s" % (env["suffix"], env["SHLIBSUFFIX"]))
if not os.path.isfile(react_native_binary):
    raise UserError("This SDK has no %s to build against." % os.path.relpath(react_native_binary, EXTENSION_DIR))

abi_dir = os.path.join(EXTENSION_DIR, "build", "abi" + variant)
with open(os.path.join(abi_dir, "react_native_abi.json"), encoding="utf-8") as record:
    abi = json.load(record)
overridden = [name for name, value in react_native_sdk.abi_options(env).items() if value != abi["options"][name]]
if overridden:
    raise UserError(
        "React Native's ABI id covers these godot-cpp options, so a library builds with the SDK's values:\n"
        + "".join("  %s=%s\n" % (name, abi["options"][name]) for name in overridden)
    )

env_react_native = env.Clone()
env_react_native.Append(CPPDEFINES=["RN_GDEXTENSION"])
if env["asan"]:
    react_native_sdk.configure_asan(env_react_native)

env_upstream = env_react_native.Clone()
react_native_sources.configure_upstream_environment(env_upstream, env.debug_features, [])
env_upstream.Prepend(CPPPATH=[SHIM_DIR])
env_upstream.Append(CCFLAGS=["-w"])

react_native_sources.configure_module_environment(env_react_native, env.debug_features, [])
# Libraries include React Native's headers as react_native_bindings/<path>, as in the engine build.
env_react_native.Prepend(CPPPATH=[SHIM_DIR, abi_dir, os.path.dirname(MODULE_DIR)])

ENTRY_POINTS = """#include "modules/register_module_types.h"
#include "react_native_abi.h"

void initialize_{name}_module(ModuleInitializationLevel p_level);
void uninitialize_{name}_module(ModuleInitializationLevel p_level);

extern "C" RN_LIBRARY_EXPORT const char *rn_library_abi() {{ return {abi_tag}; }}
extern "C" RN_LIBRARY_EXPORT void rn_library_initialize(ModuleInitializationLevel p_level) {{ initialize_{name}_module(p_level); }}
extern "C" RN_LIBRARY_EXPORT void rn_library_uninitialize(ModuleInitializationLevel p_level) {{ uninitialize_{name}_module(p_level); }}
"""


def package_root(directory):
    while not os.path.isfile(os.path.join(directory, "package.json")):
        if os.path.dirname(directory) == directory:
            raise UserError("A native library's SConstruct must be inside its package, next to or below package.json.")
        directory = os.path.dirname(directory)
    return directory


def generate_codegen(root, output_dir):
    with open(os.path.join(root, "package.json"), encoding="utf-8") as package:
        if "codegenConfig" not in json.load(package):
            return []
    if subprocess.run(["node", os.path.join(SDK_DIR, "library_codegen.cjs"), root, output_dir, abi["version"]]).returncode != 0:
        raise UserError("Codegen failed for %s." % root)
    return react_native_sources.cpp_sources(output_dir)


def dependency_library(root, package):
    found = subprocess.run(["node", os.path.join(SDK_DIR, "library_dependency.cjs"), root, package], capture_output=True, text=True)
    if found.returncode != 0:
        raise UserError(found.stderr.strip())
    return json.loads(found.stdout)


def dependency_binaries(package, library):
    directory = os.path.join(library["binaries"], "asan" if env["asan"] else "")
    suffix = env["suffix"] + env["SHLIBSUFFIX"]
    binaries = sorted(file for file in os.listdir(directory) if file.startswith("lib") and file.endswith(suffix)) if os.path.isdir(directory) else []
    if not binaries:
        raise UserError("%s has no lib*%s in %s to link against. Build it first." % (package, suffix, directory))
    return [os.path.join(directory, file) for file in binaries]


def metadata_path(binaries_dir, name):
    return os.path.join(binaries_dir, name + ".react_native.json")


def dependency_metadata(package, library, binary):
    name = os.path.basename(binary)[len("lib") : -len(env["suffix"] + env["SHLIBSUFFIX"])]
    path = metadata_path(library["binaries"], name)
    if not os.path.isfile(path):
        raise UserError("%s has no %s beside lib%s. Rebuild it with ReactNativeLibrary." % (package, os.path.basename(path), name))
    with open(path, encoding="utf-8") as metadata:
        return json.load(metadata)


def nm(*arguments):
    compiler = env.subst("$CXX")
    # clang's link-time optimization writes bitcode, which only its own nm reads.
    own = subprocess.run([compiler, "-print-prog-name=llvm-nm"], capture_output=True, text=True, check=True).stdout.strip() if "clang" in compiler else ""
    command = [shutil.which(own) or "nm", "-P", "--defined-only", *arguments]
    return subprocess.run(command, capture_output=True, text=True, check=True).stdout


def write_class_flags(target, source, env):
    objects = [str(file) for file in source if str(file).endswith(env["SHOBJSUFFIX"])]
    binaries = [str(file) for file in source if str(file) not in objects]
    if platform in ("macos", "ios"):
        # Their loader merges a library's copies with the ones already loaded.
        inherited = set()
    else:
        # Windows links import libraries, which have no dynamic symbol table.
        exports = nm(*binaries) if platform == "windows" else nm("-D", *binaries)
        inherited = react_native_sdk.class_flags(nm(*objects)) & react_native_sdk.class_flags(exports)
    godot_shims.write_if_changed(str(target[0]), react_native_sdk.class_flags_source(sorted(inherited)))


def object_path(object_dir, source, source_dir):
    return os.path.join(object_dir, os.path.splitext(os.path.relpath(source, source_dir))[0] + env["SHOBJSUFFIX"])


def ReactNativeLibrary(env, name, sources, dependencies=None, engine_headers=None, abi_id=None):
    """Builds godot/bin/lib<name>.<platform>.<target>.<arch>.<ext> in the library's package.

    It compiles the sources and the package's codegen output, links against libreact_native,
    and adds the entry points through which React Native calls initialize_<name>_module() and
    uninitialize_<name>_module(). dependencies names the packages of the native libraries
    this one uses: it sees their module's headers and their codegen's, as in an engine build,
    and links against their binaries, which must be built first. engine_headers maps engine
    headers that React Native's SDK has no shim for to the godot-cpp headers that replace
    them; the dependencies' entries apply too, as their headers may include those engine
    headers. abi_id replaces the SDK's ABI id, which only tests do.

    It records the dependencies and the engine header entries in godot/bin/<name>.react_native.json,
    which autolinking orders libraries by and the libraries that depend on this one read.
    """
    source_dir = env.Dir("#").abspath
    root = package_root(source_dir)
    build_dir = os.path.join(root, "godot", "build", name + variant)
    SConsignFile(os.path.join(root, "godot", "build", "sconsign"))

    dependencies = dependencies or []
    entry = os.path.join(build_dir, "rn_library_entry.cpp")
    abi_tag = 'RN_ABI_TAG_PREFIX "%s"' % abi_id if abi_id is not None else "RN_ABI_TAG"
    entry_points = ENTRY_POINTS.format(name=name, abi_tag=abi_tag)
    if platform in react_native_sdk.CONSTRUCT_INFO_PLATFORMS:
        entry_points += react_native_sdk.CONSTRUCT_INFO_SOURCE
    godot_shims.write_if_changed(entry, entry_points)
    codegen_dir = os.path.join(build_dir, "codegen")
    codegen_sources = generate_codegen(root, codegen_dir)

    # An engine build puts each module's directory, and the one holding it, on the include path.
    include_dirs = [source_dir, os.path.dirname(source_dir)]
    codegen_dirs = [codegen_dir]
    linked = [env.File(react_native_sources.link_target(platform, react_native_binary))]
    dependency_records = []
    for package in dependencies:
        library = dependency_library(root, package)
        if library["module"] is not None:
            include_dirs += [library["module"], os.path.dirname(library["module"])]
        # The dependency's binary holds its codegen's objects, so only its headers are needed.
        dependency_codegen_dir = os.path.join(build_dir, "dependencies", package, "codegen")
        generate_codegen(library["root"], dependency_codegen_dir)
        if os.path.isdir(dependency_codegen_dir):
            codegen_dirs.append(dependency_codegen_dir)
        for binary in dependency_binaries(package, library):
            linked.append(env.File(react_native_sources.link_target(platform, binary)))
            dependency_records.append(dependency_metadata(package, library, binary))
    record = react_native_sdk.library_record(dependencies, engine_headers or {}, dependency_records)

    sources = [env.File(source).srcnode().abspath for source in Flatten(sources)]
    headers = [os.path.join(source_dir, file) for file in os.listdir(source_dir) if file.endswith(".h")]
    missing = godot_shims.missing_engine_headers(sources + headers, {**ENGINE_HEADERS, **record["engine_headers"]}, [])
    record["engine_headers"] = {**godot_shims.derived_engine_headers(missing, GODOT_CPP_DIR), **record["engine_headers"]}
    unmapped = sorted(header for header in missing if header not in record["engine_headers"])
    if unmapped:
        raise UserError(
            "React Native can't resolve these engine headers. Pass ReactNativeLibrary(engine_headers=...) the godot-cpp headers that replace them:\n"
            + "".join("  %s (included by %s)\n" % (header, os.path.relpath(missing[header], source_dir)) for header in unmapped)
        )
    library_shim_dir = os.path.join(build_dir, "include")
    godot_shims.write_library_shims(library_shim_dir, record["engine_headers"], ENGINE_HEADERS, GODOT_CPP_DIR)

    codegen_flags = ["-isystem" + directory for directory in codegen_dirs]
    env_library = env.Clone()
    env_library.Prepend(CPPPATH=[library_shim_dir])
    env_library.Append(CPPPATH=include_dirs, CXXFLAGS=codegen_flags)
    if platform in react_native_sdk.CONSTRUCT_INFO_PLATFORMS:
        construct_info = os.path.join(build_dir, "rn_construct_info.h")
        godot_shims.write_if_changed(construct_info, react_native_sdk.CONSTRUCT_INFO_HEADER)
        env_library.Append(CXXFLAGS=["-include", construct_info], LINKFLAGS=[react_native_sdk.CONSTRUCT_INFO_FLAG])
    env_codegen = env_upstream.Clone()
    env_codegen.Append(CXXFLAGS=codegen_flags)

    object_dir = os.path.join(build_dir, "obj")
    objects = [env_library.SharedObject(object_path(object_dir, source, source_dir), source) for source in sources]
    objects += env_library.SharedObject(object_path(object_dir, entry, build_dir), entry)
    objects += [env_codegen.SharedObject(object_path(os.path.join(object_dir, "codegen"), source, codegen_dir), source) for source in codegen_sources]
    class_flags = env_library.Command(os.path.join(build_dir, "rn_class_flags.cpp"), objects + linked, Action(write_class_flags, "Listing the inherited classes of %s" % name))
    objects += env_library.SharedObject(object_path(object_dir, str(class_flags[0]), build_dir), class_flags)

    output = os.path.join(root, "godot", "bin", "asan" if env["asan"] else "", "lib%s%s%s" % (name, env["suffix"], env["SHLIBSUFFIX"]))
    # libreact_native holds the only copy of godot-cpp, which libraries reach through it.
    env_library.Replace(LIBS=linked)
    env_library.Append(
        LINKFLAGS=react_native_sources.linker_flags(platform, "own_name", output) + react_native_sources.linker_flags(platform, "find_beside_itself")
    )
    library = env_library.SharedLibrary(output, objects)
    metadata = metadata_path(os.path.join(root, "godot", "bin"), name)
    godot_shims.write_if_changed(metadata, json.dumps(record, indent=2, sort_keys=True) + "\n")
    Clean(library, metadata)
    Default(library)
    return library


env_react_native.AddMethod(ReactNativeLibrary)
Return("env_react_native")
