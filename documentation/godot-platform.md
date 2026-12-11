# Godot JavaScript platform

The tested platform target is `godot` on the Linux editor/headless build. The JavaScript
platform ships as the `react-native-godot` package in `packages/react-native-godot/`.
Applications depend on it and use its Metro config:

```js
module.exports = require('react-native-godot/metro').createGodotMetroConfig(__dirname);
```

Its Babel preset is `react-native-godot/babel` and its TypeScript base configuration is
`react-native-godot/tsconfig.json`. Bundles run React Native's own `InitializeCore` and then
`react-native-godot/setup` before the main module, so entries need no preamble.
`react-native-godot/setup` installs Godot asset resolution through
`resolveAssetSource.setCustomSourceTransformer`.

The JavaScript project lives in `react_native/project/root` (default `res://react_native/`),
the folder that holds its `package.json`. The samples set it to `res://`. The editor writes
`node_modules/.gdignore` there, so Godot neither imports nor exports installed packages,
while the project's own sources stay visible to the editor.

The package is a React Native Community CLI platform. From the JavaScript project:

```sh
npx react-native build-godot [--entry <file>] [--out <bundle>] [--dev] [--minify]
npx react-native run-godot [--no-packager] [--editor] [--godot <editor>] [-- <Godot arguments>]
```

`build-godot` defaults to `react_native/dev_server/entry` and `react_native/bundle/path`. It
invokes Metro once with `platform: "godot"`, writes a source map and sorted dependency list,
rejects selected `.android.*` and `.ios.*` modules, stages assets, and replaces the bundle's
directory only after validation succeeds. Other bundles in that directory are kept.

`run-godot` uses Metro when `react_native/dev_server/enabled` is on, starting it unless one
answers on the configured host and port, and stops it again with the game. Otherwise, or
with `--no-packager`, it builds the bundle file and passes `--react-native-no-dev-server`,
which makes the runtime load that file even in a project that enables the developer
server. It imports the project once when `.godot/` is missing. The editor is `--godot`,
then `GODOT_EDITOR`, then the prebuilt editor of the installed package version, downloaded
once to `${XDG_CACHE_HOME:-~/.cache}/react-native-godot/<commit>/`.

## Resolution and React Native overrides

Metro uses its normal per-extension order: `.godot`, then `.native`, then the generic
file. This applies independently to `.js`, `.jsx`, `.ts`, and `.tsx`. Unmapped imports
delegate once to Metro's normal Godot resolver; there is no Android or iOS retry.

For a file inside the installed `react-native/Libraries/<path>` or
`react-native/src/private/<path>`, the resolver uses the package's file at the same path
with a `.godot.js` extension when that file exists; file presence is the only rule. A
React Native import that only has Android and iOS files resolves to the Godot file
directly. A same-named application file outside React Native is never
remapped. Bare imports made by the package resolve from the application, so the bundle
always contains one React Native installation.

The `Libraries/` files are of three kinds:

- Platform files implement modules that React Native splits by platform: Platform,
  Image, RCTAlertManager, BaseViewConfig, RCTNetworking, PlatformColorValueTypes,
  BackHandler, legacySendAccessibilityEvent, the DrawerLayoutAndroid and
  ToastAndroid fallbacks, and the React DevTools settings manager.
- Derived overrides are whole-file copies of generic upstream files with a Godot branch:
  Alert, TextInput, TextInputState and Modal. `overrides.json` records the SHA-256 of
  each base file, and `scripts/check-overrides.cjs` fails when the installed React Native
  differs. Re-derive the copy from the new source when that happens.

`Platform.OS` is `godot`. `Platform.select()` checks `godot`, then `native`, then
`default` by property presence, so an explicitly present `undefined` is preserved.
`Platform.constants` comes from the native `PlatformConstants` module and contains:

- `reactNativeVersion`, pinned to 0.87.1;
- `Version` and `godotVersion`, the running Godot semantic version;
- `hostOS` and the debug-build `isTesting` flag;
- `assetScale`, the startup screen scale or `1` in headless mode.

`isTV` and `isVision` are false. These constants are startup values, not live viewport
metrics. TypeScript declarations ship with the package: `godot.d.ts` holds the shared Godot
types and the `react-native` prop augmentations, and `types/` declares each subpath export.
`npm test` type-checks them from a consumer fixture.

## Threads and surfaces

`ReactNativeHost` is an engine singleton that runs one upstream `ReactHost`. JavaScript,
React rendering, layout and text measurement run on its JS thread. Godot nodes and
scene-owned resources are touched only on the main thread, which drains a task queue
from `SceneTree.process_frame`, and again once every node has processed (see
[interop](interop.md#threads-and-synchronous-calls)). Fabric hands JavaScript the
events and native state updates queued since its last event beat. The host beats at the start
of each physics step, at the end of its `process_frame` work, and once every node has
processed, so input that Godot routes while the game processes reaches JavaScript before that
frame draws instead of a frame later.

When V-Sync that waits for the display (`enabled` or `adaptive`, on a window that can draw) or
`Engine.max_fps` paces the loop, a frame also waits, once every node has processed, for the
React work it started: JavaScript's handlers, renders and timers, and the mounts they post.
Meanwhile it answers synchronous calls and applies mounts as they arrive, and it draws once
JavaScript is idle or a deadline passes. A change the game makes in `_process` or
`_physics_process`, or a press it routes then, therefore shows in the frame that made it. That
includes contract writes and a root's resizes and moves: the host hands what changed in its
roots to React before it waits. A change made from a timer, a tween or a deferred call shows a
frame later. `react_native/rendering/max_frame_wait` (default 0.5, from 0 to 0.9) caps the wait
at that share of the frame period, counted from the frame's start, and 0 turns it off. A frame
starts at the first of its input events, physics steps and process step: Godot routes buffered
input right before the frame, or before each physics step with agile event flushing, so the
JavaScript an input event wakes, such as an `onAction` handler, is the frame's own work. Only
the root window's input counts: a frame whose input goes to a native subwindow, or arrives
while the root shows an exclusive native child, starts at its first physics or process step.
The deadline also leaves the frame the longest render time of its last 8 frames,
measured on the root viewport and the SubViewports registered with `register_viewport`,
so a game whose renders grow waits less. Godot reads those times back a few frames late, and
SubViewports the game doesn't register aren't counted. With a separate rendering thread, no
render time is left. The deadline also leaves the longest time of the last 8 frames from the
drain to the render, plus 1 ms. That is what Godot runs between them: the redraws, resizes and
container sorts that mounting queued, and the game's timers, tweens and deferred calls. When
`max_fps` paces the loop, which sleeps to a fixed beat, a frame that draws late leaves the next
one short, so the wait also stops at a limit it learns: the third-longest of the last 32 times
the frame's own React work took to finish, plus 0.5 ms, never past the deadline and only once
three are known. Only work that began after the frame started counts, and a wait that stops at
the limit still learns how long its work took. Work slower than most recent work, such as a
rare click in a UI that mostly updates on its own, therefore shows a frame later until it has
been seen three times in the last 32, and so does a handler that makes its synchronous call
only after the wait stopped. When V-Sync sets the period, the frame waits up to the deadline,
as the display paces it. JavaScript that stays busy past the deadline draws a frame late, and
with V-Sync off and no `max_fps`, frames don't wait at all. Whether the window can draw and the
refresh rate are display readings, which follow window, focus and pause changes at once and any
other change within a second (see [Application services](#application-services)).
`get_service_stats()` reports the render time the deadline leaves as `frame_render_usec`, the
time from the drain to the render it leaves as `frame_after_drain_usec`, the last frame's
budget as `frame_wait_budget_usec`, and the third-longest recent time as `frame_answer_usec`.

Apart from that bounded wait, the main thread waits on the JS thread only when the game quits,
for up to 10 s; a runtime still blocked in native code is then reported and left running.
The host shuts down when the scene tree's root leaves the tree as the game quits,
while every node still exists and before Godot frees TextServer's fonts, so text the JS
thread lays out during shutdown leaves nothing behind. A synchronous TurboModule call that needs Godot blocks the JS thread until its
main-thread task finishes; while the host shuts down, such calls fail with `E_CANCELLED`.
A main-thread task that throws is reported as an error and skipped. JS timers use the
steady clock and pause only while the runtime is suspended (see
[Roots in a scene](#roots-in-a-scene)). Interval ticks that come due while JavaScript is
busy are skipped, not queued: an interval waits for its tick to run before it comes due again.

A reload or bundle refresh starts the new runtime at once, and the old runtime is torn
down off the main thread. From that point on, it cannot reach Godot: its queued Godot work
is discarded, its errors are ignored and its synchronous calls fail with `E_CANCELLED`.
It stops its surfaces one at a time and lets React finish unmounting. JavaScript that
keeps it busy for more than 1 s is interrupted.

Animations with `useNativeDriver: true` run in upstream's C++ native Animated driver.
While one is active, the driver steps once per Godot frame on the main thread and applies
its values straight to the Godot controls, so a busy JS thread doesn't stall it. React
Native then commits the final values back to the shadow tree, so later renders keep
them. Native `Animated.event` handlers, such as the one behind ScrollView sticky headers,
read native scroll events on the main thread. Animated layout props, such as `width` or
`top`, go through a Fabric commit and a layout pass on the JS thread.

`ReactNativeHost.evaluate(code)` returns a signal that completes with the converted
result, for example `var value = await ReactNativeHost.evaluate("1 + 1")`.
`get_last_error()` reports the latest JavaScript error and `get_service_stats()`
reports native HTTP, WebSocket and Blob usage, how many display frames reached
JavaScript's `requestAnimationFrame`, and the counts and timings that
[performance](performance/README.md) describes.

### Performance, profiling and memory

React Native registers Godot Performance monitors under `react_native/`, which the
editor's Monitors tab shows and `Performance.get_custom_monitor` reads: commit, layout and
mount time of the last frame, main-thread time, synchronous-call waits, the frame wait, the JavaScript
heap, garbage collections, decodes in flight and cached fonts. Builds with Godot's
`profiler=tracy` or `profiler=perfetto` show React Native's main-thread work as zones.

These `ReactNativeHost` methods also work in exported games:

| Method | Effect |
|---|---|
| `start_js_profiler(frequency_hz = 1000.0)` | Starts Hermes' sampling profiler |
| `stop_js_profiler(path)` | Writes a `.cpuprofile` that Chrome DevTools opens, and returns a signal that completes with an error, empty on success |
| `write_heap_snapshot(path)` | Writes a Chrome heap snapshot the same way |
| `collect_garbage()` | Runs a full garbage collection |
| `notify_memory_pressure()` | Does what a system memory warning does |

A memory warning, which Godot sends on iOS as `NOTIFICATION_OS_MEMORY_WARNING`, sends
`AppState`'s `memoryWarning` event, drops cached images that nothing shows, empties the
font cache and collects garbage. Godot sends none on Android, so a game there can call
`notify_memory_pressure()` itself.

Text builds its font variations on the thread that first needs them, keyed by the whole
pixels of letter spacing they apply, and keeps the 256 most recently used. The
`react_native/text/max_font_variations` setting changes that limit.

Images decode on Godot's worker pool. At most
`react_native/images/max_concurrent_decodes` decode at once, and the rest wait in order
until one finishes and its memory fits; a decode that can't fit even alone fails with
`E_LIMIT`. Imported textures load through Godot's threaded resource loads. Local images
therefore load asynchronously, as remote ones do.

Upstream C++ logs through glog. The host routes it into Godot's output: errors print as
Godot errors, and info and warnings only show with `--verbose`. glog writes no files.
Dev builds (`dev_build=yes`) include upstream's LeakChecker: upstream compiles it under
`REACT_NATIVE_DEBUG`, which follows `!NDEBUG`, and Godot and godot-cpp define `NDEBUG` in
every build but a dev build. The extension's libraries are not dev builds, so they leave it
out, as the module's non-dev builds do. It checks a stopped surface for live components
when the next surface stops, so stopping several surfaces at once would report components
whose React cleanup is still pending. Runtime teardown and roots that leave the
tree together therefore stop their surfaces one at a time, each after React has finished
with the previous one. Before a root's surface stops, events and state updates its
controls sent while leaving the tree are flushed, so they cannot keep its components
alive when the game quits. React DevTools, which development bundles install, tracks host
components by their public instance, which Fabric creates on first use, and would keep a
component whose public instance appeared after it was mounted, and with it its whole
surface. `react-native-godot/setup` creates the public instances before DevTools sees each
commit, so stopped surfaces are released in development too.

Each `ReactNativeRootView` runs one surface. Surface ids, which React Native calls root
tags, are allocated as `1, 11, 21, …` and never reused. A root starts its surface when it
enters the tree and stops it when it leaves; `reload()` and `application_key` changes
start a new surface. Root size, layout direction, the pixel scale of the root's viewport and
the `react_native/text/font_scale` setting become the surface's layout constraints. A
root's `reload()`, `application_key` and `initial_properties` changes restart only that
surface, on the current runtime.

A hard reload replaces the runtime and restarts every live root. It comes only from
`ReactNativeHost.reload()`, from a bundle change signalled by `ReactNativeFileSingleton`,
from JavaScript's `DevSettings.reload()`, which only `__DEV__` bundles call through, or
from the developer server's reload requests. Each
runtime runs one bundle. `force_refresh()` always reloads, even when the file is
unchanged, and so does a new `set_monitored_file()` path. Only the editor process watches
the bundle file for changes; a running game or an exported build doesn't. A bundle that is
missing when roots start leaves them empty, and the bundle-change signal that makes it
available starts the runtime and every waiting root.

### Why an engine module

The bindings are a Godot engine module. `build_godot.sh` attaches them through SCons'
`custom_modules` option, so they build into the unmodified pinned engine without patching
it. A module compiles against the engine's own headers, so it subclasses scene classes with
access to engine internals: shaping and drawing through `TextServer`, and the `StyleBox`
and `Theme` internals that `rn_theme_metrics.h` reads. Upstream React Native's C++ and Hermes link into
the same binary, which ships as one executable per target.

The cost is that a game needs an editor and export templates built with the module for each
platform. Linux has both; other platforms are pending in the
[platform matrix](compatibility/platforms.md). A GDExtension would run on
official Godot binaries, but only through the API that ClassDB exposes, and it would need a
shared library of its own for every target.

## Roots in a scene

A `ReactNativeRootView` is an ordinary `Control`, and works in containers, under themed
controls, in `SubViewport`s and in other windows.

- **Content size.** `fit_content` (`None`, `Width`, `Height`, `Both`) is Godot's counterpart
  of `RCTRootViewSizeFlexibility`. React lays the fitted axes out without a bound, and the
  root reports the laid-out size as its minimum size, so `BoxContainer`s and
  `ScrollContainer`s size it like a `Label`.
- **Scale and position.** Text and images rasterize at the pixels per unit of the root's
  viewport: the window's stretch in `canvas_items` mode, 1 in `viewport` mode, and a
  `SubViewport`'s own stretch. `measureInWindow` reports positions in the root's window,
  through any `SubViewportContainer`s. DPI changes and viewport resizes lay the surface out
  again.
- **Themes.** Each root measures and draws text, TextInput and Switch with the theme it
  inherits from its parents: the `RichTextLabel` font and color, and the `LineEdit`,
  `TextEdit`, `CheckButton` and `ProgressBar` metrics. React's default `fontSize` of 14
  still applies, as on other platforms.
- **Initial properties.** `initial_properties` is a Dictionary passed to the component as
  its initial props, converted like other Godot values. A property holding a value that
  can't be converted, such as an Object, an integer beyond `Number.MAX_SAFE_INTEGER` or a
  key that isn't a string, is reported as an error and left out.
- **Touches across roots.** Roots share one application, as on other platforms:
  `TouchEvent.touches` lists the contacts held in every root, `numberActiveTouches` counts
  them, and only the application's first contact is the primary pointer. A root whose surface
  stops cancels its own contacts and leaves the others'. React Native has one responder per
  application and negotiates it from the views' common ancestor, which views in different
  roots lack, so a touch in one root can't take the responder from a view in another, and,
  because Fabric sends numeric touch targets that upstream's end check can't match to the
  held responder, any touch end releases it.
- **Editor preview.** With `editor_preview` off, the editor doesn't run the root and draws
  its application key instead. Running games ignore it.
- **Scripts.** A root's script can use `_unhandled_input`, `_unhandled_key_input`,
  `_shortcut_input` and the `gui_input` signal, which also sees the presses React takes, in
  both builds. In the GDExtension, Godot calls a script's `_input`, `_gui_input`,
  `_get_minimum_size` or `_get_configuration_warnings` instead of the root's own. A script's
  `_input` stops the root's viewport sending React keys, back presses and, after the first
  event, pointer input, and the game then gets either all or none of the presses over the
  root. A script's `_gui_input` lets presses React claims reach the game's `_unhandled_input`
  (see [Pointer input and the game](#pointer-input-and-the-game)). A script's
  `_get_minimum_size` replaces the size `fit_content` sets, and a `@tool` script's warnings
  replace the root's. In the engine module, the root's `_input` and `_gui_input` run after the
  script's unless the script marks the event handled, the root's warnings follow the
  script's, and the script's `_get_minimum_size` is ignored. Size a root with
  `custom_minimum_size`, and read every event in the `_input` of a node after the root in the
  scene tree.

### Pointer input and the game

A root shares Godot's input with the game around it. A pointer button, wheel, touch or drag
event that React claims for a target view, meaning any view but the root after `box-none` and
`box-only` resolve, doesn't reach the game's `_unhandled_input`. The same event over a root's
empty area, a `box-none` view or a `pointerEvents="none"` subtree does. Mouse motion always
reaches the game, so game cursors and hover keep working. Pointer moves reach JavaScript only
over views whose path listens to pointer moves, or to the over, out, enter and leave events
that upstream's pointer event processor derives from those moves, as on other platforms.

The root accepts a claimed event in its own `gui_input`, which Godot calls after the event
has bubbled through every React and native control with `MOUSE_FILTER_PASS`. A native
control that handles the event itself, such as a ScrollContainer scrolling, a Slider or a
LineEdit, accepts it first. Accepting earlier, in the handler of the views' `gui_input`
signals, would starve those controls, because Godot emits a control's `gui_input` signal
before calling its `gui_input()` and stops once the event is handled.

`pointerEvents` resolves in Godot, as React Native leaves hit testing to the platform. A
`box-none` view's control ignores the mouse, so Godot picks its children or whatever is behind
it, and a press inside a `box-only` view goes to that view instead of its children.

### State and pausing

`useGodotRootState()` from `react-native-godot/root` returns the calling root's
`{visible, processing, focused}`: whether it is visible in the tree, whether it can
process, and whether its window has focus. It updates on visibility, pause and process
mode changes and on window focus. `getRootState(rootTag)` and
`onRootStateChanged(rootTag, callback)` read it outside components.

While no root can process, because the tree is paused or their process mode disables
them, the runtime is suspended. JS timers keep their remaining delay and resume with it.
`requestAnimationFrame` callbacks wait, because no frame ticks while suspended, and run on the
first frame after resuming. Native-driver animations stop and resume where they
were. LayoutAnimation and JS-driven `Animated` timing read upstream's own clocks, so an
animation that spans a pause ends at its wall-clock position on resume. JavaScript still
runs: `ReactNativeHost.evaluate()`, scene bindings, network responses and other Godot events
keep reaching it. A root with `PROCESS_MODE_ALWAYS`, such as LogBox's, keeps the runtime
running. The editor never pauses.

### Godot scenes in React

`react-native-godot/GodotScene` shows a `PackedScene` in React layout:

```js
<GodotScene nativeID="minimap" source="res://ui/minimap.tscn" style={{width: 200, height: 200}}
  onLoad={() => {}} onError={event => console.warn(event.nativeEvent.message)} />
```

The scene loads on a resource-loader thread. A `Control` scene fills the component. Other
scenes, such as `Node2D` or `Node3D` ones, render through a stretched `SubViewport`, with a
world of their own for 3D. A `Control` scene shares its root's world, as it would anywhere
in a Godot scene, so 3D content belongs in a scene whose root isn't a `Control`. A new
`source` frees the previous instance. Once an instance is
added, the root emits `scene_loaded(native_id, instance)`, and
`root.get_native_node(native_id)` returns it later; for other views `get_native_node`
returns the view's control. The scene's controls receive Godot input directly. Pointer
input they don't handle reaches React as on a View, and keys typed into them don't. A
`ReactNativeRootView` inside the scene is an ordinary nested root on the same runtime.

### Gamepads and focus

Gamepads drive React views through Godot's `ui_*` actions and focus. Godot's directional
actions move focus between focusable views. `ui_accept` from a non-keyboard device presses
the focused view, as Enter does, unless the view's Godot control handles presses itself.
Godot binds no gamepad button to `ui_accept` or `ui_cancel` by default, so games add them
in the Input Map, as Godot's own controls need them too.

Upstream's TV props `nextFocusUp`, `nextFocusDown`, `nextFocusLeft`, `nextFocusRight` and
`nextFocusForward` take the React tag of a view (`findNodeHandle`) and become the focused
view's focus neighbors and `focus_next`, resolved again after every mount. A view whose
`hasTVPreferredFocus` turns true takes focus.

`BackHandler` listeners receive `ui_cancel` presses made while focus is in a React view,
and Godot's back requests, such as Android's back button. `ui_cancel` is a gamepad's B
button once bound, and Escape on a keyboard, so Escape in a focused TextInput is a back
press too. Godot can't wait for JavaScript to decide whether a press was handled, so roots
take `ui_cancel` from the game only while at least one listener is registered, and
`SceneTree.quit_on_go_back` is off meanwhile. When no listener handles a press, Godot gets
it back, as upstream's default handler does: `ui_cancel` reaches the game, and a back
request quits when the project's `quit_on_go_back` is on. `BackHandler.exitApp` stays
unsupported.

## Developer server

With `react_native/dev_server/enabled` on, each runtime downloads its bundle from
`http://<host>:<port>/<entry>.bundle?platform=godot&dev=true&…` through the Godot HTTP
service, caches it under `user://react_native/cache/downloads/`, and loads it under its
Metro URL; `ResourceLoader` resolves that URL to the cached copy. Surfaces that start
meanwhile wait for the bundle. When the download fails, the runtime loads
`react_native/bundle/path`. Export templates ignore the setting. Bundle and segment
downloads aren't limited by `react_native/network/http/max_body_bytes` or
`max_buffered_bytes`.

Upstream `ReactHost` stays out of dev mode, because its dev mode asks Metro for an Android
bundle and reloads the runtime in place. Godot instead reuses upstream's pieces:

- The `SourceCode` module reports the Metro URL, so LogBox symbolication and Fast Refresh
  find Metro. `react-native-godot/setup` starts upstream's Fast Refresh client for a
  bundle Metro served. `react_native/dev_server/fast_refresh` turns Fast Refresh off for
  the whole project, as the dev menu's toggle does; the editor's runtime follows changes
  at once, and a game reads the setting when it starts.
- Upstream's packager connection listens on Metro's `/message` socket. Its reload request
  goes to `ReactNativeHost.reload()`; Godot has no developer menu.
- Upstream's inspector registers the runtime with Metro's DevTools proxy. Godot's
  DevTools socket answers DevTools page reloads itself and reloads through
  `ReactNativeHost.reload()`. Each reload registers a new inspector page, so DevTools
  reconnects to it. The editor's runtime registers as `<project>-editor`, so its page
  and the game's stay apart.
- `react-native-godot-start` also answers `GET /status` with `packager-status:running`, as
  React Native's own server does, and `POST /reload` with the reload its `r` key sends.
- A game the editor runs also sends its JavaScript errors and console output to the
  editor's debugger, as the [editor](editor.md#debugging) describes.
- LogBox opens its inspector in its own `ReactNativeRootView` with the `LogBox`
  application key, on a `CanvasLayer` above every other layer. A reload closes it.

Debug builds report `Platform.isTesting`, which turns LogBox notifications off, so only
uncaught errors open it there unless the app calls `LogBox.ignoreAllLogs(false)`. With the
inspector on, warnings go to the DevTools console instead of LogBox, as upstream.

## Bundle segments

A segment is a bundle that holds only the modules its base bundle lacks, such as a game
mode's screens or a DLC's UI, so the base bundle stays small and DLC can bring its own.
`react-native build-godot` builds the base bundle and then each entry of
`react_native/bundle/segments` (a `PackedStringArray` of entries without their extension)
into `<entry>.segment.js` beside the bundle. `build-godot --segment <entry>` builds one
segment of the bundle in `--out`. Every bundle names its modules by a hash of their
project-relative path, so a segment built on its own finds the base bundle's modules.

Each runtime evaluates the startup segments in order right after its bundle, before any
root starts, so roots can run components that segments register. A runtime that uses Metro
downloads them as modules-only bundles, and falls back to the files as it does for the
bundle. `ReactNativeHost.load_segment(path)` evaluates a segment file at runtime, for
example from a pack loaded with `ProjectSettings.load_resource_pack()`, and returns a
signal that completes with whether it succeeded. It's `false` when the file is missing or
built for another bundle, when its code throws or reports a fatal error, and when a reload
interrupts it. Non-fatal errors it reports, such as through `ErrorUtils.reportError`, reach
the game's error handler as usual and don't fail the load:

```gdscript
ProjectSettings.load_resource_pack("user://dlc/shop.pck")
if await ReactNativeHost.load_segment("res://dist/shop.segment.js"):
	$Shop.application_key = "Shop"
```

Segments that loaded are evaluated again, in the order they first loaded, after every hard
reload. A segment that fails reports through `get_last_error()` and the debugger, doesn't
load again after a reload, and the segments after it still load. A segment may install its
own `ErrorUtils` global handler, and one that chains to the previous handler still passes
later errors on to `get_last_error()` and the debugger. Exports add the startup segments with
the bundle, and report a segment that wasn't built.

A `.js` file is not a resource, so exports leave out other segments, such as the ones
`load_segment` loads. To ship them, add `*.segment.js` to the "Filters to export
non-resource files/folders" of the preset whose game or DLC pack holds them. It matches
every segment in the project, so give segments that belong in different packs their own
file names and list those instead.

A segment works only with a bundle that has the modules it was built against: build
segments again against every bundle they ship with, such as a DLC for each game version.
Builds mark each bundle with a fingerprint of its module paths, and each segment with its
base's, and a runtime rejects a segment built for another bundle before evaluating it. The
fingerprint covers which modules a bundle holds, not their contents: a base whose modules
change while keeping their paths still accepts its segments. Bundles that
Metro serves have no fingerprint, so this check doesn't apply to them. Segments downloaded
from Metro aren't part of the bundle the Fast Refresh client follows, so their edits apply
at the next reload. Two module paths that hash to the same ID fail the build, naming both, including a segment
module whose ID a base module already has. Segments built separately can't check each
other: if two of them bring modules the base lacks under the same ID, the one loaded second
gets the first one's module. Modules that several segments need belong in the base.
Each build writes its assets list as `<bundle>.assets-manifest.json`.

## Colors

Component colors use React Native's own `processColor` and C++ color parsing. Values that
cross into Godot scripts through `react-native-godot/scene` use explicit wrappers such
as `{$godot: 'Color', r: 0.2, g: 0.4, b: 0.6, a: 1}`; see [interop](interop.md).

## Local assets

Metro-reported variants are copied to `assets/<metro-content-hash>/<scale>.<extension>`
beside the bundle, for example `res://react_native/dist/assets/…`. The generated manifest
preserves logical name, type, dimensions, scales, hashes, and ordered paths relative to the
bundle, without host paths or timestamps. A bundle file reports its `res://` path as
`SourceCode.scriptURL`, and assets resolve next to it; this includes the bundle file that
the runtime falls back to when Metro can't serve the bundle. A bundle that Metro served gets its
assets from Metro, as on other platforms, so assets added while developing need no rebuild. At runtime the resolver chooses the smallest scale at least as
large as `assetScale`, or the largest available, and returns React Native's local asset
shape.

Explicit `res://` and `user://` objects are supported for local operations. PNG/JPEG/static WebP and base64 images use the bounded native image service;
getSize, prefetch and queryCache go through upstream's `ImageLoader` module, backed by the
same service. `Image` loads through upstream's `ImageState`: as on iOS, every entry of a
`source` array reaches the native component, upstream's `ImageShadowNode` picks the one that
fits the laid-out size and requests it from a Godot `ImageManager`, and the component view
shows the request's result. `onLoad` reports the image's size in points, the texture's pixels
divided by the `scale` of the source entry it came from. A source replaced or unmounted before
it loads reports nothing and cancels its load. Every caller shares one decoded texture per URI
and headers, whatever scale it asks for. HTTP images use the shared bounded HTTPRequest pool.
Godot's threaded HTTPRequest can only stop a request by waiting for its response, so a
request that is cancelled or times out leaves its node behind: the request settles at once and
its slot serves other requests, while the node finishes on its own thread and frees itself.
Until then the bytes it may still receive stay in the pool's buffer budget, which bounds how
many nodes drain at once; a developer-server download, which has no response limit, holds
`max_body_bytes`. `get_service_stats().http.draining` counts them. The pool enforces request
timeouts itself, because HTTPRequest's own timeout waits for its thread, so a timeout fires
on the first frame of the runtime after its deadline. A hard reload or quit still waits for
requests in flight, because an HTTPRequest leaving the tree stops by joining its thread. Prefetch cannot be
aborted, as in upstream's C++ image loader. The native image service requires the exact
scheme, forward slashes, a nonempty relative path, and no `..` segment or embedded NUL.
Percent characters remain literal. Missing staged files should be fixed by rebuilding
the bundle.

## Game UI

These surfaces expose what Godot gives GDScript UIs. Each one configures a Godot class or
server, so Godot does the work.

### Godot resources on views

`godotThemeType` selects a Theme type variation, of `Panel` on a View and of `RichTextLabel`
on a Text. On a View, the variation's `panel` StyleBox replaces the React Native background
and borders. On a Text, the variation sets the font, size and color that the style leaves
unset. Every span counts React's default `fontSize` of 14 and default black as unset, so a Text
with a theme type can't explicitly ask for exactly those. A nested Text with a `fontFamily` of
its own replaces the theme type for its text. Spans inherit text attributes and nothing else
from their paragraph, so the theme type travels as a `godot-theme:` `fontFamily`, which is
why it reaches nested spans.

`godotStyleBox` names a StyleBox resource that replaces the background and borders and
takes priority over `godotThemeType`. A `StyleBoxTexture` with region and 9-slice margins
gives a sprite frame. Both paint only: a StyleBox's content margins don't add layout
padding, so padding stays in the style. Shadows, outline, clipping and opacity still apply.

`godotMaterial` names a ShaderMaterial and `godotShaderParameters` sets its uniforms, using
the Color and Vector wrappers of `react-native-godot/values` for typed values. The view and
its children render through an effect host, and the shader sees them as `TEXTURE`, after
filters and before blending. The texture holds premultiplied color, so shaders use
`render_mode blend_premul_alpha`. Views sharing a resource keep their own uniform values.

`tooltip` sets the Control's `tooltip_text`, styled by the theme's `TooltipPanel` and
`TooltipLabel`.

Resources load on a resource-loader thread. Until then a view paints as it would without
the prop, and a failure reports `E_RESOURCE`. Props naming a resource accept `res://` and
`user://` paths.

### Components

`react-native-godot/GodotProgressBar` wraps `ProgressBar`, and
`react-native-godot/GodotTextureProgressBar` wraps `TextureProgressBar`, with its fill modes
including radial, textures, tints and 9-slice stretch. The first takes its height from the
theme; the second is sized by its style, as `Image` is.

`react-native-godot/GodotRichText` wraps `RichTextLabel` for BBCode, with `customEffects`
naming `RichTextEffect` resources. Text is applied once they load, because the parser only
knows the tags of installed effects. `GodotRichTextCommands.reveal(view, ratio, seconds)`
animates `visible_ratio` with a Tween, Godot's typewriter effect, and ends with
`onRevealFinished`. `RichTextLabel` only shapes text inside the scene tree, so a hidden
label on the main thread measures for layout. The JS thread waits for it unless the result
is among the recent measurements, as it does when it first loads a font.

The main thread answers these synchronous calls when it drains its queue once per frame. So
that a loop of them doesn't take one frame each, it then waits up to 200 microseconds for the
next call, within 4 milliseconds per frame. That's the only time it waits for JavaScript.

`react-native-godot/GodotViewportView` shows a viewport GDScript registered with
`ReactNativeHost.register_viewport(name, viewport)`, see
[interop](interop.md#viewports). Unlike `GodotScene`, the game keeps owning the viewport,
which can share the game's world, as a minimap camera does. `matchSize` keeps the viewport's
size at the view's in pixels, and `forwardInput` sends pointer and key events on to it with
coordinates mapped through `resizeMode`. Godot renders a viewport outside a
`SubViewportContainer` only with `render_target_update_mode` set to `UPDATE_ALWAYS`.

`react-native-godot/GodotVideo` wraps `VideoStreamPlayer`. Stock Godot plays Theora `.ogv`
files; other formats come from `VideoStream` extensions, which work unchanged.

### Services

`react-native-godot/input` exposes the InputMap. `useInputAction(name, handler)` delivers
presses and releases from `_unhandled_input`, so events the GUI consumed, such as keys typed
into a TextInput, never arrive. `useLastInputDevice()` answers `keyboard`, `mouse`, `joypad`
or `touch`, for button prompts. `GodotInput.captureNextEvent({devices})` takes the next
press for a rebinding screen and consumes it. Input events are JSON-compatible, so a game can
save what `getActionEvents` returns and pass it back to `setActionEvents`.
`resetAction` restores the project's events. `getJoypads`, `onJoypadsChanged`, `vibrateJoypad`
and `stopJoypadVibration` cover controllers.

`react-native-godot/audio` plays streams with `GodotAudio.play(source, {bus, volumeDb,
pitchScale})`, where `source` is a `res://` path or a required asset. Under Metro a required
asset loads from its file in the project, which the editor has imported. One polyphonic player
serves each bus, with `react_native/audio/max_polyphony` overlapping voices (default 8), each
with its own volume and pitch, and keeps playing while the tree is paused. All sounds on a bus
share those voices, and a sound played with none free is dropped with an `E_LIMIT` warning. A failed `play` is only logged, because it never
holds JavaScript up. `useAudioBus(name)` and `getBuses`, `setBusVolume` and `setBusMute` read
and write `AudioServer` buses, with linear volumes.

`react-native-godot/i18n` reads Godot's translation catalogs with `tr`, `trN` and
`useTranslation()`. `TranslationServer` isn't safe to read from another thread, so each
string crosses to the main thread once per locale and is cached in JavaScript, up to 2048
strings. A locale
changed from either side rerenders `useTranslation()`. Layout direction keeps the existing
`I18nManager` rule and applies on the next host start.

`@react-native-async-storage/async-storage` works unchanged. Each database is one JSON object
in `user://react_native/async_storage/<name>.json`, with names limited to letters, numbers,
`_`, `-` and `.`, and the legacy storage is under `legacy/storage.json` in that directory.
Reads and writes run in order on one thread that outlives reloads, and every write replaces the
file atomically through a temporary one, so a failed write leaves the old file. Clearing a storage
doesn't read it, which recovers a corrupt database.

### Controls

`@react-native-community/slider` works unchanged over `HSlider` and `VSlider`. The theme
applies by default; `godotThemeType` selects a variation, images override the `grabber`
icons and the `slider` and `grabber_area` styles, and tints become flat styles. Godot sliders
always seek to a clicked point, so `tapToSeek` has no effect, and they can't run backwards, so
an inverted slider shows the mirrored value.

Drag and drop is Godot's own. `godotDragData` holds what a drag carries, with a required string
`type`; `godotDropTypes` lists the types a view accepts; `godotDragPreview` is an image of
`res://` or `user://` origin. Godot asks for all of this synchronously and the main thread
never waits for JavaScript, so it is declared ahead of time as props. `onGodotDrop` delivers
the data at the target, and `onGodotDragEnd` tells the source whether a drop happened; a
failed one is where a game drops onto its world. Roots emit `godot_drag_started` and
`godot_drag_ended`, and `useGodotDrag()` from `react-native-godot/root` returns the current
drag's data, so slots can highlight. Starting a drag cancels the pressed pointer, which ends
a responder gesture with `onResponderTerminate`. A view with an effect host drags within its
own viewport.

## Pending APIs

Imports of pending adapters are safe, but attempted operations report `E_UNSUPPORTED`.
`BackHandler.exitApp`, DrawerLayoutAndroid, ProgressBarAndroid, and ToastAndroid (upstream's
non-Android fallbacks) are not claimed as
supported services or components. Godot reports no hardware back presses, so, as on iOS,
`BackHandler` listeners return a subscription and never fire.

## Native components

The TextInput override preserves upstream state synchronization and ref methods and
selects the unified Godot host for both editor modes; the Modal override retains Modal
until its native dismiss event.

React Native flattens Views that only lay out, and it mounts a View that only draws
without nesting its children, so a Text can be a sibling of its bordered parent View in
the Godot tree. Views that clip, transform, change opacity, take a `godotMaterial`, `tooltip`, `godotContextMenu`, drag or drop props, or set `pointerEvents` to `none` or `box-only` keep
their children nested; `pointerEvents="none"` disables input for that Godot subtree.
A press that opens a Godot popup, such as a `godotContextMenu` or a text input's context
menu, hands the release to the popup, so the root cancels that mouse pointer
(`pointercancel`, plus `touchcancel` for a primary press).

Text inherits the root's Godot RichTextLabel theme font, size and color. The Text host shapes,
wraps and draws through TextServer itself, with per-span colors, decorations in their own color
and style, shadows and line heights, over the Text view's own painted box, inside the Text
view's padding and borders. A line in one span draws as Godot's `TextLine` does, through
`TextServer.shaped_text_draw()`; a line that mixes spans draws its glyphs one by one in the
same order, shadow outlines before shadow fills. Lines with no shadow skip the shadow passes. A
character draws as in Godot's own controls: a hex code box when no font, system fallback
included, has it. The tallest span line height sets each line box. `numberOfLines` trims the
last visible line with a tail ellipsis; a single line can also take a head or middle ellipsis,
cut at grapheme boundaries, and hit testing maps back across the hidden text.
`adjustsFontSizeToFit` searches hundredths of the font scale down to `minimumFontScale`.
Natural, start and end alignment follow the layout direction, `left` and `right` swap in
right-to-left layouts as upstream does, and the base direction is `writingDirection` or
content-derived. A content-derived right-to-left line that trims is reshaped as right to left,
because TextServer trims a line in the direction it derived but draws it in the declared one. A
font's weight, style, spacing and `fontVariant` features apply to its fallback fonts too.
Register Font resources or res:// font paths under `react_native/text/font_aliases`; an alias
record may contain `font`, `weight` and `style`. Metro fonts use
`fontFamily(require('./font.woff2'))` from `react-native-godot/fonts`. TTF, OTF, WOFF and WOFF2
are staged and imported by Godot. FontVariation instances isolate per-run weight, style and
spacing. Native font sizes and spacing round to integers.

Use controlled TextInput `value` with `onChangeText`; updates require the current
native event count. Use `defaultValue` for uncontrolled editor state. Native
LineEdit/TextEdit own Unicode input, selection, undo, clipboard and IME; controlled
replacement waits while composing. Switching multiline retains the wrapper and
value/selection while starting a new native editor history. OS candidate-window
behavior is not covered by the automated replay test. Keyboard events reflect actual DisplayServer virtual-keyboard geometry; desktop focus does not synthesize visibility. Pointer eligibility applies to the wrapper and active/staged editors
without changing editable visuals. autoFocus runs once, when the input first enters the tree. Unsupported secure multiline input fails validation.

ScrollView owns a native ScrollContainer and a separate React content host. The
scroll axis measures independently, indicator reservations use native theme metrics,
and offsets are integral and clamp when content shrinks. Native drag/deceleration
supplies phase events; native Tweens implement animated commands and selected
snap/paging behavior. A new user gesture cancels the programmatic Tween. Pointer modes also govern
native scrollbars, while box-none retains interactive React children. Visible
content anchoring uses retained row identities; a changed contentOffset wins.

Modal uses an overlay in its nearest presentation window. Presenting pushes a
hidden-to-visible modal onto its root/window stack; rerenders retain stack order.
Escape requests closure through onRequestClose. GodotWindow is imported from
`react-native-godot/GodotWindow`, accepts width/height/title/visible and
onShow/onDismiss/onRequestClose/onResize, and owns an actual native Window.
Window sizes are native integer pixels. User resizing survives unrelated renders.

ActivityIndicator maps to Godot's indeterminate ProgressBar; it is a linear native
indicator; color alpha combines with style opacity. Switch maps to CheckButton with controlled native state; platform track
appearance is not reproduced. Switch pointer handling honors its own and inherited
pointerEvents without changing enabled visuals; native focus/keyboard behavior
remains independent. Full compatibility classifications remain partial.

## View painting

A View paints through `RNStyleBox`, a module StyleBox built from upstream's resolved
border metrics: background color over the border box, background gradients tiled over
the padding box and clipped to the border box, per-edge borders joined diagonally at
corners, dashed and dotted edges, and the outline. Edges are antialiased with a
half-pixel feathered ring. Box shadows are two canvas items under the View's own:
outset shadows behind it and inset shadows below its children.

`overflow: 'hidden'` moves the View's children into an internal clip host. A square
host clips with Godot's rectangle clipping. A rounded host carries a clip material that
its descendants inherit through `use_parent_material`; the shader multiplies coverage
by every rounded clip above it, so clips nest and compose with filters, blend modes and
rounded images, which put the same stack into their own shaders. Up to eight rounded
clips apply. Square clips use Godot's rectangle clipping, narrowed to the same padding box. Hit testing ignores points outside a rounded clip.

`filter`, `mixBlendMode` and `isolation: 'isolate'` render the View's subtree through an
internal effect host, a SubViewportContainer whose SubViewport holds the painted box and
its children. Filters run as a canvas group shader there, over a nested viewport that holds the subtree, because Godot copies no backdrop for blending while a canvas group is open; blend modes run in the
container's shader against a copy of the viewport drawn so far. Godot maps input
through the container, and focus moves into the subtree and out of it in Tab order.
Godot reports only the window viewport's focus owner to screen readers, so focus inside
an effect host is announced as the window.

Upstream resolves transforms around the View's center, as iOS and Android layers do,
so the stock Control offset transform pivots there. Yoga frames are already mirrored for
right-to-left layouts, so component controls stay left-to-right in Godot and do not
mirror again; TextInput editors fill their host and take the layout direction. A
View's `cursor` sets its Godot cursor shape and its React Native descendants inherit
it where theirs is `auto`.

## Accessibility

Godot's AccessKit integration carries React Native accessibility. `accessibilityLabel`,
`accessibilityHint` and `accessibilityLiveRegion` (and their `aria-*` forms) set the
focus control's own `accessibility_name`, `accessibility_description` and
`accessibility_live`. A View adds its role, states, value and actions in
`NOTIFICATION_ACCESSIBILITY_UPDATE`: React Native roles map to Godot roles, roles without
an equivalent publish a container with the React Native role as its description, `none`
and `presentation` keep the view's own panel role, and `mixed` sends
unchecked with the state description `mixed`, because Godot's checked state
is boolean. Hidden subtrees and modal views set `FLAG_HIDDEN` and `FLAG_MODAL`. An
`accessible` View is a single element, as on iOS and Android: each React Native control
directly inside it sets `FLAG_HIDDEN` on its own element, which hides its subtree from screen
readers while AccessKit keeps it in the tree. An open context menu is a window and stays
readable. This is a limitation: the sources keep to the API that ClassDB exposes, which
can't override the View's accessibility hierarchy to hide every child, so a control hides
only when its own class does. A Godot control that a scene authored inside the View, and a
library control that doesn't call `rn_hide_inside_grouped_view()`
([Extensions](extensions.md)), stay readable. With no label, the View is named by the text
inside it. The screen reader's click
sends the same `onKeyboardClick` a keyboard press does, or the `activate` action when one is
listed; `increment`, `decrement`, `expand` and `collapse` use Godot's own actions, and other
actions become custom actions. Text publishes `link` and `heading` roles and one text run
per line for selection. Switch, TextInput, ScrollView and Godot windows keep their native
roles, and Modal publishes a modal dialog.

`AccessibilityInfo` uses the `AccessibilityManager` module that upstream's non-Android
path calls. An announcement is an assertive live region on an internal control covering the
root window from its back, as the window's own `accessibility_announcement` publishes it, and
`setAccessibilityFocus` focuses the view's focus control. Tab and screen-reader order are
Godot node order, which follows React order.

## Animation

`LayoutAnimation` runs upstream's `LayoutAnimationDriver`. The mounting manager keeps the
component registry the Scheduler builds through it, installs the driver as the UIManager's
animation delegate in `setUIManager`, and makes it the mounting override delegate of every
surface that starts. `RNHostInstance::process_frame` ticks it before draining the main-thread
queue, so interpolated mutations mount in the frame they are computed. Native `Animated`
keeps its own per-frame callback. Both advance on every Godot frame, as Tweens and
AnimationPlayers do.

JS-driven animations run on `requestAnimationFrame`. Upstream's C++ `TimerManager` implements
it as `setTimeout(0)`, which would run it as often as the JS thread loops, so the host
replaces the global after upstream installs it. A frame clock decides on the main thread, once
per Godot frame, whether the frame is a display frame: every frame when V-Sync paces the loop
(`enabled` or `adaptive`, in a window that can draw), and otherwise, as headless or with
mailbox or disabled V-Sync, frames that keep the screen's refresh rate on average (60 Hz when
Godot can't read it), resuming from the current time after a stall. On a display frame
while callbacks wait, one task runs, on the JS thread, the callbacks registered before it
started, all with the time it started in `performance.now()`'s time base. Without waiting
callbacks, frames don't wake the JS thread. Callbacks registered during it wait for the next
frame, and a busy JS thread skips frames instead of running a burst of them. A throwing
callback doesn't stop the others; its error reaches the host as a timer's error does.

## Application services

Dimensions/PixelRatio describe the application Window and screen, independently of
small RN roots. Window resize/scale changes coalesce before JS delivery. `fontScale`
reaches native Text/TextInput measurement and rendering as well as public metrics.
Scaling is inherited through Text spans; `allowFontScaling=false` disables it and
`maxFontSizeMultiplier` null inherits, zero is unlimited, and values ≥1 cap scaling.
Native sizes round once after scaling; explicit lineHeight uses the same multiplier.
`react_native/text/font_scale` can change at runtime.

Appearance is application-controlled (`light`/`dark`); `unspecified` clears the override
and restores the configured default or enabled host preference. `follow_system=false`
by default.
Screen size, refresh rate, whether the window can draw and the system dark mode are display
readings. They are read again when the window moves, changes DPI or focus, or the application
pauses or resumes, and at least once a second otherwise, since on some platforms each is a
round trip to the display server or a system settings service.
`ReactNativeHost.get_service_stats()` counts these reads as `display_reads`.
AppState tracks application pause/resume and focus independently of SceneTree pause.
I18nManager direction preferences persist in `user://react_native_direction.cfg` and
apply on restart/bundle generation. Native authored layout direction remains available.
RN zIndex orders siblings in one surface; Godot nodes/windows order separate roots.

`Alert.alert` goes through upstream's `AlertManager` module to the application handler
set with `GodotAlerts.set_alert_handler`, or to a native dialog when none is installed.
GodotAppRegistry registration can opt a root into a native Alert presenter or a custom JS
presenter for `useGodotRoot().alert`. Roots without one, and explicit declines, bubble to
the root's Godot handler and then the application handler. Alerts from a root that has
stopped are canceled. See [extension APIs](extensions.md). Modal and Window
continue to use the native controls; headless Window evidence
proves logical content/lifetime only. SafeAreaView keeps the non-iOS View fallback;
RefreshControl is pending; use an explicit Refresh button for network data.

HTTP/fetch/XHR support complete responses, status, cancellation/timeout, redirects,
verified TLS (trust a custom certificate with `react_native/network/tls/trusted_certificates`), decompression, multipart strings/Blob/local files, binary byte views and
bounded in-memory host-only cookies; Domain attributes are rejected. XHR receives response/data/completion in order after native
completion; incremental responseText/progress streaming is outside this subset.
Text decoding preserves NUL and replaces invalid UTF-8. Blob and FileReader reads use
bounded native chunks and explicit/GC ownership. WebSocketPeer handles framing,
subprotocols, text/binary and graceful CLOSING with a bounded deadline; no automatic
reconnect is provided.

Clipboard delegates to DisplayServer. Linking.openURL delegates to the host opener;
initial URL is null without a host delivery provider, and canOpenURL/openSettings report
unsupported without a capability provider. Vibration requires a handheld host provider;
desktop controllers are not selected. Keyboard geometry is reported only when the
backend provides it. Broader mobile/export fidelity remains pending.
