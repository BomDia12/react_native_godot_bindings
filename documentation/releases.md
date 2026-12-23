# Releases

No version has been released yet. Each merge to `main` replaces the `baseline-linux-latest`
prerelease, which [getting started](getting-started.md#create-a-project) installs from, and the npm
package isn't on npm.

## Versions that work together

One version number names the npm package, the addon and the SDK of a release, and the commands
refuse a project where the package and the addon differ. Each version works with one minor version of
React Native and one of Godot:

| React Native for Godot | React Native | Godot |
|---|---|---|
| 0.1 | 0.87 | 4.7 |

`baseline.env` pins what each release builds from and is tested with:

| Component | Version |
|---|---|
| Godot | 4.7.2, commit `ed1daf0bf001b61586d9930840f2f1394092c079`, unmodified |
| godot-cpp (GDExtension) | 10.0.0-stable, `api_version=4.7` |
| React Native | 0.87.1, with React 19.2.3, Metro 0.87.2 and Community CLI 20.2.0 |
| Hermes | `hermes-v250829098.0.17` |
| folly, glog, fmt, double-conversion, fast_float, nlohmann/json | React Native 0.87.1's pins |
| Boost, ICU | 1.83.0 headers, 78.3 |
| `@react-native-community/slider`, `@react-native-async-storage/async-storage` | 5.2.2, 3.1.1 |
| Node.js | 22.13.0 or newer |
| Toolchain | GCC 13 (C++20), Clang 18 for sanitizers, llvm-mingw 20261215 for Windows, Python 3.12, SCons 4.8.1, CMake 3.28 |

Linux x86_64 is the tested platform. The Windows x86_64 libraries build on Linux and have only
run under Wine; the [platform matrix](compatibility/platforms.md) tracks each platform. Linux
release libraries need glibc 2.28 and GCC 8's `libstdc++`, which RHEL 8, Debian 10, Ubuntu
20.04 and newer have. Libraries built with `scripts/build_extension.sh` need the build
machine's.

## Release policy

- One version line is supported: the latest release. Fixes don't go to older ones.
- An upgrade of React Native is a minor release.
- From 1.0, a change that breaks a contract below is a major release.
- Native libraries need a [rebuild for each release](native-libraries.md#the-abi-lock).

| Contract | What it covers |
|---|---|
| Package exports | The paths below, with their values and types |
| Commands | `godot-react-native`, `godot-react-native-start` and the [`react-native` commands](reference.md#commands) with their options, and the fields of `godot-platform.json`, which name the downloads of a release |
| [Component contracts](reference.md#component-contracts) | The `.tres` resources and the TypeScript generated from them |
| Codegen output | The names and layout of the C++ that a library's specs generate |
| `react-native.config.js` | `module`, `binaries` and `addon` under `platforms.godot` |
| [`ReactNativeLibrary`](native-libraries.md#build-it-for-each-target) | Its arguments, the entry points it calls, and the names of the files it writes |
| [Project settings](reference.md#project-settings) | The names, types and defaults under `react_native/` |

Package exports: `godot-react-native`, which only has types, and, under `godot-react-native/`,
`metro`, `resolver`, `assets`, `app-registry`, `contracts`, `scene`, `messages`, `modules`, `input`,
`audio`, `i18n`, `root`, `GodotWindow`, `GodotScene`, `GodotProgressBar`, `GodotTextureProgressBar`,
`GodotRichText`, `GodotViewportView`, `GodotVideo`, `fonts`, `values`, `package.json`, `setup`,
`specs/*`, `babel`, `tsconfig.json`.

## Upgrade

1. Install the package, then the addon of the same version for every target the project has:

   ```sh
   npm install godot-react-native@<version> && npx godot-react-native
   ```

   Until versions are on npm, install the package from its URL instead.
2. When the release names other versions of React Native or React, install those in
   `package.json` and follow React Native's own upgrade notes.
3. When it names another Godot, open the project with that editor. `run-godot --editor` downloads it,
   and `npx react-native install-godot-templates` installs its templates.
4. Install library versions built for the release, then run `npx react-native autolink-godot`.

## Move from the custom editor

Earlier prereleases ran in a Godot editor with React Native built in, from a package named
`react-native-godot`. To move such a project to the official editor:

1. In the JavaScript project, run `npm uninstall react-native-godot`, delete `vendor/`, and install
   `godot-react-native` from the URL in
   [getting started](getting-started.md#create-a-project).
2. Replace `react-native-godot` with `godot-react-native` in imports, `package.json`'s scripts,
   `metro.config.js`, `babel.config.js` and `tsconfig.json`.
3. Run `npx godot-react-native`, which installs the addon and the official editor. Scenes, project
   settings and component contracts stay as they are.
4. Clear the custom templates in the export presets, and run
   `npx react-native install-godot-templates`.
5. Install library versions that ship binaries, and run `npx react-native autolink-godot`.
6. If the game reads its own `.js` or `.ts` files, name them in the presets' non-resource
   filter, since the official editor exports only the bundle and its segments.
