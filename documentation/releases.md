# Releases

No version has been released yet, and the npm package isn't on npm. Each merge to `main` that
passes its tests publishes a preview to the
[`baseline-linux-latest`](https://github.com/BomDia12/react_native_godot_bindings/releases/tag/baseline-linux-latest)
prerelease, whose `godot-react-native.tgz` [getting started](getting-started.md#create-a-project)
installs. The prerelease keeps the last five builds, with the commit in each file name. A project
depends on the build it was created with, so once that build expires, a clone needs a
[newer one](#upgrade).

## Versions that work together

One version number names the npm package, the addon and the SDK of a release. Previews share a
version, so the package and the addon also name the commit they were built from, and the commands
refuse a project where either differs. Each version works with one minor version of
React Native and one of Godot:

| React Native for Godot | React Native | Godot |
|---|---|---|
| 0.1 | 0.89 | 4.8 |

`baseline.env` pins what each release builds from and is tested with:

| Component | Version |
|---|---|
| Godot | 4.8, the official release |
| godot-cpp (GDExtension) | 10.0.1-stable, `api_version=4.8` |
| React Native | 0.89.1, with React 19.3.0, Metro 0.88.2 and Community CLI 21.1.2 |
| Hermes | `hermes-v260318099.0.9` |
| folly, glog, fmt, double-conversion, fast_float, nlohmann/json | React Native 0.89.1's pins |
| Boost, ICU | 1.83.0 headers, 78.3 |
| `@react-native-community/slider`, `@react-native-async-storage/async-storage` | 5.2.2, 3.1.1 |
| Node.js | 22.13.0 or newer |
| Toolchain | GCC 13 (C++20), Clang 18 for sanitizers, llvm-mingw 20261215 for Windows, Python 3.12, SCons 4.8.1, CMake 3.28 |

Linux x86_64 is the tested platform. The Windows x86_64 libraries build on Linux and run headless on
GitHub's Windows Server runners. The macOS and iOS libraries build and run on GitHub's Apple silicon
runners and their simulators; no physical Mac or iPhone has run them. The [platform
matrix](compatibility/platforms.md) tracks each platform. Linux release libraries need glibc 2.28
and GCC 8's `libstdc++`, which RHEL 8, Debian 10, Ubuntu 20.04 and newer have. Libraries built with
`scripts/build_extension.sh` need the build machine's.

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
`audio`, `i18n`, `root`, `touch`, `GodotWindow`, `GodotScene`, `GodotProgressBar`, `GodotTextureProgressBar`,
`GodotRichText`, `GodotViewportView`, `GodotVideo`, `fonts`, `values`, `package.json`, `setup`,
`specs/*`, `babel`, `tsconfig.json`.

## Upgrade

1. Install the package, then the addon of the same version for every target the project has:

   ```sh
   npm install godot-react-native@<version> && npx godot-react-native
   ```

   Until versions are on npm, install a preview's package from its URL on the prerelease instead,
   such as `godot-react-native-<version>-candidate.g<commit>.tgz`. The second command then replaces
   the addon with the one built from that commit.
2. When the release names other versions of React Native or React, install those in
   `package.json` and follow React Native's own upgrade notes.
3. When it names another Godot, open the project with that editor. `run-godot --editor` downloads it,
   and `npx react-native install-godot-templates` installs its templates.
4. Install library versions built for the release, then run `npx react-native autolink-godot`.

### From React Native 0.87 and Godot 4.7

- Instead of steps 1 and 2, remove the old package first, because npm refuses to replace it while
  `package-lock.json` holds the React version that it needs:

  ```sh
  npm uninstall godot-react-native
  npm install --save-exact godot-react-native@<version> react@19.3.0 react-native@0.89.1 @react-native-community/cli@21.1.2
  npx godot-react-native
  ```

  A project that lists `metro` or `@react-native/*` packages itself adds `metro@0.88.2` and their
  0.89.1 versions to the second command.
- `npx` keeps the preview it ran first. Before creating a project on a machine that ran an older one,
  delete `~/.npm/_npx` (`%LocalAppData%\npm-cache\_npx` on Windows).
- Set `compatibility_minimum` in a library's `.gdextension` files to 4.8, and build it with the
  release's native library plugin.
- React Native removed TextInput's `blurOnSubmit` (use `submitBehavior`) and
  `unstable_getScrollParent`, and Button and the Touchable components no longer pass
  `hasTVPreferredFocus` on. An entry that imports `react-native/Libraries/Core/InitializeCore`
  should import `react-native/setup-env` instead.
- `itemIndex` in SectionList's `scrollToLocation` now counts from the section's first item instead of
  its header. Subtract one from the values you pass: `-1` is the header.
- A mouse no longer drags a ScrollView on a computer with a touchscreen: Godot 4.8's ScrollContainer
  scrolls with touches, the wheel and trackpads only. With **Emulate Touch From Mouse** on, it still
  does.
- Alt+Enter toggles full screen in Godot 4.8, unless
  `display/window/size/enable_toggle_fullscreen_shortcut` is off.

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

## Release a version

For maintainers. A release publishes the files that `main` already built and tested, without
building them again.

Once, before the first release:

- Create the npm package, since npm only trusts a workflow to publish a package that exists:
  publish a placeholder such as `0.0.0` by hand with `npm publish --access public`.
- In the repository's settings, create the `npm` environment, limit it to `v*` tags and require a
  review.
- In the npm package's settings, add a trusted publisher for GitHub Actions: this repository,
  the workflow `release-tag.yml`, the environment `npm`, and `npm publish` as an allowed action. npm
  drops one that publishes nothing within two days, so add it when the release is ready.

For each version:

1. Merge the version to `main`: `version` in `packages/godot-react-native/package.json` and its
   lock file, and the tables above. Until its tag exists, `main` packages this version instead of a
   preview.
2. Wait for the commit's `Release` run to pass. A run that waits for another is skipped when a later
   merge arrives, so don't merge until it has started. Then download what it packaged, which GitHub
   keeps for 90 days:

   ```sh
   gh run download <run id> --name release-files --dir artifacts/release
   python3 scripts/release_files.py check artifacts/release
   ```

3. Check those files by hand, and note the results with the devices' and systems' versions:
   - create a project on a Windows PC and on Linux, in an empty directory, with
     `npx --package=<release>/godot-react-native-<version>.tgz godot-react-native --package <release>/godot-react-native-<version>.tgz --addon <release> --targets android`,
     then run it, reload it from Metro and export it;
   - run its Android export on an arm64 phone, with the [phone checks](reference.md#checking-a-phone);
   - on the reference machine, run `check-budgets` of the [HUD benchmark](performance/README.md)
     with both protocols.
4. Tag the commit that was checked:

   ```sh
   git tag v<version> <commit> && git push origin v<version>
   ```

   `release-tag.yml` creates the GitHub release from the run's files, creates a project from it, and
   publishes the package to npm once you approve the `npm` environment. It fails before it publishes
   anything when the tag, `package.json` and the files name different versions, or the files have
   expired. Then run all jobs of the commit's `Release` run again, repeat the checks by hand, and run
   the tag's workflow again.
5. Upload `react_native-<version>.zip` from the GitHub release to the Godot Asset Store, whose form
   also asks whether AI was used.
6. Replace the preview's URL in `README.md` and [getting started](getting-started.md#create-a-project)
   with the npm package when this is the first release.
