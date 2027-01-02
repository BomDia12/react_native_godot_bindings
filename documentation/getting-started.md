# Getting started

React Native for Godot is a GDExtension addon for the official Godot 4.8 editor and export
templates, and the `godot-react-native` npm package. A project needs no compiler. Linux x86_64
and Node.js 22.13.0 or newer are required; other targets are listed in the
[platform matrix](compatibility/platforms.md).

## Create a project

From a Godot project directory, or an empty directory for a new project:

```sh
npx --yes --package="https://github.com/BomDia12/react_native_godot_bindings/releases/download/baseline-linux-latest/godot-react-native.tgz?$RANDOM" godot-react-native
```

The address of the latest build never changes, and npx reuses what it downloaded from an address
before, so the random number makes it download again. Bash and zsh fill in `$RANDOM`; write
`$(Get-Random)` in PowerShell, `%RANDOM%` in the Command Prompt, and any new number elsewhere.

This is a preview of `main`, until a version is on npm; [releases](releases.md) describes how long
previews last. The command works on the Godot project that contains the current directory, or
creates one there, and:

1. creates `project.godot` when the directory has none;
2. writes the JavaScript project from the template, refusing to overwrite existing files, with
   `godot-react-native` as a dependency;
3. runs `npm install` and writes `node_modules/.gdignore`;
4. adds the `[react_native]` settings that the project doesn't set yet;
5. adds `Main.tscn`, a full-window `ReactNativeRootView` showing the `App` component, when
   the project has no main scene;
6. installs the addon of the same version and build into `addons/react_native/`;
7. downloads the official Godot editor once to `~/.cache/godot-react-native/`
   (`%LOCALAPPDATA%\godot-react-native` on Windows).

If it is interrupted, or `npm install` fails, run it again: it continues where it stopped.

| Option | Meaning |
|---|---|
| `--path <directory>` | Godot project directory |
| `--root <folder>` | The JavaScript project's folder, `react_native` by default |
| `--godot <editor>` | An editor to use instead of downloading one |
| `--targets android,ios` | Addon targets to install beside the host's |
| `--package <tgz>`, `--addon <directory>` | A local npm package, and a directory of addon archives, to install instead of the released ones |

```text
res://
  project.godot
  Main.tscn
  addons/react_native/   react_native.gdextension, bin/, LICENSE, THIRD_PARTY_NOTICES.txt
  react_native/
    package.json  index.js  register.js  App.tsx  tsconfig.json  metro.config.js  babel.config.js
    godot/           TypeScript generated from component contracts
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

### Targets and updates

In a project that has React Native, `npx godot-react-native` run from `react_native/` installs
what is missing: the host's addon after a clone that left `addons/react_native/` out, or other
targets. [Releases](releases.md#upgrade) describes how to update.

```sh
npx godot-react-native --targets android   # add a target
```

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
Install Godot's official export templates once per machine, unless the Godot editor already
did, then export as usual from **Project > Export** or with `--export-debug` and
`--export-release`:

```sh
npx react-native install-godot-templates
```

An exported game is an executable, its `.pck` and React Native's library, which carries
about 11 MB of Unicode data on Linux for comparing strings and changing their case in every
language. Numbers and dates in the player's language
[need a package](limitations.md#intl). The
[editor](reference.md#editor) section describes the inspector, the **React Native** panel,
debugging and exports.

Release builds, including the editor's export builds, compile the bundle and its segments to
Hermes bytecode with the `hermes-compiler` that `react-native` installs, as upstream release
builds do. The bundle keeps its path. `build-godot --bytecode false` keeps JavaScript, and
development bundles always stay JavaScript for Metro and Fast Refresh. A build whose
JavaScript didn't change reuses the bytecode it compiled before, from
`node_modules/.cache/godot-react-native/hermes`. `HERMESC` points the build at another
`hermesc`, which must emit the bytecode version of the Hermes the addon links.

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

React Native Godot libraries install with npm. [Native libraries](native-libraries.md) describes
how to link their Godot side and how to write one. [Limitations](limitations.md) lists what
doesn't work in Godot.
