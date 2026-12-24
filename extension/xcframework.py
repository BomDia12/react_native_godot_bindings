"""Where libraries are built, which for iOS is inside an xcframework."""
import os
import plistlib

# The folder of an xcframework's slice for a device, and for the simulator, by the end of the
# suffix that godot-cpp gives their builds. Godot's simulator templates only have x86_64 code.
IOS_SLICES = {".arm64": "ios-arm64", ".x86_64.simulator": "ios-x86_64-simulator"}


def library_path(env, directory, name):
    if env["platform"] != "ios":
        return os.path.join(directory, "lib%s%s%s" % (name, env["suffix"], env["SHLIBSUFFIX"]))
    target = ".ios." + env["target"]
    return _binary(os.path.join(directory, "lib%s%s.xcframework" % (name, target)), IOS_SLICES[env["suffix"].removeprefix(target)])


def _binary(xcframework, slice_name):
    name = os.path.basename(xcframework).removesuffix(".xcframework")
    return os.path.join(xcframework, slice_name, name + ".framework", name)


def built_slices(xcframework):
    """The binaries an xcframework holds, by the suffix of their builds."""
    target = "." + ".".join(os.path.basename(xcframework).split(".")[1:3])
    binaries = {target + suffix: _binary(xcframework, slice_name) for suffix, slice_name in IOS_SLICES.items()}
    return {suffix: binary for suffix, binary in binaries.items() if os.path.isfile(binary)}


def library_names(env, directory):
    """The names of the libraries in directory that are built for env's platform and target."""
    suffix = library_path(env, "", "").split(os.sep)[0].removeprefix("lib")
    files = sorted(os.listdir(directory)) if os.path.isdir(directory) else []
    names = [file[len("lib") : -len(suffix)] for file in files if file.startswith("lib") and file.endswith(suffix)]
    return [name for name in names if os.path.isfile(library_path(env, directory, name))]


def _write_plist(path, values):
    with open(path, "wb") as file:
        plistlib.dump(values, file)


def write_info(target, source, env):
    """Describes the framework that holds source, and the slices its xcframework has so far."""
    binary = str(source[0])
    framework, name = os.path.split(binary)
    xcframework = os.path.dirname(os.path.dirname(framework))
    _write_plist(
        str(target[0]),
        {
            "CFBundleExecutable": name,
            # An identifier takes no underscores.
            "CFBundleIdentifier": "org.godotreactnative." + name.replace("_", "-"),
            "CFBundleInfoDictionaryVersion": "6.0",
            "CFBundleName": name,
            "CFBundlePackageType": "FMWK",
            "CFBundleShortVersionString": "1.0",
            "CFBundleVersion": "1",
            "MinimumOSVersion": env["ios_min_version"],
        },
    )
    libraries = []
    for suffix, built in built_slices(xcframework).items():
        library = {
            "BinaryPath": "%s.framework/%s" % (name, name),
            "LibraryIdentifier": os.path.relpath(built, xcframework).split(os.sep)[0],
            "LibraryPath": name + ".framework",
            "SupportedArchitectures": [suffix.split(".")[3]],
            "SupportedPlatform": "ios",
        }
        if suffix.endswith(".simulator"):
            library["SupportedPlatformVariant"] = "simulator"
        libraries.append(library)
    _write_plist(os.path.join(xcframework, "Info.plist"), {"AvailableLibraries": libraries, "CFBundlePackageType": "XFWK", "XCFrameworkFormatVersion": "1.0"})


def add_info(env, library):
    """Adds the step that describes a library's framework, and returns what to build."""
    if env["platform"] != "ios":
        return library
    info = env.Command(os.path.join(os.path.dirname(str(library[0])), "Info.plist"), library, env.Action(write_info, "Describing the framework of $SOURCE"))
    env.AlwaysBuild(info)
    env.NoCache(info)
    return library + info
