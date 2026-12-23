# Getting started

React Native for Godot runs on a Godot editor built with React Native inside. The rolling
Linux prerelease ships that editor and the `godot-react-native` package, so a project needs no
compiler. Linux x86_64 and Node.js 22.13.0 or newer are required. To use the official Godot
editor instead, build the [GDExtension](../README.md#gdextension-build) and install it into
the project; the [reference](reference.md#module-and-gdextension-builds) lists the
differences.

## Create a project

From a Godot project directory, or an empty directory for a new project:

```sh
npx --yes --package=https://github.com/BomDia12/react_native_godot_bindings/releases/download/baseline-linux-latest/godot-react-native.tgz godot-react-native
```

`godot-react-native` accepts `--path <godot project>`, `--root <folder>` for the
JavaScript project (default `react_native`) and `--godot <editor>`. It:

1. creates `project.godot` when the directory has none;
2. writes the JavaScript project from the template, refusing to overwrite existing files;
3. copies the package into `react_native/vendor/` and depends on it from there, so the
   lockfile and the editor download stay valid when the prerelease is replaced;
4. runs `npm install` and writes `node_modules/.gdignore`;
5. adds the `[react_native]` settings that the project doesn't set yet;
6. adds `Main.tscn`, a full-window `ReactNativeRootView` showing the `App` component, when
   the project has no main scene;
7. downloads the matching editor once to `~/.cache/godot-react-native/`.

```text
res://
  project.godot
  Main.tscn
  react_native/
    package.json  index.js  register.js  App.tsx  tsconfig.json  metro.config.js  babel.config.js
    godot/           TypeScript generated from component contracts
    vendor/godot-react-native-<version>.tgz
    dist/            bundle, source map and assets, after a build
    node_modules/
```

```ini
[react_native]
project/root="res://react_native/"
bundle/path="res://react_native/dist/index.bundle.js"
dev_server/enabled=true
dev_server/entry="index"
```

`register.js` registers components with `GodotAppRegistry.registerComponent`, and
`index.js` imports it. Neither needs a setup import: the package's Metro configuration runs
`godot-react-native/setup` first. `index.js` then imports `godot/registry`, which registers
the components that have [component contracts](reference.md#component-contracts): typed
properties and events that Godot sets and receives on the root. It registers last, so a
contract for a key that `register.js` also registers, such as `App`, keeps its contract.

## Run

From `react_native/`:

```sh
npx react-native run-godot --editor  # open the Godot editor
npx react-native run-godot           # run the game
npx react-native build-godot         # build dist/index.bundle.js and its assets
npm run typecheck                    # tsc --noEmit
```

While `react_native/dev_server/enabled` is on, `run-godot` starts Metro unless it is already
running, and the game loads its bundle from Metro with Fast Refresh, LogBox and React Native
DevTools. Press **r** in Metro to reload and **j** to open DevTools. `run-godot --no-packager`
builds the bundle file and runs the game from it instead. Arguments after `--` go to Godot,
for example `npx react-native run-godot -- --headless`.

Exported games load `react_native/bundle/path`, which the editor builds when it exports; one
exported with `--export-debug` tries Metro first while `dev_server/enabled` is on. For Android,
see the [reference](reference.md#android).
Install the Linux export templates that include this module once per machine, then export as
usual from **Project > Export** or with `--export-debug` and `--export-release`:

```sh
npx react-native install-godot-templates
```

An exported game is one executable and its `.pck`, and needs only the system C library. It
carries about 33 MB of Unicode data for JavaScript's internationalization support. The
[editor](reference.md#editor) section describes the inspector, the **React Native** panel,
debugging and exports.

Release builds, including the editor's export builds, compile the bundle and its segments to
Hermes bytecode with the `hermes-compiler` that `react-native` installs, as upstream release
builds do. The bundle keeps its path. `build-godot --bytecode false` keeps JavaScript, and
development bundles always stay JavaScript for Metro and Fast Refresh. A build whose
JavaScript didn't change reuses the bytecode it compiled before, from
`node_modules/.cache/godot-react-native/hermes`. `HERMESC` points the build at another
`hermesc`, which must emit the bytecode version of the Hermes the templates link.

### Symbolicating errors from exported games

Exports carry no source map. Each build writes one beside the bundle and each segment, which
maps bytecode back to your sources. Keep the build output folder of each release, then
rewrite the stack frames in a game's log:

```sh
npx react-native symbolicate-godot game.log --dir <build output folder>
```

Without `--dir`, the folder of `react_native/bundle/path` is used. Errors that a game the
editor runs sends to the **React Native** debugger tab are symbolicated the same way.

Add a `ReactNativeRootView` anywhere in a scene and set its `application_key` to a
registered component. All roots share one runtime. The [reference](reference.md) describes
[roots](reference.md#roots), [frames and threads](reference.md#frames-and-threads) and how
roots talk to GDScript through [interop](reference.md#interop).

## Libraries

React Native Godot libraries install with npm. Link their Godot side afterwards:

```sh
npm install <library>
npx react-native autolink-godot
npx react-native build-godot-editor   # only for libraries with native modules
```

[Native libraries](reference.md#native-libraries) describes what the commands change and how
to write a library.
