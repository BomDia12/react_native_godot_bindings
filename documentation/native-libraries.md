# Native libraries

A library adds native views and modules to React Native for Godot without rebuilding it or Godot. It
is an npm package with a Godot part: C++ that ships as binaries, a Godot addon, or both.

## Link a library

```sh
npm install <library>
npx react-native autolink-godot
```

```text
godot-react-native-example/
  package.json             codegenConfig: {name: "RNGodotExampleSpec", type: "all", jsSrcsDir: "specs"}
  react-native.config.js   dependency.platforms.godot: {module, binaries, addon}
  specs/                   codegen specs
  src/                     JavaScript API
  godot/rn_godot_example/  C++ sources and SConstruct
  godot/bin/               the binaries, one per platform, target and architecture
  godot/addons/<name>/     Godot addon
```

[`samples/libraries/`](../samples/libraries/) has a native library and a GDScript-only one.

`autolink-godot` copies addons to `res://addons/` and enables their plugins, copies the binaries
into `addons/react_native/bin/`, lists them in `react_native.gdextension` and writes the
`native_libraries` load order. `godot-autolinking.lock.json` records what it owns; commit it
with the addons and `project.godot`. `--check` reports anything out of date.

Changing libraries takes an editor restart. Updating the addon keeps the linked libraries, but
their binaries need a rebuild for the new version, so run `autolink-godot` after it.

## Write native code

A native library follows React Native's pattern: a codegen spec plus a C++ component view or
TurboModule.

- **Component views** derive from `RNComponentView`, own one Control and apply props, state,
  layout and events on the main thread. Override `get_child_container()`,
  `handle_command()`, `get_focus_control()`, `owns_activation()` or `has_native_minimum()`
  as needed, and call `rn_hide_inside_grouped_view(this)` last in the control's accessibility
  update.
- **TurboModules** derive from the generated `Native…CxxSpec` and get an
  `RNHostModuleContext`. Methods run on the JS thread; reach Godot with
  `main_thread->run_sync` or settle an `RNJSPromise` from the main thread. Never touch nodes
  from the JS thread.
- **Registration** happens at `MODULE_INITIALIZATION_LEVEL_SCENE`:

```cpp
void initialize_rn_godot_example_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	ClassDB::register_internal_class<RNExampleMeterControl>();
	RNExtensionRegistry::add_component(concreteComponentDescriptorProvider<RNExampleMeterComponentDescriptor>(), [](const ShadowView &p_view) {
		return std::make_unique<RNExampleMeterComponentView>(p_view.tag);
	});
	RNExtensionRegistry::add_turbo_module(std::string(RNExampleSceneModule::kModuleName), [](const std::shared_ptr<CallInvoker> &p_invoker, const RNHostModuleContext &p_host) {
		return std::make_shared<RNExampleSceneModule>(p_invoker, p_host);
	});
}
```

A TurboModule registered under a built-in name replaces it; a name another library already
registered keeps the first.

- **Engine headers.** Sources keep their engine includes; each maps to godot-cpp headers.
  Scene, server and editor headers named after a class map to that class's header
  (`scene/3d/camera_3d.h` to `godot_cpp/classes/camera3d.hpp`). Pass others with
  `engine_headers={"scene/resources/3d/primitive_meshes.h": ["godot_cpp/classes/box_mesh.hpp"]}`.
- **API.** Library code runs in the official binary, so it uses the API Godot binds.
  `react_native_bindings/godot_compat.h` has what that API spells differently:
  `RN_OVERRIDE(gui_input)` for virtual overrides, `RN_BASE_HANDLER`/`RN_BASE_RESULT` for base
  calls, enum members by their extension names (`KEY_ENTER`), and the `SNAME`,
  `SceneStringName`, `GLOBAL_GET`, `RS` and `TS` macros.

## Build it for each target

A library builds against a release's SDK, the `react_native-sdk-<version>-<target>.zip` that
`scripts/package_addon.py` writes beside the addon, with an `SConstruct`:

```python
env = SConscript(ARGUMENTS["react_native_sdk"] + "/library.py")
env.ReactNativeLibrary("rn_godot_example", Glob("*.cpp"))
```

```sh
scons react_native_sdk=<sdk> target=template_debug platform=linux arch=x86_64
```

`ReactNativeLibrary` runs codegen with the `godot-react-native` of the SDK's version that the library
installs, adds the entry points React Native calls, links against `libreact_native` (which holds
the only godot-cpp) and writes `godot/bin/lib<name>.<platform>.<target>.<arch>.<so|dll|dylib>` with a
`<name>.react_native.json` record. Publish both. `dependencies=["<package>"]` builds against another
library and loads after it.

Each target has a build image, whose versions `baseline.env` pins:

| Target | Build image | `scons` arguments | `target` |
|---|---|---|---|
| Linux x86_64 | `manylinux_2_28` with GCC 13, as `scripts/build_portable_linux.sh` sets up, for games that run on every system the addon does. A library built elsewhere needs the build machine's glibc and `libstdc++` | `platform=linux arch=x86_64` | `editor`, `template_debug`, `template_release` |
| Windows x86_64 | Linux with the llvm-mingw toolchain that `scripts/fetch_llvm_mingw.sh` downloads | `platform=windows arch=x86_64 use_mingw=yes use_llvm=yes mingw_prefix=<toolchain>` | `editor`, `template_debug`, `template_release` |
| Android arm64 and x86_64 | Linux with the Android NDK, and `ANDROID_HOME` set | `platform=android arch=<arm64\|x86_64> ndk_version=<ANDROID_NDK_VERSION>` | `template_debug`, `template_release` |
| macOS, universal | A Mac with Xcode | `platform=macos arch=universal` | `editor`, `template_debug`, `template_release` |
| iOS devices, arm64 | A Mac with Xcode | `platform=ios arch=arm64` | `template_debug`, `template_release` |
| iOS simulator, x86_64 | A Mac with Xcode | `platform=ios arch=x86_64 ios_simulator=yes` | `template_debug`, `template_release` |

A Windows library gets an import library too, `<library>.dll.a`, that only libraries depending on
it need. The two iOS builds write the slices of one
`godot/bin/lib<name>.ios.<target>.xcframework`, and autolinking accepts it when it has the slices
of the addon's.

## The ABI lock

React Native's C++ API has no stable binary interface, so a binary loads only into the
`libreact_native` it was built against. The build stamps both with an ABI id, a hash of the SDK's
headers, build scripts and the options that change the interface. `autolink-godot` refuses a
library with another id, and React Native skips it at startup with an error naming both ids.

Rebuild and publish a library for each release of React Native for Godot, and name that version
in its `peerDependencies`.
