# React Native throws, and the native libraries that React Native loads link
# against this library's C++ runtime and godot-cpp symbols.
api_version = "4.7"
disable_exceptions = "no"
use_static_cpp = "no"
symbols_visibility = "visible"
# The oldest macOS with arm64, which Godot's export templates support too.
macos_deployment_target = "11.0"
# The oldest iOS that Godot's exports run on.
ios_min_version = "15.0"
