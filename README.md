# React Native bindings for Godot

React Native 0.87.1 inside Godot. Upstream React Native's C++ core (Fabric, TurboModules and
`ReactHost`) and Hermes build from pinned submodules, and a Godot platform adds component
views over Godot controls, TurboModules over Godot services and the `godot-react-native`
JavaScript package. It ships as a GDExtension for the official Godot binaries, and also builds
as a Godot engine module. React Native for Godot is [MIT licensed](LICENSE); the software it ships is
listed in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).

## Use it in a Godot project

Add React Native to a Godot project, new or existing, with the package and addon from the
rolling prerelease. Node.js 22.13.0 or newer is required:

```sh
cd my-godot-game
npx --yes --package=https://github.com/BomDia12/react_native_godot_bindings/releases/download/baseline-linux-latest/godot-react-native.tgz godot-react-native
cd react_native
npx react-native run-godot --editor
```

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
shows it in five React roots. Stage it as a standalone project:

```sh
python3 -m pip install -r requirements-ci.txt
npm --prefix samples/game-ui ci
GODOT="${GODOT_SOURCE_DIR:-$PWD/godot}/bin/godot.linuxbsd.editor.dev.x86_64.react_native"
GODOT_EDITOR=$GODOT npm --prefix samples/game-ui run build:godot
python3 scripts/stage_game_demo.py --destination ../godotProjects/GameDemo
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
npm --prefix packages/godot-react-native ci
npm --prefix tests/view-text ci
(cd tests/view-text && npx react-native autolink-godot)
RN_AUTOLINKING=tests/view-text/node_modules/.cache/godot-react-native/autolinking/autolinking.json scripts/build_godot.sh
```

| Script | Does |
|---|---|
| `bootstrap.sh` | Checks out the pinned Godot (`godot/`, or `GODOT_SOURCE_DIR`) and godot-cpp, the submodules, Boost headers, ICU source and the AccessKit SDK |
| `build_hermes.sh [variant]` | Builds ICU and Hermes as static libraries. `linux-x86_64-debugger` (default) serves the editor and `template_debug`, `linux-x86_64` serves `template_release`, `android-<arm64\|x86_64>[-debugger]` cross-compile, and `-asan`/`-tsan` variants serve sanitizer builds |
| `build_godot.sh [scons args]` | Builds the development editor with the module through `custom_modules`, plus the native modules `RN_AUTOLINKING` names |
| `build_godot.sh --release <editor\|template_debug\|template_release>` | Optimized builds; `--no-module` builds a template without React Native |
| `build_godot.sh --sanitizer <asan\|tsan>` | A Clang editor under AddressSanitizer with UBSan, or ThreadSanitizer |
| `run_cpp_tests.sh` | The module's unit tests, failing on leaked objects, RIDs or resources |
| `run_smoke_tests.py [ids…] [--repeat n]` | Headless smoke tests from `tests/*/smoke/tests/*/smoke_test.json` |
| `run_baseline.sh` | Every smoke test, with fresh bundles |
| `run_component_display.sh`, `run_visual_regression.sh` | Display tests and golden images under Xvfb; `RN_VISUAL_UPDATE=1` rewrites goldens |
| `run_staged_game.sh`, `run_consumer.sh` | The staged demo, and a project made by `godot-react-native` from `artifacts/release/`, edited, run and exported |
| `check_format.sh` | clang-format for the C++ sources |
| `verify_provenance.py` | Pins, unmodified sources and an up-to-date `THIRD_PARTY_NOTICES.txt` |

`node packages/godot-react-native/scripts/codegen.cjs` regenerates the committed codegen
output in `modules/react_native_bindings/generated/`, and `npm --prefix
packages/godot-react-native test` runs the package's tests. The package's TypeScript in `src/` compiles
to `lib/`, which Metro reads and npm publishes, whenever npm installs the package or a project
that links it. After an edit, run `npm --prefix packages/godot-react-native run prepare`. `SMOKE_JOBS` sets smoke
concurrency and `RN_SMOKE_TIMEOUT_SCALE` scales timeouts. Extra `build_godot.sh` arguments go
to SCons, such as `-j8 cpp_compiler_launcher=ccache`.

To update a pinned dependency, change its submodule or archive pin together with
`baseline.env`, rebuild Hermes from an empty `modules/react_native_bindings/engines/build/`,
and rerun `scripts/third_party_notices.py`. A React Native update also needs the derived
overrides re-derived when `node packages/godot-react-native/scripts/check-overrides.cjs`
fails.

### GDExtension build

```sh
scripts/bootstrap.sh
scripts/build_hermes.sh linux-x86_64-debugger
scripts/build_extension.sh editor
scripts/fetch_godot_release.sh
node scripts/install_extension.cjs path/to/godot-project
```

- `build_extension.sh <editor|template_debug|template_release> [--android-<arm64|x86_64>|--windows] [--asan]`
  writes `extension/bin/libreact_native.<platform>.<target>.<arch>.<so|dll>` with `JOBS`
  compiles (8 by default). Android builds need `ANDROID_HOME` and its pinned NDK. Linux builds
  use link-time optimization; pass `lto=none` to link faster while developing. `--asan`
  libraries need clang's ASan runtime in `LD_PRELOAD`.
- `--windows` cross-compiles on Linux with the llvm-mingw toolchain that
  `fetch_llvm_mingw.sh` downloads. Build Hermes first with
  `build_hermes.sh windows-x86_64-debugger`, or `windows-x86_64` for `template_release`,
  after `linux-x86_64-debugger`, whose compilers they use. The build also puts the C++
  runtime DLLs the library loads into `extension/bin`.
- `fetch_godot_release.sh` downloads and checks the official editor and templates, and prints
  the editor's path.
- `install_extension.cjs <project> [--bin <dir>] [--uninstall]` installs the addon into
  `addons/react_native/`.
- The test scripts take `--extension <bin dir>` to run the official editor with the addon.
  `run_extension_editor_check.py` checks the editor integration, and
  `run_extension_library_check.py` builds native libraries against the SDK
  (`package_extension_sdk.sh`) and checks they load.
- `run_android_check.py [game|consumer|libraries|phone…]` exports games with the official Android
  templates and runs them on the device `adb` finds. `--export-only <arm64|x86_64>` only builds
  the APKs and checks what they hold. See [Android](documentation/reference.md#android).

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
  limits its cores.
- `package_addon.py [--version <version>]` writes `artifacts/release/` from the libraries in
  `extension/bin/`: `react_native-<version>-<target>.zip` per target, `react_native-<version>.zip`
  with every target, `react_native-sdk-<version>-<target>.zip` and `SHA512-SUMS.txt`.
- `package_npm.sh [version] [release url]` adds `godot-react-native-<version>.tgz`, whose
  `godot-platform.json` names the official Godot release and the addon archives at the release
  URL, by default this repository's release `v<version>`. A version other than `package.json`'s
  is a preview, whose projects depend on the package at the release URL instead of npm's.

The sources keep their engine include paths: `extension/engine_headers.py` maps each engine
header to the godot-cpp headers that replace it, and `godot_compat.h` and
`godot_editor_compat.h` hold what differs between the builds.

## Releases and CI

Pull requests build and test Linux. Each merge to `main` replaces the `baseline-linux-latest`
prerelease: the Linux editor, the export templates (`godot-react-native-templates.tpz`) and
`godot-react-native.tgz`, with checksums. Each commit's editor and templates also stay as
`godot-react-native-linux-x86_64-<commit>.zip` and `godot-react-native-templates-<commit>.tpz`,
so every package version can still download its own. Sanitizer runs happen on `main`, on the
scheduled run and on manual runs.
