# React Native bindings for Godot

React Native 0.89.1 inside Godot. Upstream React Native's C++ core (Fabric, TurboModules and
`ReactHost`) and Hermes build from pinned submodules, and a Godot platform adds component
views over Godot controls, TurboModules over Godot services and the `godot-react-native`
JavaScript package. It ships as a GDExtension for the official Godot binaries. React Native for
Godot is [MIT licensed](LICENSE); the software it ships is listed in
[THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).

## Use it in a Godot project

Add React Native to a Godot project, new or existing, with the package and addon from the
rolling prerelease. Node.js 22.13.0 or newer is required:

```sh
cd my-godot-game
npx --yes --package="https://github.com/BomDia12/react_native_godot_bindings/releases/download/baseline-linux-latest/godot-react-native.tgz?$RANDOM" godot-react-native
cd react_native
npx react-native run-godot --editor
```

The address of the latest build never changes, and npx reuses what it downloaded from an address
before, so the random number makes it download again. Bash and zsh fill in `$RANDOM`; write
`$(Get-Random)` in PowerShell, `%RANDOM%` in the Command Prompt, and any new number elsewhere.

- [Getting started](documentation/getting-started.md): what this creates, and how to build,
  run, export and debug.
- [Reference](documentation/reference.md): roots, input, frames, interop, contracts,
  components, services, native libraries and settings.
- [Native libraries](documentation/native-libraries.md): linking one, and building it for each target.
- [Releases](documentation/releases.md): versions that work together, release policy and upgrading.
- [Limitations](documentation/limitations.md): what doesn't work in Godot.
- [Compatibility matrices](documentation/compatibility/): what React Native supports here,
  with test evidence.
- [Performance](documentation/performance/README.md): the HUD benchmark against GDScript.

## Demo game

The [game sample](samples/game-ui/DEMO.md) keeps enemy and inventory state in GDScript and
shows it in five React roots. [Build the editor library](#build-and-test), then stage the sample
as a standalone project:

```sh
python3 -m pip install -r requirements-ci.txt
npm --prefix samples/game-ui ci
GODOT=$(scripts/fetch_godot_release.sh)
GODOT_EDITOR=$GODOT npm --prefix samples/game-ui run build:godot
python3 scripts/stage_game_demo.py --destination ../godotProjects/GameDemo
node scripts/install_extension.cjs ../godotProjects/GameDemo
"$GODOT" --editor --path ../godotProjects/GameDemo --import
"$GODOT" --path ../godotProjects/GameDemo
```

Press **1**/**2**/**3** to damage enemies and **P** to pick up a potion.

## Build and test

Install Git, Node.js 22.13.0 or newer, Python, SCons, CMake, Ninja and a C++20 compiler:

```sh
git clone --recurse-submodules https://github.com/BomDia12/react_native_godot_bindings.git
cd react_native_godot_bindings
scripts/bootstrap.sh
scripts/build_hermes.sh
scripts/build_extension.sh editor
scripts/fetch_godot_release.sh
node scripts/install_extension.cjs path/to/godot-project
```

The tests also need the packages of the npm package and of each test project:

```sh
for project in packages/godot-react-native tests/view-text tests/game-ui tests/conformance tests/ecosystem; do
  npm --prefix "$project" ci
done
```

| Script | Does |
|---|---|
| `bootstrap.sh` | Checks out the pinned godot-cpp, the submodules, Boost headers and ICU source |
| `build_hermes.sh [variant]` | Builds ICU and Hermes as static libraries. `linux-x86_64-debugger` (default) serves the editor and `template_debug`, `linux-x86_64` serves `template_release`, `android-<arm64\|x86_64>[-debugger]` cross-compile, `macos-universal[-debugger]`, `ios-arm64[-debugger]` and `ios-simulator[-debugger]` build on a Mac, and `linux-x86_64-debugger-asan` serves `--asan` builds |
| `build_extension.sh <target>` | Builds React Native's library for the editor or a template, see [building the libraries](#building-the-libraries) |
| `fetch_godot_release.sh` | Downloads and checks the official editor and templates, and prints the editor's path |
| `install_extension.cjs <project> [--bin <dir>] [--uninstall]` | Installs the addon with the built libraries into `addons/react_native/` |
| `run_smoke_tests.py [ids…] [--repeat n]` | Headless smoke tests from `tests/*/smoke/tests/*/smoke_test.json` |
| `run_baseline.sh` | `verify_provenance.py`, then every smoke test |
| `run_component_display.sh`, `run_visual_regression.sh` | Display tests and golden images under Xvfb; `RN_VISUAL_UPDATE=1` rewrites goldens |
| `run_accessibility_check.py` | What a screen reader reads from a running game |
| `run_extension_editor_check.py` | The editor integration |
| `run_extension_library_check.py` | Builds native libraries against the SDK (`package_extension_sdk.sh`) and checks they load |
| `run_android_check.py [game\|consumer\|libraries\|phone…]` | Exports games with the official Android templates and runs them on the device `adb` finds. `--export-only <arm64\|x86_64>` only builds the APKs and checks what they hold, and `--release <directory>` checks a consumer project with a packaged release. See [Android](documentation/reference.md#android) |
| `run_ios_check.py [game\|consumer\|libraries…]` | Exports games with the official iOS templates, builds them for a device without signing, and runs them on a simulator. `--release <directory>` checks a consumer project with a packaged release. See [iOS](documentation/reference.md#ios) |
| `run_staged_game.sh` | The staged demo |
| `run_consumer.sh [--published] [release dir]` | A project made by `godot-react-native` from `artifacts/release/`, edited, run and exported, on the host. `--published` downloads the addon from the package's release instead |
| `release_files.py check <release dir>` | A packaged release has every target's archives, each with its libraries, version, `LICENSE` and notices |
| `check_format.sh` | clang-format for the C++ sources |
| `verify_provenance.py` | Pins, unmodified sources, the fetched Godot release and an up-to-date `THIRD_PARTY_NOTICES.txt` |

The test scripts run the official editor, or the one `GODOT_EDITOR` names, with the libraries in
`extension/bin/`.

`node packages/godot-react-native/scripts/codegen.cjs` regenerates the committed codegen
output in `extension/react_native_bindings/generated/`, and `npm --prefix
packages/godot-react-native test` runs the package's tests. The package's TypeScript in `src/` compiles
to `lib/`, which Metro reads and npm publishes, whenever npm installs the package or a project
that links it. After an edit, run `npm --prefix packages/godot-react-native run prepare`. `SMOKE_JOBS` sets smoke
concurrency and `RN_SMOKE_TIMEOUT_SCALE` scales timeouts.

To update a pinned dependency, change its submodule or archive pin together with
`baseline.env`, rebuild Hermes from an empty `extension/react_native_bindings/engines/build/`,
and rerun `scripts/third_party_notices.py`. A React Native update also needs the derived
overrides re-derived when `node packages/godot-react-native/scripts/check-overrides.cjs`
fails.

### Building the libraries

- `build_extension.sh <editor|template_debug|template_release> [--android-<arm64|x86_64>|--windows|--macos|--ios-arm64|--ios-simulator] [--asan]`
  writes `extension/bin/libreact_native.<platform>.<target>.<arch>.<so|dll>` with `JOBS`
  compiles (8 by default). Other arguments go to SCons. Android builds need `ANDROID_HOME` and
  its pinned NDK. Linux builds use link-time optimization; pass `lto=none` to link faster while
  developing. `--asan` libraries need clang's ASan runtime in `LD_PRELOAD`.
- `--windows` cross-compiles on Linux with the llvm-mingw toolchain that
  `fetch_llvm_mingw.sh` downloads. Build Hermes first with
  `build_hermes.sh windows-x86_64-debugger`, or `windows-x86_64` for `template_release`,
  after `linux-x86_64-debugger`, whose compilers they use. The build also puts the C++
  runtime DLLs the library loads into `extension/bin`.
- `--macos`, `--ios-arm64` and `--ios-simulator` build on a Mac with Xcode, and Bash 4 or newer
  and GNU's coreutils and sed first in `PATH`, for example from Homebrew. macOS libraries hold
  both architectures, signed ad hoc. The iOS options each write one slice of
  `extension/bin/libreact_native.ios.<target>.xcframework`; the simulator's is x86_64, as in
  Godot's templates. Build Hermes first with `build_hermes.sh macos-universal-debugger`, whose compilers
  the iOS variants use, then with the variant named like the option, without `-debugger` for
  `template_release`.

### Release packages

```sh
scripts/bootstrap.sh
scripts/build_portable_linux.sh
scripts/package_addon.py
scripts/package_npm.sh
scripts/run_consumer.sh
```

- `build_portable_linux.sh [scons args]` builds ICU, Hermes, godot-cpp and the three Linux
  libraries in the manylinux 2.28 container with Docker, and fails when a library needs a newer
  glibc or libstdc++ (`check_portability.py`). Run it in a checkout without host builds. `JOBS`
  limits its cores, `SCONS_CACHE` names a cache inside the checkout, and `BUILD_HERMES=false` keeps
  the Hermes it built before.
- `package_addon.py [--version <version>]` writes `artifacts/release/` from the libraries in
  `extension/bin/`: `react_native-<version>-<target>.zip` per target, `react_native-<version>.zip`
  with every target, `react_native-sdk-<version>-<target>.zip` and `SHA512-SUMS.txt`.
- `package_npm.sh [version] [release url]` adds `godot-react-native-<version>.tgz`, whose
  `godot-platform.json` names the official Godot release and the addon archives at the release
  URL, by default this repository's release `v<version>`. A version other than `package.json`'s
  is a preview, whose projects depend on the package at the release URL instead of npm's.

The C++ sources are in `extension/react_native_bindings/` and use godot-cpp. `rn_godot.h` makes the Godot
names they use global, and `godot_compat.h` and `godot_editor_compat.h` hold what godot-cpp lacks.

## Releases and CI

Pull requests build and test Linux. Merges to `main`, the scheduled run and manual runs also
rehearse the HUD comparison, run the sanitizers, and call
[`_release-files.yml`](.github/workflows/_release-files.yml): it builds and tests each target's
libraries, packages them once as the `release-files` artifact, and creates, runs and exports a
consumer project from those files on Linux, Windows, macOS, an Android emulator
and an iOS simulator.

| Workflow | Runs on | Publishes |
|---|---|---|
| [`linux-baseline.yml`](.github/workflows/linux-baseline.yml) | Pull requests, every three days, and by hand on any branch | Nothing |
| [`release.yml`](.github/workflows/release.yml) | Merges to `main` | The commit's files, then, once a project created from them works, `godot-react-native.tgz` of the rolling prerelease |
| [`release-tag.yml`](.github/workflows/release-tag.yml) | `v*` tags | The GitHub release and the npm package, from the files `release.yml` packaged for the commit |

`scripts/release_files.py` chooses the version, checks the packaged files and names the builds that
expire. [Releases](documentation/releases.md#release-a-version) has the maintainer's checklist.
