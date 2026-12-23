"""What the module and the extension build share: React Native's sources, include paths, flags and link inputs."""

import glob
import hashlib
import os
import shutil

MODULE_DIR = os.path.dirname(os.path.abspath(__file__))
THIRDPARTY_DIR = os.path.join(MODULE_DIR, "thirdparty")
CONFIGURED_DIR = os.path.join(THIRDPARTY_DIR, "configured")
REACT_NATIVE_DIR = os.path.join(THIRDPARTY_DIR, "react-native", "packages", "react-native")
REACT_COMMON_DIR = os.path.join(REACT_NATIVE_DIR, "ReactCommon")
REACT_CXX_PLATFORM_DIR = os.path.join(REACT_NATIVE_DIR, "ReactCxxPlatform")
REACT_PLATFORM_DIR = os.path.join(MODULE_DIR, "react_platform")
# Headers that MinGW lacks or names in lowercase, and sources that only Windows replaces.
WINDOWS_PLATFORM_DIR = os.path.join(REACT_PLATFORM_DIR, "windows")
# Sources that only the web replaces.
WEB_PLATFORM_DIR = os.path.join(REACT_PLATFORM_DIR, "web")
GENERATED_DIR = os.path.join(MODULE_DIR, "generated")
HERMES_DIR = os.path.join(MODULE_DIR, "engines", "hermes")
ENGINE_BUILD_DIR = os.path.join(MODULE_DIR, "engines", "build")

# Listed explicitly so engines/ and thirdparty/ stay out of the build. A new
# folder of module sources has to be added here.
MODULE_SOURCE_DIRS = [
    "components",
    "editor",
    "host",
    "input",
    "interop",
    "mounting",
    "native_modules",
    "root_view",
    "singletons",
    "turbomodules",
]

REACT_COMMON_SOURCE_DIRS = [
    "react/renderer",
    "react/runtime",
    "react/nativemodule/core",
    "react/nativemodule/defaults",
    "react/nativemodule/dom",
    "react/nativemodule/featureflags",
    "react/nativemodule/idlecallbacks",
    "react/nativemodule/intersectionobserver",
    "react/nativemodule/microtasks",
    "react/nativemodule/mutationobserver",
    "react/nativemodule/webperformance",
    "react/nativemodule/viewtransition",
    "react/featureflags",
    "react/bridging",
    "react/debug",
    "react/utils",
    "react/timing",
    "react/performance",
    "jsinspector-modern",
    "jserrorhandler",
    "jsitooling",
    "hermes/inspector-modern",
    "oscompat",
    "reactperflogger",
    "cxxreact",
    "callinvoker",
    "runtimeexecutor",
    "logger",
    "yoga",
]

# Sources that Godot replaces from react_platform/ must leave the build, otherwise
# they link next to their replacement.
REPLACED_SOURCES = {
    "ReactCxxPlatform/react/io/platform/cxx/ResourceLoader.cpp",
    "ReactCxxPlatform/react/http/platform/cxx/WebSocketClient.cpp",
    "ReactCommon/react/renderer/textlayoutmanager/platform/cxx/react/renderer/textlayoutmanager/TextLayoutManager.cpp",
}
WINDOWS_REPLACED_SOURCES = {
    "ReactCommon/cxxreact/JSBigString.cpp",
    "folly/lang/Exception.cpp",
    "folly/system/ThreadName.cpp",
    # File and socket functions that nothing uses and that clash with MinGW's.
    "folly/FileUtil.cpp",
    "folly/net/NetOps.cpp",
    "folly/portability/SysUio.cpp",
}
WEB_REPLACED_SOURCES = {
    "ReactCommon/react/runtime/hermes/HermesInstance.cpp",
    "folly/lang/Exception.cpp",
}

EXCLUDED_DIRECTORY_NAMES = {"tests", "__tests__", "iostests", "jni", "android", "ios", "androidswitch"}

FOLLY_SOURCES = [
    "folly/Conv.cpp",
    "folly/Demangle.cpp",
    "folly/FileUtil.cpp",
    "folly/Format.cpp",
    "folly/ScopeGuard.cpp",
    "folly/SharedMutex.cpp",
    "folly/String.cpp",
    "folly/Unicode.cpp",
    "folly/concurrency/CacheLocality.cpp",
    "folly/container/detail/F14Table.cpp",
    "folly/detail/FileUtilDetail.cpp",
    "folly/detail/Futex.cpp",
    "folly/detail/SplitStringSimd.cpp",
    "folly/detail/StaticSingletonManager.cpp",
    "folly/detail/UniqueInstance.cpp",
    "folly/hash/SpookyHashV2.cpp",
    "folly/io/IOBuf.cpp",
    "folly/json/dynamic.cpp",
    "folly/json/json_pointer.cpp",
    "folly/json/json.cpp",
    "folly/lang/CString.cpp",
    "folly/lang/Exception.cpp",
    "folly/lang/SafeAssert.cpp",
    "folly/lang/ToAscii.cpp",
    "folly/memory/ReentrantAllocator.cpp",
    "folly/memory/SanitizeAddress.cpp",
    "folly/memory/SanitizeLeak.cpp",
    "folly/memory/detail/MallocImpl.cpp",
    "folly/net/NetOps.cpp",
    "folly/portability/SysUio.cpp",
    "folly/synchronization/SanitizeThread.cpp",
    "folly/synchronization/ParkingLot.cpp",
    "folly/system/AtFork.cpp",
    "folly/system/ThreadId.cpp",
    "folly/system/ThreadName.cpp",
]
# Folly's Windows versions of POSIX functions, which are empty elsewhere.
WINDOWS_FOLLY_SOURCES = [
    "folly/portability/SysMman.cpp",
    "folly/portability/SysResource.cpp",
]

GLOG_SOURCES = ["demangle.cc", "logging.cc", "raw_logging.cc", "signalhandler.cc", "symbolize.cc", "utilities.cc", "vlog_is_on.cc"]
FMT_SOURCES = ["src/format.cc"]
DOUBLE_CONVERSION_SOURCES = ["bignum.cc", "bignum-dtoa.cc", "cached-powers.cc", "diy-fp.cc", "double-conversion.cc", "fast-dtoa.cc", "fixed-dtoa.cc", "strtod.cc"]

GLOG_WINDOWS_DIR = os.path.join(THIRDPARTY_DIR, "glog", "src", "windows")

FOLLY_DEFINES = [
    "FOLLY_NO_CONFIG=1",
    "FOLLY_CFG_NO_COROUTINES=1",
    "FOLLY_MOBILE=1",
    "FOLLY_HAVE_CLOCK_GETTIME=1",
    "FOLLY_HAVE_PTHREAD=1",
    "FOLLY_HAVE_XSI_STRERROR_R=1",
]


# M_PI needs _USE_MATH_DEFINES, jsilib-windows.cpp needs _WINDOWS, and glog's Windows headers
# import its functions from a DLL unless GOOGLE_GLOG_DLL_DECL is empty.
WINDOWS_DEFINES = ["_USE_MATH_DEFINES", "_WINDOWS", "NOMINMAX", "WIN32_LEAN_AND_MEAN", "GOOGLE_GLOG_DLL_DECL="]

# Headers that React Native, glog and Folly use without including, as other platforms'
# standard headers bring them in.
WINDOWS_MISSING_HEADERS = ["-include", "cstdlib", "-include", "pthread.h"]


# double-conversion only builds for the architectures it lists. WebAssembly rounds doubles like
# this one, which nothing else checks for.
WEB_DEFINES = ["_MIPS_ARCH_MIPS32R2"]


def react_native_defines(platform, debugger):
    defines = FOLLY_DEFINES + ["HERMES_V1_ENABLED=1", 'LOG_TAG=\\"ReactNative\\"']
    if platform == "windows":
        defines += WINDOWS_DEFINES
    if platform == "web":
        defines += WEB_DEFINES
    return defines + ["HERMES_ENABLE_DEBUGGER=1"] if debugger else defines


# Godot's web templates share their C++ runtime with every module they load, so a weak function
# such as std::string::at would bind to the engine's copy, which is built without exceptions.
WEB_VISIBILITY_FLAGS = ["-fvisibility=hidden", "-fvisibility-inlines-hidden", "-D_LIBCPP_DISABLE_VISIBILITY_ANNOTATIONS", "-D_LIBCXXABI_DISABLE_VISIBILITY_ANNOTATIONS"]

LANGUAGE_FLAGS = ["-std=c++20", "-fexceptions", "-frtti"]


def _isystem(paths):
    return ["-isystem%s" % path for path in paths]


def hermes_variant(platform, arch, debugger, sanitizer=""):
    """Names the Hermes build that scripts/build_hermes.sh writes for a platform ("linux", "android", "windows" or "web")."""
    return "%s-%s%s%s" % (platform, arch, "-debugger" if debugger else "", "-" + sanitizer if sanitizer else "")


def link_archives(platform, arch, debugger, sanitizer=""):
    """The static archives React Native links: Hermes, JSI, boost.context and, on Linux, ICU."""
    variant = hermes_variant(platform, arch, debugger, sanitizer)
    build_dir = os.path.join(ENGINE_BUILD_DIR, variant)
    archives = [
        os.path.join(build_dir, "lib", "libhermesvm_a.a"),
        os.path.join(build_dir, "jsi", "libjsi.a"),
    ] + glob.glob(os.path.join(build_dir, "external", "boost", "*", "libs", "context", "libboost_context.a"))
    if platform == "linux":
        icu_lib_dir = os.path.join(ENGINE_BUILD_DIR, "icu-linux-x86_64", "lib")
        archives += [os.path.join(icu_lib_dir, name) for name in ("libicui18n.a", "libicuuc.a", "libicudata.a")]
    for required_path in [os.path.join(HERMES_DIR, "API"), os.path.join(HERMES_DIR, "include")] + archives:
        if not os.path.exists(required_path):
            raise RuntimeError(
                "Hermes dependency not found at %s. Run scripts/build_hermes.sh %s from the binding repository root."
                % (required_path, variant)
            )
    return archives


# How each platform's linker takes the options the extension and its native libraries need.
# {file} is the library's file name, {framework} the part before its architecture, and
# {import_library} the path of its import library.
_ELF_LINKER = {
    "whole_archive": ["-Wl,--whole-archive", "{archive}", "-Wl,--no-whole-archive"],
    # Hermes, JSI and ICU refer to each other.
    "archives": "-Wl,--start-group $_LIBFLAGS -Wl,--end-group",
    "own_name": ["-Wl,-soname,{file}", "-Wl,--no-undefined"],
    "find_beside_itself": ["-Wl,-rpath,\\$$ORIGIN"],
}
_APPLE_LINKER = {
    "whole_archive": ["-Wl,-force_load,{archive}"],
    # Apple's linker searches the archives until nothing is undefined, and refuses undefined symbols.
    "archives": "$_LIBFLAGS",
}
LINKERS = {
    # Upstream feature flags keep std::atomic<std::optional<double>>, whose 16-byte
    # operations GCC lowers to libatomic calls. glibc before 2.34 keeps its threads and
    # dlopen in libraries of their own.
    "linux": {**_ELF_LINKER, "system_libraries": [":libatomic.a", "pthread", "dl"]},
    # Hermes and React Native's asserts log through Android's liblog.
    "android": {**_ELF_LINKER, "system_libraries": ["log"]},
    # Windows binds a library to the module loaded under the name its import library records.
    "windows": {
        **_ELF_LINKER,
        "own_name": ["-Wl,--export-all-symbols", "-Wl,--out-implib,{import_library}", "-Wl,--no-undefined"],
        "find_beside_itself": [],
        "system_libraries": ["dbghelp", "ole32", "uuid", "winmm", "winpthread", "ws2_32"],
    },
    # A side module imports what it leaves undefined from the engine.
    "web": {"whole_archive": ["{archive}"], "archives": "$_LIBFLAGS", "own_name": [], "find_beside_itself": [], "system_libraries": []},
    "macos": {
        **_APPLE_LINKER,
        "own_name": ["-Wl,-install_name,@rpath/{file}"],
        "find_beside_itself": ["-Wl,-rpath,@loader_path"],
        "system_libraries": [],
        "frameworks": ["CoreFoundation", "Foundation"],
    },
    # Each library is a framework beside the others in the application's Frameworks folder.
    "ios": {
        **_APPLE_LINKER,
        "own_name": ["-Wl,-install_name,@rpath/{framework}.framework/{framework}"],
        "find_beside_itself": ["-Wl,-rpath,@loader_path/.."],
        "system_libraries": [],
        "frameworks": ["CoreFoundation", "Foundation"],
    },
}


def linker_flags(platform, option, binary="", archive=""):
    name = os.path.basename(binary)
    values = {"file": name, "framework": ".".join(name.split(".")[:3]), "import_library": import_library(binary), "archive": archive}
    return [flag.format(**values) for flag in LINKERS[platform][option]]


def import_library(binary):
    """Where a Windows library's import library is, which other libraries link instead of the DLL."""
    return binary + ".a"


def link_target(platform, binary):
    """The file that a library which uses binary links."""
    return import_library(binary) if platform == "windows" else binary


def add_link_inputs(env, platform, archives):
    linker = LINKERS[platform]
    env.Append(LIBS=[env.File(path) for path in archives] + linker["system_libraries"])
    env.Append(LINKFLAGS=[flag for name in linker.get("frameworks", []) for flag in ("-framework", name)])
    for command in ("LINKCOM", "SHLINKCOM"):
        env[command] = env[command].replace("$_LIBFLAGS", linker["archives"])


def configure_module_environment(env, debugger, codegen_dirs):
    """Flags for the module's own sources, which see React Native's headers as system headers.

    Returns the platform headers hash, which the autolinked codegen objects need too.
    """
    env.Append(CXXFLAGS=_isystem(hermes_include_dirs() + include_dirs(env["platform"])[1:]))
    env.Prepend(CPPPATH=[REACT_PLATFORM_DIR])
    # Godot platform headers under react_platform/ include module headers by module-relative path.
    env.Append(CPPPATH=[MODULE_DIR])
    env.Append(CPPDEFINES=react_native_defines(env["platform"], debugger))
    env.Append(CXXFLAGS=LANGUAGE_FLAGS, CCFLAGS=["-fexceptions"])
    if env["platform"] == "windows":
        env.Append(CXXFLAGS=WINDOWS_MISSING_HEADERS)
    env.Append(CXXFLAGS=_isystem(codegen_dirs))
    # These objects reach the platform's props through -isystem headers, which SCons
    # doesn't scan. A props change has to rebuild them, or they read the old layout.
    headers_hash = platform_headers_hash(codegen_dirs)
    env.Append(CPPDEFINES=[("RN_PLATFORM_HEADERS_HASH", headers_hash)])
    return headers_hash


def configure_upstream_environment(env, debugger, codegen_dirs):
    """Flags for upstream React Native, its third-party libraries and react_platform/."""
    env.Prepend(CPPPATH=include_dirs(env["platform"]) + [MODULE_DIR])
    env.Append(CXXFLAGS=_isystem(hermes_include_dirs()))
    env.Append(CPPDEFINES=react_native_defines(env["platform"], debugger))
    env.Append(CXXFLAGS=LANGUAGE_FLAGS, CCFLAGS=["-fexceptions"])
    # Several React Native sources use standard headers they don't include, which
    # upstream's toolchains happen to pull in: the fixed-width integer types of
    # <cstdint>, and the <mutex> that libc++ before NDK r29 included transitively.
    env.Append(CXXFLAGS=["-include", "cstdint", "-include", "mutex"])
    if env["platform"] == "windows":
        env.Append(CXXFLAGS=WINDOWS_MISSING_HEADERS)
    env.Append(CXXFLAGS=_isystem(codegen_dirs))


def glog_environment(env_upstream):
    env = env_upstream.Clone()
    windows = env["platform"] == "windows"
    env.Prepend(CPPPATH=[GLOG_WINDOWS_DIR if windows else os.path.join(CONFIGURED_DIR, "glog-private"), os.path.join(THIRDPARTY_DIR, "glog", "src")])
    # MinGW declares localtime_r only with _POSIX_THREAD_SAFE_FUNCTIONS.
    env.Append(CPPDEFINES=["_POSIX_THREAD_SAFE_FUNCTIONS"] if windows else ["HAVE_PREAD=1"])
    return env


def upstream_sources(platform):
    """Upstream and react_platform/ sources, except glog's and autolinked codegen."""
    third_party = third_party_sources(platform)
    return (
        react_native_sources(platform)
        + generated_sources()
        + react_platform_sources(platform)
        + third_party["folly"]
        + third_party["fmt"]
        + third_party["double-conversion"]
    )


# Tokens that the upstream Android build substitutes into glog's configure templates.
GLOG_TOKENS = {
    "ac_cv_have_unistd_h": "1",
    "ac_cv_have_stdint_h": "1",
    "ac_cv_have_systypes_h": "1",
    "ac_cv_have_inttypes_h": "1",
    "ac_cv_have_libgflags": "0",
    "ac_google_start_namespace": "namespace google {",
    "ac_cv_have_uint16_t": "1",
    "ac_cv_have_u_int16_t": "1",
    "ac_cv_have___uint16": "0",
    "ac_google_end_namespace": "}",
    "ac_cv_have___builtin_expect": "1",
    "ac_google_namespace": "google",
    "ac_cv___attribute___noinline": "__attribute__ ((noinline))",
    "ac_cv___attribute___noreturn": "__attribute__ ((noreturn))",
    "ac_cv___attribute___printf_4_5": "__attribute__((__format__ (__printf__, 4, 5)))",
}


def _is_foreign_platform_directory(relative_path):
    parts = relative_path.split("/")
    return any(parts[index] == "platform" and parts[index + 1] != "cxx" for index in range(len(parts) - 1))


def replaced_sources(platform):
    return REPLACED_SOURCES | {"windows": WINDOWS_REPLACED_SOURCES, "web": WEB_REPLACED_SOURCES}.get(platform, set())


def _collect(root, relative_dirs, label, replaced):
    sources = []
    for relative_dir in relative_dirs:
        for directory, subdirectories, files in os.walk(os.path.join(root, relative_dir)):
            subdirectories[:] = sorted(name for name in subdirectories if name not in EXCLUDED_DIRECTORY_NAMES)
            relative = os.path.relpath(directory, root).replace(os.sep, "/")
            if _is_foreign_platform_directory(relative):
                subdirectories[:] = []
                continue
            for name in sorted(files):
                path = os.path.join(directory, name)
                if name.endswith(".cpp") and f"{label}/{relative}/{name}" not in replaced:
                    sources.append(path)
    return sources


# libjsi from the Hermes build carries only jsi.cpp; these JSI helpers link into the module.
JSI_SOURCES = ["jsi/JSIDynamic.cpp"]


def module_sources():
    """The module's own sources: its root and each of MODULE_SOURCE_DIRS, one level deep."""
    return sorted(glob.glob(os.path.join(MODULE_DIR, "*.cpp"))) + [
        path for name in MODULE_SOURCE_DIRS for path in sorted(glob.glob(os.path.join(MODULE_DIR, name, "*.cpp")))
    ]


def react_native_sources(platform):
    cxx_platform_dirs = sorted(name for name in os.listdir(os.path.join(REACT_CXX_PLATFORM_DIR, "react")) if name not in EXCLUDED_DIRECTORY_NAMES)
    jsi = [os.path.join(REACT_COMMON_DIR, "jsi", path) for path in JSI_SOURCES + ["jsi/jsilib-%s.cpp" % ("windows" if platform == "windows" else "posix")]]
    replaced = replaced_sources(platform)
    return jsi + _collect(REACT_COMMON_DIR, REACT_COMMON_SOURCE_DIRS, "ReactCommon", replaced) + _collect(
        REACT_CXX_PLATFORM_DIR, ["react/" + name for name in cxx_platform_dirs], "ReactCxxPlatform", replaced
    )


def cpp_sources(root):
    return sorted(os.path.join(directory, name) for directory, _, files in os.walk(root) for name in files if name.endswith(".cpp"))


def generated_sources():
    return cpp_sources(GENERATED_DIR)


def platform_headers_hash(extra_dirs=()):
    digest = hashlib.sha256()
    with open(os.path.join(MODULE_DIR, "..", "..", "baseline.env"), "rb") as pins:
        digest.update(pins.read())
    for root in (REACT_PLATFORM_DIR, GENERATED_DIR, *extra_dirs):
        for directory, subdirectories, files in os.walk(root):
            subdirectories.sort()
            for name in sorted(files):
                if name.endswith(".h"):
                    with open(os.path.join(directory, name), "rb") as header:
                        digest.update(header.read())
    return digest.hexdigest()[:16]


def react_platform_sources(platform):
    others = tuple(directory + os.sep for name, directory in (("windows", WINDOWS_PLATFORM_DIR), ("web", WEB_PLATFORM_DIR)) if name != platform)
    return [path for path in cpp_sources(REACT_PLATFORM_DIR) if not path.startswith(others)]


def _platform_cxx_include_dirs(root):
    result = []
    for directory, subdirectories, _ in os.walk(root):
        subdirectories[:] = sorted(name for name in subdirectories if name not in EXCLUDED_DIRECTORY_NAMES)
        if os.path.basename(directory) == "cxx" and os.path.basename(os.path.dirname(directory)) == "platform":
            result.append(directory)
            subdirectories[:] = []
    return result


def include_dirs(platform):
    """Godot platform files first, then each upstream platform/cxx, then the common roots."""
    return (
        [REACT_PLATFORM_DIR]
        + ([WINDOWS_PLATFORM_DIR] if platform == "windows" else [])
        + _platform_cxx_include_dirs(REACT_COMMON_DIR)
        + _platform_cxx_include_dirs(REACT_CXX_PLATFORM_DIR)
        + [
            GENERATED_DIR,
            REACT_COMMON_DIR,
            os.path.join(REACT_COMMON_DIR, "callinvoker"),
            os.path.join(REACT_COMMON_DIR, "runtimeexecutor"),
            os.path.join(REACT_COMMON_DIR, "react", "nativemodule", "core"),
            os.path.join(REACT_COMMON_DIR, "jsiexecutor"),
            os.path.join(REACT_COMMON_DIR, "jsitooling"),
            os.path.join(REACT_COMMON_DIR, "reactperflogger"),
            os.path.join(REACT_COMMON_DIR, "react", "renderer", "imagemanager"),
            os.path.join(REACT_COMMON_DIR, "yoga"),
            REACT_CXX_PLATFORM_DIR,
        ]
        + third_party_include_dirs(platform)
    )


def third_party_include_dirs(platform):
    return ([GLOG_WINDOWS_DIR] if platform == "windows" else []) + [
        os.path.join(THIRDPARTY_DIR, "folly"),
        CONFIGURED_DIR,
        os.path.join(THIRDPARTY_DIR, "fmt", "include"),
        os.path.join(THIRDPARTY_DIR, "fast_float", "include"),
        os.path.join(THIRDPARTY_DIR, "boost"),
        os.path.join(THIRDPARTY_DIR, "nlohmann_json", "include"),
    ]


def hermes_include_dirs():
    """Hermes is built against React Native's JSI, so JSI headers come from ReactCommon."""
    return [os.path.join(HERMES_DIR, path) for path in ("API", "public", "include")] + [os.path.join(REACT_COMMON_DIR, "jsi")]


def third_party_sources(platform):
    replaced = replaced_sources(platform)
    folly = FOLLY_SOURCES + WINDOWS_FOLLY_SOURCES if platform == "windows" else FOLLY_SOURCES
    glog = GLOG_SOURCES + ["windows/port.cc"] if platform == "windows" else GLOG_SOURCES
    return {
        "folly": [os.path.join(THIRDPARTY_DIR, "folly", path) for path in folly if path not in replaced],
        "glog": [os.path.join(THIRDPARTY_DIR, "glog", "src", path) for path in glog],
        "fmt": [os.path.join(THIRDPARTY_DIR, "fmt", path) for path in FMT_SOURCES],
        "double-conversion": [os.path.join(THIRDPARTY_DIR, "double-conversion", "src", path) for path in DOUBLE_CONVERSION_SOURCES],
    }


def _write_if_changed(path, content):
    if os.path.isfile(path):
        with open(path, encoding="utf-8") as existing:
            if existing.read() == content:
                return
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as output:
        output.write(content)


def configure_third_party():
    """Writes the configured headers that upstream's Android build prepares for glog and double-conversion."""
    glog_source = os.path.join(THIRDPARTY_DIR, "glog", "src", "glog")
    for name in sorted(os.listdir(glog_source)):
        with open(os.path.join(glog_source, name), encoding="utf-8") as template:
            content = template.read()
        for token, value in GLOG_TOKENS.items():
            content = content.replace("@" + token + "@", value)
        _write_if_changed(os.path.join(CONFIGURED_DIR, "glog", name.removesuffix(".in")), content)
    with open(os.path.join(REACT_NATIVE_DIR, "ReactAndroid", "src", "main", "jni", "third-party", "glog", "config.h"), encoding="utf-8") as config:
        _write_if_changed(os.path.join(CONFIGURED_DIR, "glog-private", "config.h"), config.read())
    double_conversion_source = os.path.join(THIRDPARTY_DIR, "double-conversion", "src")
    for name in sorted(os.listdir(double_conversion_source)):
        if name.endswith(".h"):
            target = os.path.join(CONFIGURED_DIR, "double-conversion", name)
            if not os.path.isfile(target):
                os.makedirs(os.path.dirname(target), exist_ok=True)
                shutil.copyfile(os.path.join(double_conversion_source, name), target)
