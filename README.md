# React Native bindings for Godot

This repository runs React Native 0.87.1 inside Godot as an external module. It builds
upstream React Native's C++ core (Fabric, the TurboModule system and `ReactHost`) from
pinned submodules and adds a Godot platform: component views over Godot controls,
TurboModules over Godot services, and the `react-native-godot` JavaScript package. Godot is cloned into the ignored `godot/` working directory; the
tracked module remains under `modules/react_native_bindings/`.

The tested Linux path includes independent React surfaces, retained native controls,
images, lists, editing and presentations, a JavaScript thread separate from Godot's main thread, pooled Godot
HTTPRequest, WebSocketPeer and chunked Blob services. The [working game](samples/game-ui/DEMO.md)
keeps enemy and inventory state in GDScript: signals update five RN surfaces directly,
and declared RN commands mutate only their bound Godot target. Network scenarios feed
updates into the same Godot authority.

## Use it in a Godot project

Add React Native to a Godot project, new or existing, with the package and editor from the
rolling Linux prerelease. Node.js 22.13.0 or newer is required:

```sh
cd my-godot-game
npx --yes --package=https://github.com/BomDia12/react_native_godot_bindings/releases/download/baseline-linux-latest/react-native-godot.tgz react-native-godot-init
cd react_native
npx react-native run-godot --editor
```

See [getting started](documentation/getting-started.md) for what this creates and how to
build, run and debug it.

## Demo game

Build and stage the standalone demo under the workspace's `godotProjects` directory:

```sh
python3 -m pip install -r requirements-ci.txt
npm --prefix samples/game-ui ci
GODOT_EDITOR="${GODOT_SOURCE_DIR:-$PWD/godot}/bin/godot.linuxbsd.editor.dev.x86_64.react_native" npm --prefix samples/game-ui run build:godot
python3 scripts/stage_game_demo.py
"${GODOT_SOURCE_DIR:-$PWD/godot}/bin/godot.linuxbsd.editor.dev.x86_64.react_native" --editor --path ../godotProjects/Phase6BGame --import
"${GODOT_SOURCE_DIR:-$PWD/godot}/bin/godot.linuxbsd.editor.dev.x86_64.react_native" --path ../godotProjects/Phase6BGame
```

Play offline with **1/2/3** to damage enemies and **P** to pick up a potion. An optional
HTTP endpoint and explicit Refresh button demonstrate remote inventory/icons. Service
limits use ordinary `react_native/*` Project Settings. Prefer uncontrolled TextInput
`defaultValue` for native editing; controlled `value` with `onChangeText` is retained.
The [platform](documentation/godot-platform.md), [editor](documentation/editor.md),
[extensions](documentation/extensions.md), [interop](documentation/interop.md)
and [compatibility matrices](documentation/compatibility/) describe the tested boundary.

## Build and test

Install Git, Node.js 22.13.0 or newer, Python, SCons, CMake, Ninja, and a C++20 compiler,
then run:

```sh
git clone --recurse-submodules https://github.com/BomDia12/react_native_godot_bindings.git
cd react_native_godot_bindings
scripts/bootstrap.sh
scripts/build_hermes.sh
npm --prefix packages/react-native-godot ci
npm --prefix samples/view-text ci
(cd samples/view-text && npx react-native autolink-godot)
RN_AUTOLINKING=samples/view-text/node_modules/.cache/react-native-godot/autolinking/autolinking.json scripts/build_godot.sh
node packages/react-native-godot/scripts/codegen.cjs
node packages/react-native-godot/scripts/check-overrides.cjs
npm --prefix packages/react-native-godot test
scripts/run_baseline.sh
scripts/run_component_display.sh
scripts/run_visual_regression.sh
scripts/run_staged_game.sh
scripts/run_consumer.sh
```

`bootstrap.sh` creates or verifies the pinned `godot/` checkout, initializes the pinned
React Native, folly, glog, fmt, double-conversion, fast_float and nlohmann/json submodules,
downloads the Boost headers and the pinned ICU source, and installs the AccessKit SDK that the pinned engine's
`misc/scripts/install_accesskit.py` selects, reinstalling it when that version changes. `build_hermes.sh` builds the pinned ICU and
the pinned Hermes submodule against React Native's JSI as static libraries that link into Godot. Without an argument it builds the
`linux-x86_64-debugger` variant that the development editor uses; [third-party provenance](documentation/third-party.md) lists the others. `codegen.cjs` regenerates the committed React Native codegen
output in `modules/react_native_bindings/generated/`. `build_godot.sh` attaches `modules/` through
Godot's `custom_modules` option, and with `RN_AUTOLINKING` the native modules of the
[autolinked](documentation/autolinking.md) libraries too. The samples' smoke tests need
`samples/libraries/react-native-godot-example`, which `samples/view-text` links. `run_baseline.sh` discovers the restricted manifests at
`samples/*/smoke/tests/*/smoke_test.json`, creates fresh Metro bundles, and runs every
declared headless smoke test. Shared manifests with the same package, npm script, and
output use one dependency install and one bundle build. Set `SMOKE_JOBS` to change the
default concurrency of two Godot processes. `run_staged_game.sh` stages the game demo
built by the smoke run into a temporary project outside the repository, imports it, and
checks that all five of its roots mount without diagnostics. `run_consumer.sh` creates a
consumer project with `react-native-godot-init` from `artifacts/react-native-godot.tgz`,
which `package_linux_baseline.sh`, `package_linux_templates.sh` and `package_npm.sh` build
from the release builds, or from the source tree when that file is missing. It runs the
project from a bundle file, from the bundle file after failing to reach Metro, and from
Metro. `GODOT_EDITOR` selects another editor, and `RN_CONSUMER_TEMPLATES` names a templates
`.tpz` that the project is also exported with, debug and release, and run with.
`run_visual_regression.sh` builds the fidelity bundle, imports the game sample, and renders
each `samples/game-ui/smoke/visual/*.tscn` application under Xvfb with software OpenGL,
comparing it with its golden PNG in `smoke/visual/goldens/`. Failing captures are written
to `artifacts/visual/`; `RN_VISUAL_UPDATE=1` rewrites the goldens instead. Like
`run_component_display.sh`, `COMPONENT_DISPLAY_READY=1` runs on the current display
without Xvfb.

Release builds use `scripts/build_godot.sh --release <editor|template_debug|template_release>`,
which builds with `production=yes`. `template_release` needs `scripts/build_hermes.sh linux-x86_64`
first, and `--release template_release --no-module` builds the same template without the module
for the [HUD comparison](documentation/performance/README.md).

`scripts/run_smoke_tests.py [ids…] [--repeat n]` runs some smoke tests, or one test several
times, and `RN_SMOKE_TIMEOUT_SCALE` multiplies every timeout. The projects CI imports set
`editor/import/use_multiple_threads` to false: Godot's threaded reimport fills `ClassDB`'s
default-value cache (`ClassDB::class_get_default_property_value`) from several import threads at
once, which intermittently crashes imports. `scripts/run_cpp_tests.sh` runs the
module unit tests and fails on Godot objects, RIDs or resources leaked at exit.

`scripts/build_godot.sh --sanitizer <asan|tsan>` builds the development editor with Clang
(`clang-$CLANG_VERSION` from `baseline.env` where it is installed) under AddressSanitizer with
UndefinedBehaviorSanitizer, or ThreadSanitizer, after
`scripts/build_hermes.sh linux-x86_64-debugger-asan` or `-tsan`. CI runs the unit tests and the
smoke tests under both on `main`, on the scheduled baseline and on manual runs, not on pull
requests. Godot's suppression files cover the engine, and `scripts/sanitizers/` holds the
module's, which may only name third-party code. UndefinedBehaviorSanitizer and
ThreadSanitizer report without failing the run, as in Godot's CI, and the test scripts fail on
reports that involve the module's own code; AddressSanitizer stops at its first report.

The JavaScript platform is the `react-native-godot` package in `packages/react-native-godot/`.
Samples depend on it through `file:../../packages/react-native-godot` and use it as a
consumer would: the sample's `build:godot` script runs `react-native build-godot`, which
stages its bundle, source map, dependency evidence, and local asset variants under
`samples/view-text/dist/`. `samples/game-ui` has component contracts, which the build
regenerates with the editor in `GODOT_EDITOR`; the smoke and visual scripts set it.
Application resolution prefers `.godot.*`, then `.native.*`, then generic files; the
supported graph does not select Android/iOS platform files.

Use `GODOT_SOURCE_DIR=/path/to/godot` to build against another checkout of the pinned
commit. Extra arguments passed to `build_godot.sh` are forwarded to SCons, for example:

```sh
scripts/build_godot.sh -j8 cpp_compiler_launcher=ccache
```

### GDExtension build

The same sources also build as a GDExtension that runs on the official Godot 4.7.2 editor
and export templates:

```sh
scripts/bootstrap.sh
scripts/build_hermes.sh linux-x86_64-debugger
scripts/build_extension.sh editor
scripts/fetch_godot_release.sh
python3 scripts/install_extension.py path/to/godot-project
```

`bootstrap.sh` checks godot-cpp out into `extension/godot-cpp` at `GODOT_CPP_COMMIT`.
`build_extension.sh <editor|template_debug|template_release> [--android] [--asan]` runs
`extension/SConstruct` with `JOBS` parallel compiles (8 by default) and writes
`extension/bin/libreact_native.<platform>.<target>.<arch>.so`. Like the engine's production
builds, Linux libraries other than `--asan` ones link with link-time optimization (`lto=auto`,
which godot-cpp leaves off on Android). Each link then takes over a minute with 8 jobs, even after
a small change; pass `lto=none` to link faster while developing. The editor and
`template_debug` use the `-debugger` Hermes variant, `template_release` uses `linux-x86_64`,
`--android` builds arm64 with the `ANDROID_NDK_VERSION` NDK from `ANDROID_HOME` and the
`android-arm64` Hermes variants. `--asan` builds the Linux editor or `template_debug` with clang, like
`scripts/build_hermes.sh linux-x86_64-debugger-asan`, under AddressSanitizer and
UndefinedBehaviorSanitizer into `extension/bin/asan/`. That library links the shared sanitizer
runtime of the same clang, so Godot runs with it in `LD_PRELOAD`: the path that
`clang++ -print-file-name=libclang_rt.asan.so` prints, or `libclang_rt.asan-x86_64.so` where
clang keeps the older runtime layout. Extra arguments go to SCons.

The module's sources keep their engine include paths. `extension/engine_headers.py` maps each
engine header they include to the godot-cpp headers that replace it, and the build writes one
shim per entry, with `rn_godot_names.h`, into `extension/build/include/`. An engine header
missing from that table stops the build with its name.

Code uses what the engine and godot-cpp both have, which is the bound API. What has no shared
form is in `modules/react_native_bindings/godot_compat.h`, and for the editor in
`godot_editor_compat.h`, with each build's version in the matching `.cpp`: the engine's `SNAME`,
`SceneStringName`, `CoreStringName`, `GLOBAL_GET`, `RS`, `RSE` and `TS` macros for the
extension, `RN_OVERRIDE`, `RN_BASE_HANDLER` and `RN_BASE_RESULT` for overrides of Godot's
virtuals, `RN_DECLARE` to forward-declare an engine class, and `rn_*` functions that pick the
engine form or the extension form. Members of the engine's enum classes are spelled by their
extension API names (`KEY_ENTER`, `MOUSE_BUTTON_LEFT`), which the module build generates into
`rn_api_enum_names.gen.h` from `core/core_constants.cpp`.

`fetch_godot_release.sh` downloads the official Linux x86_64 editor and export templates,
checks them against the release's published SHA-512 sums, pinned in `baseline.env`, unpacks
them into `artifacts/godot-release/` and prints only the editor's path, so
`GODOT_EDITOR=$(scripts/fetch_godot_release.sh)` captures it. `install_extension.py <project>
[--bin extension/bin]` copies `extension/react_native.gdextension` and the binaries, or those of
`extension/bin/asan` with `--bin extension/bin/asan`, into the project's `addons/react_native/`,
and lists the extension in `.godot/extension_list.cfg` so that a run that doesn't import first
still loads it. `--uninstall` takes it out again, since an editor with the module built in
can't register React Native's classes a second time.

`run_smoke_tests.py`, `run_component_display.sh`, `run_visual_regression.sh`,
`run_staged_game.sh` and `run_consumer.sh` take `--extension <bin dir>`: they run the official
editor (or `GODOT_EDITOR`), install the extension from that directory into each project they
run and take it out of the repository's samples afterwards, and `run_consumer.sh` exports with
the official templates. Smokes whose manifest sets `extension_skip` to a reason are skipped
there.

`run_extension_editor_check.py` checks the editor library in the official editor (or
`GODOT_EDITOR`) on a copy of `samples/game-ui` in `artifacts/extension-editor/`: it imports
the copy, builds its bundle, runs `scripts/extension_editor_check.gd` through the
`editor_smoke` addon, starts and quits the editor, and exports a pack that must hold the
bundle and a segment the preset's non-resource filter names, and no other JavaScript source.
Logs go to `artifacts/extension-editor-logs/`. The editor's own differences are in
[documentation/editor.md](documentation/editor.md#gdextension-editor).

Native libraries reach the extension as prebuilt binaries. `package_extension_sdk.sh` writes
the SDK they build against into `extension/sdk/`. `run_extension_library_check.py` builds the
example library and the libraries in `samples/engine-tests/native/` against it, links the
example library, `rn-provider` and `rn-consumer`, copies in `rn_wrong_abi` and
`rn_missing_entry` past autolinking, and checks in the official editor and in a debug export
that the smokes pass, that the libraries load in dependency order and that React Native
skips the two broken ones; [documentation/autolinking.md](documentation/autolinking.md#gdextension-projects)
describes both. With `--asan`, it builds them with `asan=yes` against the editor library in
`extension/bin/asan/` and checks only the editor, which `GODOT_EDITOR` must then run with
clang's AddressSanitizer runtime preloaded, as the sanitizer workflow does.

Supported versions are defined in `baseline.env` and explained in
`documentation/supported-versions.md`.

## Runtime and surface setup

Build one Metro bundle that registers every application key used by the Godot scene. Set
each `ReactNativeRootView.application_key` to one of those registered keys; `GodotApp` is
the default. All roots share one `ReactNativeHost`, one Hermes runtime and one evaluated
bundle, while each root owns an independent React surface. JavaScript runs on its own
thread; `await ReactNativeHost.evaluate(code)` evaluates code from GDScript.

Calling `reload()` or changing a live root's application key restarts only that surface
and assigns it a new root tag. A React Native file refresh is process-wide: it recreates
the host once, evaluates the shared bundle once, and restarts every live root with a new
tag.

## Developer server

Turn on `react_native/dev_server/enabled` in Project Settings and start Metro in the
JavaScript project:

```sh
npm --prefix samples/view-text run start:godot
```

`start:godot` runs the package's `react-native-godot-start`, which serves the project's
`metro.config.js` with React Native's dev middleware; `npx react-native run-godot` starts it
for you, and so does the Godot editor's **React Native** panel. `react_native/dev_server/host`
and `react_native/dev_server/port` (default `localhost:8081`) locate Metro, and
`react_native/dev_server/entry` (default `index`) names the entry file without its
extension, for example `godot.entry` in `samples/view-text`. The runtime downloads its bundle from Metro and falls back to
`react_native/bundle/path` when Metro can't serve it. Exported games always load the
bundle file.

Saved edits apply through Fast Refresh, unless `react_native/dev_server/fast_refresh` is
off, and errors open LogBox above the game. Press **r**
in Metro, reload from DevTools or call `DevSettings.reload()` to reload every root through
`ReactNativeHost.reload()`. Press **j** in Metro or call `ReactNativeHost.open_debugger()`
to open React Native DevTools.

Successful merges to `main` replace the `baseline-linux-latest` rolling prerelease. It
holds a Linux archive with the self-contained Godot editor executable, the export templates
`react-native-godot-templates.tpz`, a SHA-256 checksum asset for each, and
`react-native-godot.tgz`. The archive and templates are also published as
`react-native-godot-linux-x86_64-<commit>.zip` and `react-native-godot-templates-<commit>.tpz`,
which later prereleases keep, so that the `react-native-godot.tgz` of every commit can still
download its editor and templates. The optimized editor and templates are built on `main`, on
the scheduled baseline run and on manual runs, and a consumer project is exported and run
with them before they are published.

CI restores the SCons, Hermes and pinned-source caches that runs on `main` save. Pull
requests can also restore the caches their own earlier runs saved, and closing a pull
request into `main` deletes them. A scheduled baseline run every three days keeps the
`main` caches from expiring, and the run summary reports how many targets the build
retrieved from the SCons cache.
