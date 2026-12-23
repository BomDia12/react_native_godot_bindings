# Reference

What a game developer needs once a project runs. [Getting started](getting-started.md)
covers creating one.

- [Project and settings](#project-and-settings)
- [Module and GDExtension builds](#module-and-gdextension-builds)
- [Editor](#editor)
- [Roots](#roots)
- [Input](#input)
- [Frames and threads](#frames-and-threads)
- [Interop](#interop)
- [Component contracts](#component-contracts)
- [Views and components](#views-and-components)
- [Services](#services)
- [Developer server and debugging](#developer-server-and-debugging)
- [Bundles, segments and assets](#bundles-segments-and-assets)
- [Native libraries](#native-libraries)
- [Android](#android)
- [Supported versions and licenses](#supported-versions-and-licenses)

## Project and settings

The JavaScript project lives in `react_native/project/root` (default `res://react_native/`),
the folder that holds its `package.json`. The editor writes `node_modules/.gdignore` there,
so Godot neither imports nor exports installed packages.

It uses the `godot-react-native` package's Metro config, Babel preset
(`godot-react-native/babel`) and TypeScript base (`godot-react-native/tsconfig.json`):

```js
// metro.config.js
module.exports = require('godot-react-native/metro').createGodotMetroConfig(__dirname);
```

Bundles run React Native's `InitializeCore` and then `godot-react-native/setup` before the
entry, so entries need no setup import. `Platform.OS` is `godot`; `Platform.select()` checks
`godot`, then `native`, then `default`, and files resolve `.godot.*`, then `.native.*`, then
the generic file. `Platform.constants` holds `reactNativeVersion`, `godotVersion`, `hostOS`,
`isTesting` (debug builds) and `assetScale`, all read at startup.

### Commands

Run from the JavaScript project with `npx react-native <command>`:

| Command | Does |
|---|---|
| `run-godot [--editor] [--no-packager] [--godot <editor>] [-- <args>]` | Runs the game, or opens the editor, starting Metro when the developer server is on |
| `build-godot [--entry] [--out] [--dev] [--minify] [--bytecode false] [--segment <entry>]` | Builds the bundle, its segments, source maps and assets |
| `symbolicate-godot <log> [--dir <build output>]` | Rewrites stack frames in an exported game's log |
| `autolink-godot [--check] [--godot <editor>]` | Links installed libraries' Godot parts |
| `install-godot-templates [--file <tpz>]` | Installs Godot's official export templates, unless they are installed |

The editor is `--godot`, then `GODOT_EDITOR`, then the official editor downloaded to
`~/.cache/godot-react-native/`. The commands refuse an addon whose version differs from the
npm package's.

### Project settings

All live under `react_native/`:

| Setting | Default | Meaning |
|---|---|---|
| `project/root` | `res://react_native/` | The JavaScript project |
| `bundle/path` | `res://react_native/dist/index.bundle.js` | The bundle file games load |
| `bundle/segments` | empty | Segments loaded at startup, see [segments](#segments) |
| `dev_server/enabled`, `host`, `port`, `entry`, `fast_refresh` | off, `localhost`, `8081`, `index`, on | [Developer server](#developer-server-and-debugging) |
| `rendering/max_frame_wait` | 0.5 (0 to 0.9) | Share of a paced frame spent waiting for React work, see [frames](#frames-and-threads) |
| `text/font_scale` | 1.0 | Font scale, changeable at runtime |
| `text/font_aliases` | empty | `fontFamily` names mapped to Font resources or `{font, weight, style}` |
| `appearance/color_scheme`, `follow_system` | `light`, off | Appearance |
| `audio/max_polyphony` | 8 | Voices per audio bus |
| `images/cache_bytes`, `max_encoded_bytes`, `max_decoded_bytes`, `total_bytes` | 64 MiB, 8 MiB, 64 MiB, 256 MiB | Image memory; a cache of 0 disables caching |
| `images/max_concurrent_decodes` | 2 | Image decodes at once |
| `network/http/max_active_requests` | 8 | HTTPRequest nodes at once |
| `network/http/max_body_bytes` | 8 MiB | Largest response body |
| `network/websocket/max_message_bytes` | 1 MiB | Largest WebSocket message |
| `network/tls/trusted_certificates` | empty | Extra trusted certificate file |
| `native_libraries` | written by autolinking | Native library load order (GDExtension) |

`text/font_scale`, `appearance/*`, `rendering/max_frame_wait` and `dev_server/fast_refresh`
apply at once. The rest are read when the runtime starts, which fails with an error naming a
setting that is out of range.

## Module and GDExtension builds

React Native for Godot ships two ways from the same sources:

- **GDExtension.** The addon that `godot-react-native` installs into `addons/react_native/`,
  which runs in the official Godot 4.7.2 editor and templates. Native libraries ship as
  prebuilt binaries that the extension loads.
- **Engine module.** A Godot editor and export templates built from this repository with
  React Native inside. Native libraries need an editor and templates built with them.

Games behave the same in both, except where the extension API doesn't reach:

| | Module | GDExtension |
|---|---|---|
| React files in the editor | text files | scripts of a "JavaScript" language, listed disabled in **Attach Script** and the other script dialogs |
| Exports | the editor adds the bundle and segments | the same, and other `.js`/`.ts` files ship only if the preset's non-resource filter names them |
| A root script's `_get_configuration_warnings` | joins the root's warnings | replaces them |
| `set_drag_forwarding()` on a React view's control | runs only where the view has no `godotDragData`/`godotDropTypes`; the drop callable never runs | runs instead of React's handling |
| Native libraries | compiled into the editor and templates | prebuilt binaries, see [GDExtension libraries](#gdextension-libraries) |

## Editor

**Create Node** offers `ReactNativeRootView` and no other React Native node. The controls
React mounts are internal classes; see [the nodes under a root](#the-nodes-under-a-root).

A selected root shows the bundle it runs, whether the developer server is on, and a button
that opens Project Settings. `application_key` is a component picker: the project's
[contract](#component-contracts) components, then the keys the editor's runtime registers,
then **Create new…** (asks for a name, properties and events, and writes the contract, its
TypeScript and a starting `components/<Name>.tsx`) and **Edit contract…**. A root warns when
its contract is invalid or its generated TypeScript is stale.

The **React Native** bottom panel runs Metro while the developer server is on, reusing one
that already answers. It shows Metro's log and has **Fast Refresh**, **Restart Metro**,
**Reload** (the editor preview and running games) and **Open DevTools** (the editor's
runtime appears as `<project>-editor`). Its **Problems** tab lists `tsc --watch` diagnostics
and the preview's last JavaScript error; `node` comes from the editor setting
`react_native/tooling/node_path`.

The FileSystem dock lists `js`, `jsx`, `ts`, `tsx`, `mjs` and `cjs` files, and the script
editor opens them with a **JavaScript** highlighter. There is no JavaScript completion.

A game the editor runs sends JavaScript errors and console output to the **React Native**
debugger tab, symbolicated through Metro or the `.map` beside the bundle; frames in the
project open in the script editor.

**Exports** build a minified release bundle and its startup segments first, after
regenerating contracts, and add them to the export. Source maps, `.dependencies.json`,
`.assets-manifest.json`, `package.json`, `package-lock.json` and `tsconfig.json` stay out.
Debug exports get the same release bundle. A failed build or a missing segment is an export
error.

## Roots

A `ReactNativeRootView` is an ordinary `Control` that runs one React surface. It works in
containers, under themed controls, in `SubViewport`s and in other windows. All roots share
one `ReactNativeHost`, one Hermes runtime and one bundle.

| Member | |
|---|---|
| `application_key` | The registered component, default `GodotApp`. Changing it restarts the surface |
| `fit_content` | `None`, `Width`, `Height`, `Both`: lay those axes out unbounded and report the result as the minimum size, so containers size the root like a `Label` |
| `initial_properties` | Initial props; a value that can't convert is left out with an error |
| `editor_preview` | Off draws the key instead of running the root in the editor |
| `reload()` | Restarts this surface only |
| `post_message(name, payload)`, `message_received` | [Messages](#messages) |
| `attach_scene_binding(target, binding)`, `detach_scene_binding()` | [Scene bindings](#scene-bindings) |
| `get_root_tag()` | The running surface's root tag |
| `contract_changed` | [Contracts](#component-contracts) |
| `get_native_node(native_id)`, `scene_loaded` | The control, or loaded scene, of the view with that `nativeID` |
| `set_alert_handler(callable)`, `complete_alert(id, result)` | [Alerts](#alerts) |
| `godot_drag_started`, `godot_drag_ended` | [Drag and drop](#drag-and-drop) |

A surface starts when the root enters the tree and stops when it leaves. Root tags are
`1, 11, 21, …` and never reused. Size, layout direction, the viewport's pixel scale and
`text/font_scale` are the surface's layout constraints; DPI changes and resizes lay it out
again. Text and images rasterize at the viewport's pixels per unit.

Each root draws text, TextInput and Switch with the theme it inherits: the `RichTextLabel`
font and color, and the `LineEdit`, `TextEdit`, `CheckButton` and `ProgressBar` metrics.
`PlatformColor('Button/font_color', 'Label/font_color')` is the first of these `Type/name`
colors that the root's theme has, looked up through the type's Godot ancestors as
`get_theme_color()` does. It works wherever a color does and follows theme changes without a
render. A color the theme doesn't have draws transparent and warns once.

A **hard reload** replaces the runtime and restarts every root. It comes from
`ReactNativeHost.reload()`, a bundle change, `DevSettings.reload()` or Metro. Only the
editor watches the bundle file. A bundle missing at startup leaves roots empty until it
appears.

### State and pausing

`useGodotRootState()` from `godot-react-native/root` returns `{visible, processing, focused,
safeAreaInsets}` for the calling root; `getRootState(rootTag)` and
`onRootStateChanged(rootTag, callback)` read it outside components.

`safeAreaInsets` is how far a phone's cutouts and rounded corners reach into the root, as
`{top, left, bottom, right}` in the root's own units. It follows rotation and the root's size,
and is zero on desktop, for a root clear of the display's edges, and in a `SubViewport` that
no container shows:

```js
const {safeAreaInsets} = useGodotRootState();
return <View style={{flex: 1, paddingTop: safeAreaInsets.top}}>…</View>;
```

While no root can process, the runtime is suspended: timers keep their remaining delay,
`requestAnimationFrame` and native-driver animations wait, and JS-driven animations end at
their wall-clock position on resume. JavaScript still runs for messages, bindings and
network responses. A root with `PROCESS_MODE_ALWAYS`, such as LogBox's, keeps the runtime
running.

### Scripts on a root

A root's script can override any of Control's virtual methods:

- **`_input`** sees every event React leaves unhandled. React reads events in an internal
  child just before it.
- **`_gui_input`** doesn't see presses React claims; the root accepts them in the handler
  of its own `gui_input` signal, which connected handlers still see.
- **`_get_minimum_size`** replaces the size `fit_content` sets.
- **`_get_configuration_warnings`**: see [the builds](#module-and-gdextension-builds).

### The nodes under a root

React mounts internal controls, such as `RNViewControl` and `RNTextControl`. Being
internal, they don't appear in Create Node, and scripts can't use their names as types: use
`node.is_class("RNTextControl")` instead of `node is RNTextControl`. Two metadata keys are
meant for scripts: `_react_native_tag` (the React tag of a view's control) and
`react_native_test_id` (its `testID`).

## Input

A pointer press, wheel, touch or drag that React claims for a view doesn't reach the game's
`_unhandled_input`. Over a root's empty area, a `box-none` view or a
`pointerEvents="none"` subtree, it does. Mouse motion always reaches the game. Native
controls inside React, such as a ScrollContainer or a LineEdit, handle events before the
root accepts them.

`pointerEvents` resolves in Godot: `box-none` lets the mouse through to children or what's
behind, `box-only` keeps presses on the view. Pointer moves reach JavaScript only over
views that listen to them or to the events derived from them.

Roots share one application: `TouchEvent.touches` lists every root's contacts and the first
contact is the primary pointer. A touch in one root can't take the responder from another
root, and any touch end releases it.

### Gamepads and focus

Godot's `ui_*` actions move focus between focusable views, and `ui_accept` from a
non-keyboard device presses the focused view. Godot binds no gamepad button to `ui_accept`
or `ui_cancel` by default; add them in the Input Map. `nextFocusUp`/`Down`/`Left`/`Right`/
`Forward` take a view's React tag (`findNodeHandle`), and `hasTVPreferredFocus` takes focus.

`BackHandler` listeners receive `ui_cancel` pressed in a React view and Godot's back
requests. Roots take `ui_cancel` from the game only while a listener exists; when none
handles a press, `ui_cancel` reaches the game and a back request quits if
`quit_on_go_back` is on. `BackHandler.exitApp` is unsupported.

### Input services

`godot-react-native/input`: `useInputAction(name, handler)` (presses from
`_unhandled_input`), `useLastInputDevice()` (`keyboard`, `mouse`, `joypad`, `touch`),
`GodotInput.captureNextEvent({devices})` for rebinding, `getActionEvents`/`setActionEvents`/
`resetAction` (JSON-compatible events), and `getJoypads`, `onJoypadsChanged`,
`vibrateJoypad`, `stopJoypadVibration`.

## Frames and threads

JavaScript, React rendering, layout and text shaping run on the JS thread. Godot nodes are
touched only on the main thread, which runs React's queued work, mounts included, at two
points each frame: at `SceneTree.process_frame`, and after every game node has processed,
from an internal node at the highest `process_priority`. A change the game makes in
`_process` or `_physics_process` therefore reaches React in the same frame; one made from a
timer, a tween or a deferred call reaches it the next frame.

The main thread waits for JavaScript only in these cases:

- **Paced frames.** When V-Sync waiting for the display or `Engine.max_fps` paces the loop,
  a frame waits, after its nodes process, for the React work it started (handlers, renders,
  timers and their mounts) so a change shows in the frame that made it. The wait stops when
  JavaScript is idle or at `rendering/max_frame_wait` of the frame period (0 turns it off),
  less the time recent frames took to render. Under `max_fps` it also stops once it outlasts
  how long recent React work took. With V-Sync off and no `max_fps`, frames never wait. A
  heavy game that needs every millisecond can lower the setting.
- **Synchronous calls.** After answering a synchronous call, the main thread waits up to
  200 µs for the next one, within 4 ms per frame, so a loop of calls doesn't take a frame
  each.
- **Quitting**, up to 10 s for the runtime to stop.

A synchronous TurboModule call blocks the JS thread until the main thread answers it at its
next drain point, up to a frame later. Prefer the asynchronous forms. After a reload or
during shutdown, the old runtime's calls fail with `E_CANCELLED` and its queued work is
dropped.

`useNativeDriver: true` animations run in upstream's C++ driver on the main thread, once per
frame, unaffected by a busy JS thread. `LayoutAnimation` runs upstream's driver, ticked before
mounting each frame. `requestAnimationFrame` runs once per display frame; a busy JS thread
skips frames instead of bursting.

`get_service_stats()` reports `frame_wait_budget_usec`, `frame_render_usec`,
`frame_after_drain_usec` and `frame_answer_usec` for the wait, with HTTP, WebSocket, Blob and
display counters.

### Performance and memory

React Native adds Performance monitors under `react_native/` (commit, layout and mount time,
main-thread time, synchronous waits, frame wait, JS heap, GCs, image decodes, fonts), shown in
the editor's Monitors tab. `ReactNativeHost` also has `start_js_profiler(frequency_hz)`,
`stop_js_profiler(path)` (a `.cpuprofile`), `write_heap_snapshot(path)`,
`collect_garbage()` and `notify_memory_pressure()`. A memory warning drops unused images
and cached fonts, collects garbage and sends `AppState`'s `memoryWarning`. Upstream's C++
logs print as Godot errors, or with `--verbose` for info and warnings.

[Performance](performance/README.md) has the HUD benchmark.

## Interop

| Channel | Use it for |
|---|---|
| [Contracts](#component-contracts) | Typed properties and events of one root, set from the inspector or scripts |
| [Scene bindings](#scene-bindings) | A script's snapshot, commands and signals, for one root |
| [Application modules](#application-modules) | The same, shared by every root, such as an autoload |
| [Messages](#messages) | Untyped notifications in either direction |
| `ReactNativeHost.evaluate(code)` | Evaluating JavaScript from GDScript: `await ReactNativeHost.evaluate("1 + 1")` |

### Values

Values crossing between JavaScript and Godot are null, booleans, finite numbers, strings
without an embedded NUL, arrays, plain records, `Uint8Array` (copied into a
`PackedByteArray`) and wrappers that `godot-react-native/values` builds:

```js
{$godot: 'int64', value: '9223372036854775807'}
{$godot: 'Color', r: 0.2, g: 0.4, b: 0.6, a: 1}   // also Vector2, Vector3, Rect2, Transform2D
{$godot: 'Object', handle: '123456789'}
```

Without a schema, safe integers become Godot ints and other numbers floats; a schema's
`number` is always a float. Functions, symbols, BigInt, sparse arrays, class instances,
non-finite numbers, unknown wrappers, values that contain themselves and a top-level
`undefined` are rejected. Values nest at most 100 levels; there are no other size limits.
A conversion either succeeds completely or fails with an error naming the path, such as
`value[3999].name`.

**Objects** cross only where a schema declares an `Object`, so messages and
`ReactNativeHost.evaluate` results can't carry them. A handle is the Object's instance ID
as a decimal string, valid while the Object lives. A freed Object fails with
`E_OBJECT_GONE`. Godot keeps ownership.

**Errors** reach JavaScript as thrown errors or rejections with a `code` and `message`:
`E_VALIDATION`, `E_UNSUPPORTED`, `E_STALE_HANDLE`, `E_OBJECT_GONE`, `E_CANCELLED`,
`E_NATIVE` or `E_LIMIT`. An unknown component name prints `E_UNKNOWN_COMPONENT` once and
mounts a plain View. `ReactNativeHost.get_last_error()` returns the latest JavaScript error.

### Schemas

A schema is a Dictionary with a `type`: `void`, `dynamic`, `null`, `boolean`, `number`,
`integer` (safe integers), `string`, `array` (with `element`), `record` (with `fields`, closed
unless `closed` is false), `Uint8Array`, `int64`, `Color`, `Vector2`, `Vector3`, `Rect2`
(`allow_negative_size`), `Transform2D` or `Object`. Any schema takes `nullable`; record
fields take `optional` and `default`. Unknown options fail.

### Scene bindings

An `RNSceneBinding` resource declares what React can do with a target node:

```gdscript
var binding := RNSceneBinding.new()
binding.snapshot_method = &"snapshot"
binding.snapshot_schema = {"type": "record", "fields": {"temperature": {"type": "number"}}}
binding.commands = {"adjust": {"method": "adjust", "mode": "sync",
	"arguments": [{"name": "amount", "value": {"type": "number"}}],
	"result": {"type": "number"}}}
binding.signals = {"changed": {"event": "changed", "arguments": ["value"], "payload": {"type": "record", "fields": {"value": {"type": "number"}}}}}
var error := root.attach_scene_binding(sensor, binding)  # {} on success
```

- **Commands** map a name to `{method, mode, arguments, result}`; `mode` is `sync` or
  `queued`. Arguments are `{name, value, optional?, nullable?, default?}`, required ones
  first.
- **Signals** map a native signal to `{event, arguments, payload}`; argument names zip into
  the record payload.
- Methods, arities, typed signatures and defaults are checked when attaching, values on every
  call. Only declared methods are callable.
- Attaching is atomic and gives a new binding handle each time. The binding is ready once the
  target is in the tree; leaving it or rebinding makes old handles stale. A root with a
  contract can't take a binding.

`godot-react-native/scene` exports `getBinding(rootTag)`, `read`, `call`, `callAsync`,
`onChanged` and `useGodotScene(rootTag)`. Responses carry `ready`, `binding`, `sequence`,
`event` and `payload`.

**Snapshots** reach hooks with change events instead of synchronous reads. Godot reads a
watched snapshot at the main thread's next drain after the binding changes, so a signal
emitted in `_process` reaches React that frame and a burst costs one read. Hooks return `null`
until the first snapshot, one render after mounting.

### Application modules

```gdscript
func _ready() -> void:
	var error := ReactNativeHost.register_module("Scoreboard", self, preload("res://scoreboard_binding.tres"))
```

A module uses the binding grammar, serves every root and survives hard reloads.
`unregister_module(name)` removes it. `godot-react-native/modules` exports
`getGodotModule(name)` (`{ready, read(), call(), callAsync(), onChanged()}`),
`onModuleChanged(name, callback)` and `useGodotModule(name)`.

### Messages

| Direction | Godot | JavaScript (`godot-react-native/messages`) |
|---|---|---|
| Godot to one root | `root.post_message(name, payload)` | `useGodotMessage(name, handler)` |
| Godot to the application | `ReactNativeHost.post_message(name, payload)` | `onGodotMessage(name, handler)` |
| One root to Godot | signal `root.message_received(name, payload)` | `usePostGodotMessage()(name, payload)` |
| The application to Godot | signal `ReactNativeHost.message_received(name, payload)` | `postGodotMessage(name, payload)` |

Messages arrive in order and return nothing. They can't carry Objects. A message for a root
that isn't running is dropped with a warning.

### Viewports

`ReactNativeHost.register_viewport(name, viewport)` names a `SubViewport` for
`GodotViewportView`; `unregister_viewport(name)` removes it and `viewport_changed(name)`
reports both. Names survive hard reloads.

## Component contracts

A contract is an `RNComponentContract` saved as `<project root>/contracts/<Component>.tres`.
A root whose `application_key` names the component shows its properties in the inspector,
under **Component**, and its events as signals, and the build generates matching TypeScript.

```gdscript
# contracts/EnemyHealthBar.tres, as text
component = "EnemyHealthBar"
properties = [
	{"name": "display_name", "value": {"type": "string"}, "default": ""},
	{"name": "health", "value": {"type": "integer"}, "default": 0},
	{"name": "tint", "value": {"type": "Color"}, "default": Color(1, 1, 1)},
]
events = [{"name": "mark", "arguments": [{"name": "enemy_id", "value": {"type": "string"}}]}]
```

- Names are snake_case and can't reuse the root's or its script's members. Every property
  needs a default. Schemas can't be `int64`, `Uint8Array`, `Object`, `void` or `dynamic`.
- `types` holds named records, referenced as `{"type": "named", "name": "RosterEnemy"}`.
- An invalid contract reports why, and the root behaves as if it had none.

From Godot, set properties and connect signals:

```gdscript
$HealthBar.health = enemy.health
$Roster.mark.connect(func(enemy_id: String): session.mark(enemy_id))
```

Writes made while nodes process reach React before the frame draws; others the next frame.
Values save with the scene in `contract_values`.

From React, the build writes `godot/contracts.ts` (a `<Component>Props` type per contract),
`godot/registry.ts` (registers each contract component with `withGodotContract`) and, once,
`components/<Component>.tsx`. Props arrive in camelCase (`max_health_2` becomes
`maxHealth_2`), and each event is an `on<Event>` prop. `build-godot` and `run-godot`
regenerate the files with `godot --headless --editor --react-native-generate-contracts`,
writing only files that changed.

## Views and components

### Rendering

A View paints through `RNStyleBox`: background, gradients, per-edge borders (dashed and
dotted included), outline and box shadows.

- **`overflow: 'hidden'`** clips children to the padding box. A view that paints outside its
  padding box (borders, outline, outset shadows, a Godot skin) or has a `hitSlop` gets an
  internal clip control for its children. Rounded clips use a shader material that
  descendants inherit, nest up to 8 deep (deeper ones report `E_UNSUPPORTED_STYLE`) and keep
  points outside the curve from reaching the children. Godot's `clip_children` isn't used: it
  applies inherited opacity twice and can't nest.
- **`filter`, `mixBlendMode`, `isolation: 'isolate'` and `godotMaterial`** render the subtree
  through an internal `SubViewport`. Godot maps input through it, but screen readers announce
  focus inside it as the window.
- Transforms pivot at the view's center; skew is ignored with a one-time warning. `cursor`
  sets the Godot cursor shape, inherited where descendants use `auto`.
- Views that only lay out are flattened away, as upstream does.

### Godot resources on views

- `godotThemeType` picks a Theme type variation (`Panel` on a View, `RichTextLabel` on a
  Text). A View's `panel` StyleBox replaces its background and borders; a Text takes the
  font, size and color its style leaves unset.
- `godotStyleBox` names a StyleBox (for example a 9-slice `StyleBoxTexture`) that replaces
  background and borders. It paints only; padding stays in the style.
- `godotMaterial` names a ShaderMaterial that sees the view and its children as `TEXTURE`
  (premultiplied: use `render_mode blend_premul_alpha`); `godotShaderParameters` sets its
  uniforms per view.
- `tooltip` sets `tooltip_text`.

Resources load on a loader thread and accept `res://` and `user://`. A failed load reports
`E_RESOURCE`.

### Text

Text inherits the root's `RichTextLabel` theme font, size and color, and draws the layout the
JS thread measured, with per-span colors, decorations, shadows, line heights, ellipsis modes
and `adjustsFontSizeToFit`. Selectable `Text` mounts as `SelectableParagraph`. Fonts come from
`text/font_aliases` or `fontFamily(require('./font.woff2'))` from `godot-react-native/fonts`
(TTF, OTF, WOFF, WOFF2). Font sizes and spacing round to integers.

A View inside `Text` sits on the baseline like a word: it wraps, aligns and orders with the
text, and is hidden when an ellipsis or `numberOfLines` removes it. Copied text leaves it out.

### Native components

- **TextInput** uses Godot's `LineEdit`/`TextEdit`, which own editing, IME, undo and the
  clipboard. Prefer uncontrolled `defaultValue`; controlled `value` with `onChangeText` works.
- **ScrollView** is a `ScrollContainer`, with Tween-animated scrolling, snapping and paging.
- **Modal** is an overlay in its window; `godot-react-native/GodotWindow` opens a real Godot
  `Window`.
- **ActivityIndicator** is an indeterminate `ProgressBar`; **Switch** is a `CheckButton`.
- **Image** loads PNG, JPEG, static WebP, base64, `res://`, `user://` and HTTP sources,
  decoding on Godot's worker pool. Identical sources share one download and cache entry,
  except HTTP sources whose headers carry `Authorization` or `Cookie`.
- `@react-native-community/slider` works over `HSlider`/`VSlider`; Godot sliders always seek
  to the click.

### Godot components

| Import from `godot-react-native/` | Wraps |
|---|---|
| `GodotScene` | A `PackedScene` (`source`), loaded on a thread. Non-Control scenes render in a `SubViewport` |
| `GodotProgressBar`, `GodotTextureProgressBar` | `ProgressBar`, `TextureProgressBar` |
| `GodotRichText` | `RichTextLabel` with BBCode and `customEffects`; `GodotRichTextCommands.reveal()` types it out |
| `GodotViewportView` | A [registered viewport](#viewports) (`matchSize`, `forwardInput`) |
| `GodotVideo` | `VideoStreamPlayer` |
| `GodotWindow` | `Window` |

### Drag and drop

Drag and drop is Godot's own. `godotDragData` is what a drag carries (a record with a string
`type`), `godotDropTypes` the types a view accepts and `godotDragPreview` an image.
`onGodotDrop` fires at the target and `onGodotDragEnd` at the source. GDScript controls see
the same Dictionaries in `_can_drop_data`/`_drop_data`. `useGodotDrag()` from
`godot-react-native/root` returns the current drag.

### Accessibility

React Native accessibility props reach Godot's AccessKit: labels, hints and live regions set
the control's accessibility name, description and live mode; roles, states, values and actions
map to Godot's. An `accessible` View is one element. `AccessibilityInfo` announcements and
`setAccessibilityFocus` work. Tab and screen-reader order follow React order.

## Services

| Service | Notes |
|---|---|
| fetch, XHR | Godot `HTTPRequest` nodes, at most `max_active_requests` at once: TLS, redirects, timeouts, cancellation, decompression, multipart, Blob and binary bodies. Responses arrive complete, not streamed |
| Cookies | None automatically, as in Godot: requests send only the `Cookie` headers JavaScript sets, and `clearCookies` reports `false` |
| WebSocket | `WebSocketPeer`, text and binary, subprotocols, graceful close; no reconnect |
| Blob, FileReader | Native Blob storage released when the last wrapper closes |
| Audio | `godot-react-native/audio`: `GodotAudio.play(source, {bus, volumeDb, pitchScale})`, bus volume and mute |
| Translations | `godot-react-native/i18n`: `tr`, `trN`, `useTranslation()` over Godot's catalogs |
| AsyncStorage | `@react-native-async-storage/async-storage`, stored in `user://react_native/async_storage/` |
| Alerts | `Alert.alert` and per-root presenters, see [alerts](#alerts) |
| AppState, Appearance, Dimensions, PixelRatio | The application window and screen; Appearance follows `appearance/*` |
| Clipboard, Linking.openURL, Vibration, Keyboard | Godot's `DisplayServer` and `OS` where the platform provides them |

Memory: HTTP buffers are bounded by `max_active_requests × max_body_bytes` (64 MiB by
default), WebSocket buffers by 4 × `max_message_bytes`. Images stay within the `images/*`
settings, and a decode that can't fit fails with `E_LIMIT`.

Pending: `BackHandler.exitApp`, RefreshControl, and the Android-only components.

### Alerts

`GodotAppRegistry.registerComponent(key, component, {alerts})` from
`godot-react-native/app-registry` chooses how `useGodotAlert()` presents: `true` shows a
Godot `AcceptDialog` in the root, a function presents it in JavaScript, and `false` (the
default) bubbles to the root's handler, then the application's. Set them with
`root.set_alert_handler(callable)` and `GodotAlerts.set_alert_handler(callable)`; the Callable
receives `(request_id, origin, payload)` and answers with `complete_alert(request_id,
{buttonId, dismissed})`. Without any handler, a native dialog presents it.

## Developer server and debugging

With `dev_server/enabled`, each runtime downloads its bundle from Metro at
`<host>:<port>/<entry>.bundle`, and falls back to `bundle/path` when Metro can't serve it
or doesn't answer within five seconds.
Games exported with `--export-debug` do the same, and release exports always load the bundle
file. Start Metro with `run-godot`, the editor panel or `godot-react-native-start`. A phone
reaches it as [Android](#android) describes.

- **Fast Refresh** applies saved edits unless `dev_server/fast_refresh` is off.
- **Reload**: **r** in Metro, DevTools, `DevSettings.reload()` or `ReactNativeHost.reload()`.
- **DevTools**: **j** in Metro or `ReactNativeHost.open_debugger()`.
- **LogBox** opens in its own root above every layer. Debug builds report
  `Platform.isTesting`, so only uncaught errors open it unless the app calls
  `LogBox.ignoreAllLogs(false)`.

Exports carry no source map; keep each release's build folder and run `symbolicate-godot`.

## Bundles, segments and assets

Release builds, including exports, compile bundles to Hermes bytecode with the
`hermes-compiler` that `react-native` installs; `build-godot --bytecode false` keeps
JavaScript. `HERMESC` selects another compiler of the same bytecode version.

### Segments

A segment holds only the modules its base bundle lacks, such as a game mode's screens or a
DLC's UI. `build-godot` builds each `bundle/segments` entry into `<entry>.segment.js` beside
the bundle; startup segments run before any root starts. Load others at runtime:

```gdscript
ProjectSettings.load_resource_pack("user://dlc/shop.pck")
if await ReactNativeHost.load_segment("res://dist/shop.segment.js"):
	$Shop.application_key = "Shop"
```

Loaded segments run again after a hard reload. A segment works only with the bundle it was
built against, which the runtime checks. Exports add startup segments; ship others by adding
`*.segment.js` to the preset's non-resource filter.

### Assets

Metro assets are staged beside the bundle under `assets/` and resolve to the smallest scale at
least `assetScale`, or the largest. Under Metro they load from Metro. `res://` and `user://` URIs work directly.

## Native libraries

Packages written only in JavaScript need no setup, and the
[package matrix](compatibility/ecosystem.md) lists the tested ones. Packages with Android or iOS
native code need a Godot implementation, and `autolink-godot` warns about those that have none.

Libraries are npm packages with a Godot part. Link it after installing:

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
  godot/rn_godot_example/  Godot module (config.py, SCsub, SConstruct)
  godot/bin/               prebuilt binaries for the GDExtension
  godot/addons/<name>/     Godot addon
```

[`samples/libraries/`](../samples/libraries/) has a native library and a GDScript-only one.

`autolink-godot` runs codegen for native modules and writes
`node_modules/.cache/godot-react-native/autolinking/autolinking.json`; copies addons to
`res://addons/` and enables their plugins; and, with the GDExtension, copies the binaries
into `addons/react_native/bin/`, lists them in `react_native.gdextension` and writes the
`native_libraries` load order. `godot-autolinking.lock.json` records what it owns; commit it
with the addons and `project.godot`. `--check` reports anything out of date.

### Writing native code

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

The module's `config.py` depends on `react_native_bindings`, and its `SCsub` clones
`env_react_native`, which carries React Native's include paths and every linked library's
codegen:

```python
# SCsub
Import("env")
Import("env_react_native")

env_example = env_react_native.Clone()
env_example.add_source_files(env.modules_sources, "*.cpp")
```

### Module builds

Native modules compile into the editor and templates, which a bindings checkout builds:

```sh
RN_AUTOLINKING=<autolinking.json> scripts/build_godot.sh
RN_AUTOLINKING=<autolinking.json> scripts/build_godot.sh --release template_debug werror=no
RN_AUTOLINKING=<autolinking.json> scripts/build_godot.sh --release template_release werror=no
```

Set them as the preset's custom templates; an export warns when native modules are linked and
the preset uses the default templates.

### GDExtension libraries

A library builds binaries against each React Native for Godot release's SDK, the
`react_native-sdk-<version>-<target>.zip` that ships beside the addon, with an `SConstruct`:

```python
env = SConscript(ARGUMENTS["react_native_sdk"] + "/library.py")
env.ReactNativeLibrary("rn_godot_example", Glob("*.cpp"))
```

```sh
scons react_native_sdk=<sdk> target=template_debug platform=linux arch=x86_64
```

Build `editor`, `template_debug` and `template_release`, and the templates again for each
architecture games run on Android, with `platform=android arch=arm64 ndk_version=<baseline.env's>`
and `ANDROID_HOME` set. `ReactNativeLibrary` runs codegen,
adds the entry points React Native calls, links against `libreact_native` (which holds the
only godot-cpp) and writes `godot/bin/lib<name>.<platform>.<target>.<arch>.<so|dll>` with a
`<name>.react_native.json` record. `dependencies=["<package>"]` builds against another
library and loads after it.

Windows libraries build on Linux with the toolchain `scripts/fetch_llvm_mingw.sh` downloads:
`platform=windows use_mingw=yes use_llvm=yes mingw_prefix=<toolchain>`. Each gets an import
library, `<library>.dll.a`, that only libraries depending on it need.

- **Engine headers.** Sources keep their engine includes; each maps to godot-cpp headers.
  Scene, server and editor headers named after a class map to that class's header
  (`scene/3d/camera_3d.h` to `godot_cpp/classes/camera3d.hpp`). Pass others with
  `engine_headers={"scene/resources/3d/primitive_meshes.h": ["godot_cpp/classes/box_mesh.hpp"]}`.
- **API.** Library code runs in the official binary, so it uses the API Godot binds. Code
  that builds both ways uses `react_native_bindings/godot_compat.h`: `RN_OVERRIDE(gui_input)`
  for virtual overrides, `RN_BASE_HANDLER`/`RN_BASE_RESULT` for base calls, enum members by
  their extension names (`KEY_ENTER`), and the `SNAME`, `SceneStringName`, `GLOBAL_GET`, `RS`
  and `TS` macros.
- **ABI ids.** A binary loads only into the `libreact_native` it was built against;
  autolinking refuses others and React Native skips them with an error naming both ids.
  Rebuild libraries for each release.

Changing libraries takes an editor restart. Updating the addon keeps the linked libraries, but
their binaries need a rebuild for the new version, so run `autolink-godot` after it.

## Android

Games run on Android 7.0 (API 24) or newer, on `arm64-v8a` and `x86_64`, from the GDExtension and the
official Godot templates. Set up [Godot's Android export](https://docs.godotengine.org/en/4.7/tutorials/export/exporting_for_android.html),
then in the project and its preset:

- turn on `rendering/textures/vram_compression/import_etc2_astc`, which Godot's Android exports
  need;
- enable only the `arm64-v8a` and `x86_64` architectures, since the addon has no library for the
  32-bit ones;
- grant `INTERNET` for `fetch`, WebSockets, remote images and Metro, and `VIBRATE` for
  `Vibration`.

A debug export loads its bundle from Metro over USB, with Fast Refresh and DevTools, when the
developer server is on and the phone forwards the port to the computer:

```sh
adb reverse tcp:8081 tcp:8081
```

Without it, or over Wi-Fi, set `dev_server/host` to the computer's address. A debug export that
can't reach Metro warns and loads its own bundle.

### Checking a phone

Turn on USB debugging, connect the phone, unlock it and run, with `ANDROID_HOME` set:

```sh
python3 scripts/run_android_check.py
```

It exports and runs the staged game, a consumer project, the native libraries and a scene that
checks a touch, the virtual keyboard, back, the safe area, rotation, suspension and vibration
calls. It sends its own touches and keys, so leave the phone alone meanwhile. For what it can't
check, install the staged game and the phone scene, and try them:

```sh
python3 scripts/run_android_check.py --by-hand
```

| In | Do | Expect |
|---|---|---|
| Phone scene | Hold **Pressed** with one finger and tap **Vibrate** with another | Both turn yellow while touched, and **Pressed** stays yellow until its own finger lifts |
| Phone scene | Tap **Vibrate** | The phone vibrates for half a second |
| Phone scene | Type a sentence in the field with suggestions, an accent and an emoji | Each edit shows once, and the field stays above the keyboard |
| Phone scene | Close the keyboard with the back gesture | The field returns to the bottom, and the scene stays open |
| Phone scene | Turn the phone so that its cutout is on each side | The buttons and the field stay clear of the cutout |
| Staged game | Play it with touches, turn the phone, then lock and unlock it | The HUD follows the screen, and the game resumes where it was |

## Supported versions and licenses

`baseline.env` pins every version:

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

React Native for Godot is MIT licensed ([LICENSE](../LICENSE)).
[THIRD_PARTY_NOTICES.txt](../THIRD_PARTY_NOTICES.txt) holds the licenses of everything it
ships, and every archive, the npm package and the addon include both files. The package's
Alert, TextInput, TextInputState and Modal are whole-file copies of React Native 0.87.1's, under
its MIT license, checked against their originals by `overrides.json`. The sample fonts carry
their SIL Open Font Licenses beside them in `samples/game-ui/assets/`.
