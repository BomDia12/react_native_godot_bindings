# Autolinking

React Native Godot libraries are npm packages. Their JavaScript installs like any other
dependency, and `react-native autolink-godot` links their Godot side into the project:
native modules into the editor build, or their prebuilt binaries into React Native's
[GDExtension](#gdextension-projects), and addons into `res://addons/`.

```sh
npm install <library>
npx react-native autolink-godot
npx react-native build-godot-editor   # only when a library has a native module
```

## Library layout

```text
react-native-godot-example/
  package.json             codegenConfig: {name: "RNGodotExampleSpec", type: "all", jsSrcsDir: "specs"}
  react-native.config.js   dependency.platforms.godot: {module: "godot/rn_godot_example", binaries: "godot/bin"}
  specs/                   codegen specs, as for other React Native platforms
  src/                     the library's JavaScript API
  godot/rn_godot_example/  a Godot module, with an SConstruct for its prebuilt binaries
  godot/bin/               the binaries ReactNativeLibrary builds
  godot/addons/<name>/     a Godot addon
```

`react-native.config.js` names the Godot parts, relative to the package:

```js
module.exports = {
  dependency: {
    platforms: {
      godot: {module: 'godot/rn_godot_example', binaries: 'godot/bin', addon: 'godot/addons/godot_example'},
    },
  },
};
```

A library has a module, an addon, or both. The repository's
[`samples/libraries/`](../samples/libraries/) has one of each:
`react-native-godot-example` has a native component and a TurboModule, and
`react-native-godot-script-example` registers a GDScript [application
module](interop.md#application-modules).

### Native modules

A native module is a Godot module that depends on `react_native_bindings`. Its directory
name is the module name, which must be unique among the project's libraries; autolinking
rejects two modules with the same name.

```python
# config.py
def can_build(env, platform):
    env.module_add_dependencies("rn_godot_example", ["react_native_bindings"])
    return True


def configure(env):
    pass
```

```python
# SCsub
Import("env")
Import("env_react_native")

env_example = env_react_native.Clone()
env_example.add_source_files(env.modules_sources, "*.cpp")
```

`env_react_native` carries React Native's include paths, defines and flags, and the
codegen output of every linked library. Sources include the bindings' headers as
`react_native_bindings/...`, and their codegen as React Native's own builds lay it out:
`<react/renderer/components/RNGodotExampleSpec/Props.h>` and
`<RNGodotExampleSpec/RNGodotExampleSpecJSI.h>`. `register_types.cpp` adds the library's
components and TurboModules to [`RNExtensionRegistry`](extensions.md#registration) at
`MODULE_INITIALIZATION_LEVEL_SCENE`.

### Addons

An addon is a normal Godot addon with a `plugin.cfg`. A library whose objects JavaScript
reaches registers them from an autoload, which its plugin adds when it is enabled:

```gdscript
@tool
extends EditorPlugin

func _enable_plugin() -> void:
	add_autoload_singleton("ScriptExampleScoreboard", "res://addons/godot_script_example/scoreboard.gd")

func _disable_plugin() -> void:
	remove_autoload_singleton("ScriptExampleScoreboard")
```

Ship the `.uid` files Godot writes beside the addon's scripts, so every project refers to
them by the same UIDs.

## `react-native autolink-godot`

The command reads the libraries the React Native CLI finds in `node_modules`:

- For native modules, it runs codegen for each library that has a `codegenConfig`, into
  `node_modules/.cache/react-native-godot/autolinking/codegen/<library>/`, and writes
  `autolinking.json` there with the module directories, the codegen directories and a hash
  of the bindings commit, the library versions, the module sources and their codegen.
  Module directory names and codegen names must be unique, and codegen names can't be
  `FBReactNativeSpec`, `ReactNativeGodotSpec` or `rncore`, which React Native and the
  bindings use.
- It copies each addon to `res://addons/<directory>` and enables its plugin through the
  Godot editor, as Project Settings does, so `_enable_plugin` runs. When an update changes
  an enabled addon, its plugin is disabled before the copy and enabled after it, so the
  plugin sets itself up again. A removed library's plugin is disabled and its copy
  deleted. `godot-autolinking.lock.json` records the
  copies the command owns: it never replaces an `addons/` directory it didn't create, and
  two libraries can't link addons with the same directory name. Copies keep the `.uid` and
  `.import` files Godot adds to them.
- The plugin of a library that also has a native module may use the module's classes, so
  it is enabled once an editor with the module exists: `build-godot-editor` enables it.

Commit the addon copies, the lock file and `project.godot`. `--check` changes nothing
and exits with an error when the manifest, the codegen, the addon copies, the lock file or
the enabled plugins are out of date, or when native modules are linked and no editor is
built for them. Enabling plugins uses the editor in `--godot` or
`GODOT_EDITOR`, then the one built for the linked modules, then the prebuilt editor. A
[GDExtension project](#gdextension-projects) always names its editor.

## Building the editor

Native modules need an editor compiled with them. `react-native build-godot-editor`
clones the bindings at the commit the installed `react-native-godot` was released from
into `~/.cache/react-native-godot/source/<commit>/`, and runs `bootstrap.sh`,
`build_hermes.sh` and `build_godot.sh` with `RN_AUTOLINKING` set to the project's
`autolinking.json`. It keeps the editor, which needs no other library, in
`~/.cache/react-native-godot/editors/<hash>/`. `--source <checkout>` builds from another
bindings checkout. The command builds Linux editors only, and warnings don't fail it.
Afterwards it links the project again with the new editor, which enables the plugins that
waited for it.

`run-godot`, `build-godot` and the other commands use the editor built for the project's
current hash, and ask for `build-godot-editor` when there is none. Projects without native
modules use the prebuilt editor. Run `autolink-godot`, then `build-godot-editor`, whenever a
native library is added, removed, or updated.

In this repository, `build_godot.sh` reads `RN_AUTOLINKING` the same way:

```sh
(cd samples/view-text && npx react-native autolink-godot)
RN_AUTOLINKING=samples/view-text/node_modules/.cache/react-native-godot/autolinking/autolinking.json scripts/build_godot.sh
```

## Exporting

Exported games run on export templates, which hold the engine and its modules, so a
library's native module reaches an exported game only through templates built with it.
Build `template_debug` and `template_release` from the same bindings checkout, with the
project's `autolinking.json`:

```sh
scripts/build_hermes.sh
scripts/build_hermes.sh linux-x86_64
RN_AUTOLINKING=<path to autolinking.json> scripts/build_godot.sh --release template_debug werror=no
RN_AUTOLINKING=<path to autolinking.json> scripts/build_godot.sh --release template_release werror=no
```

`werror=no` keeps warnings in a library's own sources from failing the build, as it does for
`build-godot-editor`.

Then set `godot/bin/godot.linuxbsd.template_debug.x86_64.react_native` and
`godot/bin/godot.linuxbsd.template_release.x86_64.react_native` as the export preset's
custom templates. An export warns when the project
links native modules and the preset uses the default templates. Libraries without native
modules need nothing more: their addons are ordinary project files.

## GDExtension projects

A project that runs React Native's GDExtension, installed with `scripts/install_extension.py`
into `res://addons/react_native/`, runs on the official editor and export templates. Native
code reaches it as a library's prebuilt binaries, which React Native's extension loads
itself. A library builds them with each React Native for Godot release, against that
release's SDK. The prebuilt editor has React Native compiled in, so the CLI's commands run
such a project only in the official editor that `--godot` or `GODOT_EDITOR` names.

### The SDK

`scripts/package_extension_sdk.sh [dir]` writes the SDK into `extension/sdk/` from the
targets `build_extension.sh` has built, `--asan` ones included. It holds React Native's
headers and the React Native, folly, glog, fmt, double-conversion, boost and JSI headers they
include, which `extension/react_native_sdk.py` lists, the engine header shims, godot-cpp's
headers and SCons tools, the `libreact_native` binaries with each one's ABI id, and
`library.py`. Packaging stops when the headers or build files changed after the build, or
when a `libreact_native` binary isn't the build its ABI record describes, as the ABI ids
would no longer cover what the SDK ships.

### Building a library

The module directory keeps its `config.py` and `SCsub` for engine builds, and adds an
`SConstruct`:

```python
# godot/rn_godot_example/SConstruct
env = SConscript(ARGUMENTS["react_native_sdk"] + "/library.py")
env.ReactNativeLibrary("rn_godot_example", Glob("*.cpp"))
```

```sh
cd godot/rn_godot_example
scons react_native_sdk=<sdk> target=template_debug platform=linux arch=x86_64
```

Build each target the project uses: `editor` for the editor and the games it runs,
`template_debug` and `template_release` for exports. `asan=yes` builds against the SDK's
`--asan` `libreact_native` instead, with the same sanitizers and clang, into
`godot/bin/asan/`. `env` is the environment of React Native's own sources: their include
paths, defines and flags, and godot-cpp's for the target. The godot-cpp options that change
the interface a library compiles against or how it links, `api_version`, `build_profile`,
`use_hot_reload`, `disable_exceptions`, `use_static_cpp` and `symbols_visibility`, keep the
SDK's values, and the build stops when they're given others.
Sources include the same headers as in an engine build; each engine header resolves to a
shim of the godot-cpp headers that replace it. A scene, server or editor header that React
Native's table doesn't map resolves to the godot-cpp header of the class it's named after, so
`scene/3d/camera_3d.h` includes `godot_cpp/classes/camera3d.hpp`; that covers only the named
class, not others the engine header declares. A library that includes any other engine header
passes its own entries, which also apply to the libraries that depend on it, as its headers may
include that engine header:

```python
env.ReactNativeLibrary("rn_my_library", Glob("*.cpp"), engine_headers={
    "scene/resources/3d/primitive_meshes.h": ["godot_cpp/classes/box_mesh.hpp", "godot_cpp/classes/sphere_mesh.hpp"],
})
```

A library's code runs in the official Godot binary, which only exposes the API Godot binds
for extensions and scripts, the one godot-cpp wraps. The engine's internal classes,
functions and unbound methods aren't there, so code that uses them builds for engine builds
only. Code that builds for both writes these with `react_native_bindings/godot_compat.h`, as
React Native's own sources do:

- **Overrides of Godot's virtual methods.** `RN_OVERRIDE(gui_input)` names the engine's
  `gui_input` in an engine build and the scripted `_gui_input` in the extension.
  `RN_BASE_HANDLER` and `RN_BASE_RESULT` call the base method where only the engine build
  needs it.
- **Enum members.** Members of the engine's enum classes are spelled by their extension API
  names, such as `KEY_ENTER` and `MOUSE_BUTTON_LEFT`, which engine builds also accept.
- **Engine macros.** `SNAME`, `SceneStringName`, `CoreStringName`, `GLOBAL_GET`, `RS` and `TS`
  work in both.

A library that uses another library's classes or codegen names its package:

```python
env.ReactNativeLibrary("rn_my_library", Glob("*.cpp"), dependencies=["react-native-godot-example"])
```

`ReactNativeLibrary(name, sources)`:

- runs codegen for the package's `codegenConfig` and compiles its output with the sources.
  Codegen comes from the `react-native-godot` that the package resolves, as a dev dependency
  does, which must be the SDK's version;
- adds the entry points through which React Native calls `initialize_<name>_module()` and
  `uninitialize_<name>_module()`, as an engine build does;
- links against `libreact_native`, with an `$ORIGIN` run path, and never against godot-cpp,
  whose only copy is in `libreact_native`;
- with `dependencies`, the package names of native libraries it uses, compiles against their
  module's headers and their codegen's, as an engine build does, and links against their
  binaries, which must be built first. They resolve from the library's package, as its
  dependencies. Its `config.py` names their modules too, for engine builds;
- writes `godot/bin/lib<name>.<platform>.<target>.<arch>.so` in the package, and its build
  files into `godot/build/`;
- records its `dependencies`, and the engine header entries it and they pass or resolve by
  name, in `godot/bin/<name>.react_native.json`. Autolinking loads libraries in the order
  these files give, and the libraries that depend on this one compile with its entries.
  Publish `godot/bin/`.

`binaries: 'godot/bin'` in `react-native.config.js` names the directory that holds them.

### ABI ids

A library binary only loads into the React Native build it was built against. The SDK's
`react_native_abi.h` defines `RN_ABI_ID`, a hash of the contents of the headers the SDK ships
and of the scripts that pick their shims, defines and flags, the godot-cpp options above,
React Native for Godot's version, `GODOT_CPP_COMMIT`, the compiler and its version, the
platform, target and architecture, and whether the build is `--asan`. The library's
`rn_library_abi()` returns it, behind `RN_ABI_ID=`, and so does a string in
`libreact_native`. `autolink-godot` refuses to link a binary whose id differs from that of
the `libreact_native` it loads into. React Native also skips such a library as it loads,
with an error that names the library and both ids. Rebuild libraries against each release's
SDK.

### Linking

When the project has `addons/react_native/react_native.gdextension`, `autolink-godot` also:

- copies each linked library's binaries into `addons/react_native/bin/`, next to
  `libreact_native`, so they load the same way in the editor, in games run from it and in
  exports. A library needs a binary for each target whose `libreact_native` is installed
  there, built against it: autolinking stops when one is missing or its ABI id differs.
  When `libreact_native` is an `--asan` build, it takes the libraries' `asan/` binaries;
- lists them per feature tag under `[dependencies]` in `react_native.gdextension`, so Godot
  exports them next to `libreact_native`. Other entries there stay;
- writes their names to the `react_native/native_libraries` project setting, in the order
  React Native loads them: each library after the packages its binaries'
  `<name>.react_native.json` names, and otherwise by package name. Autolinking stops when a
  binary has no such file, when it names a package the project doesn't link, or when the
  packages depend on each other in a cycle;
- records the binaries it copied in `godot-autolinking.lock.json`, as it does addons, and
  removes the ones no linked library has anymore.

Native modules then need no editor build: the official editor and export templates load
their binaries. Changing the libraries takes an editor restart, as any GDExtension change
does. `install_extension.py` replaces `react_native.gdextension`, so run `autolink-godot`
after it. `--check` also reports binaries, `[dependencies]` entries, lock file entries or a
setting that are out of date, and the binaries that keep autolinking from linking.

A library uses `libreact_native`'s godot-cpp. When the setting lists libraries, React Native
makes all of its exported symbols global for the process before it opens them, so each
library binds godot-cpp's inline statics, such as the construction info `memnew` passes to a
class's constructor, to React Native's copy rather than its own. GCC merges those statics
across libraries without this, but clang, which AddressSanitizer and Android builds use,
doesn't. React Native's exports, godot-cpp, Hermes, JSI, folly and the rest, then come first
for every library opened later without `RTLD_DEEPBIND`, which Godot uses for GDExtensions on
Linux but not on Android. A GDExtension built with godot-cpp's default hidden symbols keeps
binding to its own. If React Native can't make its symbols global, it reports why and loads
none of the libraries. No Android run loads a library yet, so this is verified on Linux only.

In this repository, `scripts/run_extension_library_check.py` packages the SDK, checks that
the build refuses the pinned godot-cpp options and codegen from another `react-native-godot`,
and builds the example library and the libraries in `samples/engine-tests/native/` against
it. It links the example library, `rn-provider` and `rn-consumer`, which derives from
`rn-provider`'s class, reads its codegen and includes a header for which `rn-provider` maps
an engine header, into a copy of `samples/view-text`. It copies in `rn_wrong_abi`, built with
another ABI id, and `rn_missing_entry`, which lacks an entry point, past autolinking's
checks. Then it runs the smokes that use the example library in the official editor and in a
debug export, and checks that React Native skips `rn_wrong_abi` and `rn_missing_entry` with
errors naming them and loads `rn-provider` before `rn-consumer` at every level.
