# Reference

What a game developer needs once a project runs. [Getting started](getting-started.md)
covers creating one, [releases](releases.md) the versions that work together, and
[limitations](limitations.md) what doesn't work in Godot.

- [Project and settings](#project-and-settings)
- [GDExtension limits](#gdextension-limits)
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
- [macOS](#macos)
- [iOS](#ios)
- [Licenses](#licenses)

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

Bundles run React Native's `setup-env` and then `godot-react-native/setup` before the
entry, so entries need no setup import. `Platform.OS` is `godot`; `Platform.select()` checks
`godot`, then `native`, then `default`, which the TypeScript base also types, and files resolve `.godot.*`, then `.native.*`, then
the generic file. `Platform.constants` holds `reactNativeVersion`, `godotVersion`, `hostOS`,
`isTesting` (always false) and `assetScale`, all read at startup.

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
npm package's, and `run-godot` refuses a project without the addon, naming the command that installs
it. `run-godot` starts no second Metro when one of the same project runs, and stops when the port
belongs to another project's.

### Project settings

All live under `react_native/`:

| Setting | Default | Meaning |
|---|---|---|
| `project/root` | `res://react_native/` | The JavaScript project |
| `bundle/path` | `res://dist/godot.bundle.js` | The bundle file games load; a created project sets `res://react_native/dist/index.bundle.js` |
| `bundle/segments` | empty | Segments loaded at startup, see [segments](#segments) |
| `dev_server/enabled`, `host`, `port`, `entry`, `fast_refresh` | off, `localhost`, `8081`, `index`, on | [Developer server](#developer-server-and-debugging) |
| `rendering/max_frame_wait` | 0.5 (0 to 0.9) | Share of a paced frame spent waiting for React work, see [frames](#frames-and-threads) |
| `text/font_scale` | 1.0 | Font scale, changeable at runtime |
| `text/font_aliases` | empty | `fontFamily` names mapped to Font resources or `{font, weight, style}` |
| `appearance/color_scheme`, `follow_system` | `light`, off | Appearance |
| `audio/max_polyphony` | 8 | Voices per audio bus |
| `images/cache_bytes`, `max_encoded_bytes`, `max_decoded_bytes`, `total_bytes` | 64 MiB, 8 MiB, 64 MiB, 256 MiB | [Image memory](#services); a cache of 0 disables caching |
| `images/max_concurrent_decodes` | 2 | Image decodes at once |
| `network/http/max_active_requests` | 8 | HTTP requests at once, and as many image downloads, three quarters of them from one host at most; more wait their turn |
| `network/http/max_body_bytes` | 8 MiB | Largest response body |
| `network/websocket/max_message_bytes` | 1 MiB | Largest WebSocket message |
| `network/tls/trusted_certificates` | empty | PEM file of certificates that HTTPS and WebSockets trust besides those Godot does |
| `native_libraries` | written by autolinking | Native library load order |

`text/font_scale`, `appearance/*`, `rendering/max_frame_wait` and `dev_server/fast_refresh`
apply at once. The rest are read when the runtime starts, which fails with an error naming a
setting that is out of range.

## GDExtension limits

React Native for Godot is the addon that `godot-react-native` installs into
`addons/react_native/`, a GDExtension for the official Godot 4.8 editor and templates. Some
behavior comes from where the extension API ends:

- The editor lists React files as scripts of a "JavaScript" language, disabled in **Attach
  Script** and the other script dialogs.
- The editor adds the bundle and its segments to exports. Other `.js` and `.ts` files ship only
  if the preset's non-resource filter names them.
- `_get_configuration_warnings` in a root's script replaces the root's own warnings.
- `set_drag_forwarding()` on a React view's control runs instead of React's handling of
  `godotDragData` and `godotDropTypes`.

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
of the project that already answers and naming the problem when another project's does. It shows
Metro's log and has **Fast Refresh**, **Restart Metro**,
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

Each root draws text, TextInput, Button and Switch with the theme it inherits: the
`RichTextLabel` font and color, the `Button` boxes and colors, and the `LineEdit`, `TextEdit`,
`CheckButton` and `ProgressBar` metrics.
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
- **`_gui_input`** needs a [`mouse_filter`](#input) other than `MOUSE_FILTER_IGNORE`, and doesn't
  see presses React claims; the root accepts them in the handler of its own `gui_input` signal,
  which connected handlers still see.
- **`_get_minimum_size`** replaces the size `fit_content` sets.
- **`_get_configuration_warnings`**: replaces the root's own warnings.

### The nodes under a root

React mounts internal controls, such as `RNViewControl` and `RNTextControl`. Being
internal, they don't appear in Create Node, and scripts can't use their names as types: use
`node.is_class("RNTextControl")` instead of `node is RNTextControl`. Two metadata keys are
meant for scripts: `_react_native_tag` (the React tag of a view's control) and
`react_native_test_id` (its `testID`, on the control that `get_native_node` would return).

## Input

A pointer press, wheel, touch or drag that React claims for a view doesn't reach the game's
`_unhandled_input`. Mouse motion always reaches the game. Native controls inside React, such as
a ScrollContainer or a LineEdit, handle events before the root accepts them.

Where no view is under the pointer, input goes on to what is behind the root: another root, a
Godot control, then the game's `_unhandled_input`. The same goes for a `box-none` view, which
only its children cover, and a `pointerEvents="none"` subtree. `box-only` keeps presses on the
view. A view that only lays out children isn't there at all, but one with a background, a
handler or a `nativeID` is, even where it draws nothing. Pointer moves reach JavaScript only
over views that listen to them or to the events derived from them.

To layer a HUD and a menu, give each a root that fills the window, in the order they draw.
Godot's own controls can go behind, between and above them:

```jsx
function Hud() {
  return (
    <View pointerEvents="box-none" style={{flex: 1, padding: 16}}>
      <HealthBar />
      <PauseButton />
    </View>
  );
}
```

A root's `mouse_filter` starts as `MOUSE_FILTER_IGNORE`. With `MOUSE_FILTER_STOP` or
`MOUSE_FILTER_PASS` the whole root is under the pointer: it hears `gui_input` and can take drops
over its empty area, and hides what is behind it from the mouse, as any Godot control does. An
open `Modal` covers its window whatever the filter is.

A tap on a touch screen may slip by up to 8 units before a ScrollView around it takes the
finger; `gui/common/default_scroll_deadzone` in the project settings changes the distance.
Godot's emulated mouse events don't reach React, so one tap is one touch.

Roots share one application: `TouchEvent.touches` lists every root's contacts and the first
contact is the primary pointer.

### Several fingers

React Native has one responder per application: while a finger holds a `Pressable` or a
`PanResponder` view, in any root, no other one answers. The responder is released when the last
touch that started inside it ends, and `PanResponder` averages the movement of every finger on
the screen. For on-screen game controls, `godot-react-native/touch` follows each finger on its own,
as Godot's `TouchScreenButton` does:

- **`TouchButton`** is pressed from the touch until that finger lifts, wherever it is by then.
  `onPressIn` and `onPressOut` report both, and `onPress` a lift over the button. `style` and
  `children` can be functions of `{pressed}`, as in `Pressable`. A mouse, `ui_accept` on a
  `focusable` one and screen readers press it too.
- **`useFinger({onStart, onMove, onEnd}, disabled)`** returns handlers to spread on a `View`. Each
  call gets `{x, y, dx, dy}`: where in the root the first finger on the view is, and how far it
  moved. `onEnd` also gets whether the touch was canceled.

A stick to hold while another finger fires:

```jsx
import {useState} from 'react';
import {View} from 'react-native';
import {TouchButton, useFinger} from 'godot-react-native/touch';

function Stick({onMove}) {
  const [thumb, setThumb] = useState({x: 0, y: 0});
  const move = (x, y) => {
    setThumb({x, y});
    onMove(x / 50, y / 50);
  };
  const finger = useFinger({
    onMove: ({dx, dy}) => {
      const scale = Math.min(1, 50 / Math.hypot(dx, dy));
      move(dx * scale, dy * scale);
    },
    onEnd: () => move(0, 0),
  });
  return (
    <View {...finger} pointerEvents="box-only" style={{width: 150, height: 150, borderRadius: 75, backgroundColor: '#ffffff33'}}>
      <View style={{margin: 50, width: 50, height: 50, borderRadius: 25, backgroundColor: 'white', transform: [{translateX: thumb.x}, {translateY: thumb.y}]}} />
    </View>
  );
}

const Controls = ({move, fire}) => (
  <View pointerEvents="box-none" style={{flex: 1, flexDirection: 'row', justifyContent: 'space-between', alignItems: 'flex-end', padding: 24}}>
    <Stick onMove={move} />
    <TouchButton onPressIn={() => fire(true)} onPressOut={() => fire(false)} style={({pressed}) => ({width: 80, height: 80, borderRadius: 40, backgroundColor: pressed ? 'red' : 'darkred'})} />
  </View>
);
```

### Gamepads and focus

Godot's `ui_*` actions move focus between focusable views, and `ui_accept`, by default Enter and
Space, presses the focused view; press and release must reach the same view.
Godot binds no gamepad button to `ui_accept`
or `ui_cancel` by default; add them in the Input Map. `nextFocusUp`/`Down`/`Left`/`Right`/
`Forward` take a view's React tag (`findNodeHandle`), and `hasTVPreferredFocus` takes focus.

React Native draws nothing on a focused view, so a game for gamepads has to. A click also
focuses a view; `useLastInputDevice` tells the two apart:

```jsx
import {useState} from 'react';
import {Pressable, StyleSheet} from 'react-native';
import {useLastInputDevice} from 'godot-react-native/input';

function MenuButton({style, ...props}) {
  const [focused, setFocused] = useState(false);
  const device = useLastInputDevice();
  const showsFocus = focused && (device === 'joypad' || device === 'keyboard');
  return (
    <Pressable
      focusable
      onFocus={() => setFocused(true)}
      onBlur={() => setFocused(false)}
      style={[styles.button, style, showsFocus && styles.focused]}
      {...props}
    />
  );
}

const styles = StyleSheet.create({
  button: {padding: 12, borderRadius: 8, backgroundColor: '#26324a'},
  focused: {outlineWidth: 3, outlineColor: '#ffd166', outlineOffset: 2},
});
```

An open `Modal` takes the focus of its root and keeps it inside. Other roots and the game's own
controls can still take focus, and clicks where they are drawn above it. `ui_cancel` pressed in the
`Modal`, by Escape or a gamepad, and Godot's back requests call its `onRequestClose` and reach
neither `BackHandler` nor the game. Closing it returns focus to the view that had it:

```jsx
<Modal transparent visible={paused} onRequestClose={() => setPaused(false)}>
  <View style={{flex: 1, justifyContent: 'center', alignItems: 'center', gap: 12}}>
    <MenuButton hasTVPreferredFocus onPress={() => setPaused(false)}>
      <Text>Resume</Text>
    </MenuButton>
    <MenuButton onPress={quitToTitle}>
      <Text>Quit to title</Text>
    </MenuButton>
  </View>
</Modal>
```

A `Modal` that opens in a hidden root takes no focus. When the root shows, only a view in it with
`hasTVPreferredFocus` does.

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
`frame_after_drain_usec` and `frame_answer_usec` for the wait, with HTTP (`http` for JavaScript,
`image_http` for images), WebSocket, Blob and display counters.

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
| `ReactNativeHost.evaluate(code)` | Evaluating JavaScript from GDScript: `await ReactNativeHost.evaluate("1 + 1")`. It returns `null` for a value that can't cross, and for a script that throws, whose error it logs |

### Values

Values crossing between JavaScript and Godot are null, booleans, finite numbers, strings
without an embedded NUL, which Godot's strings can't hold, arrays, plain records, `Uint8Array` (copied into a
`PackedByteArray`) and wrappers that `godot-react-native/values` builds:

```js
{$godot: 'int64', value: '9223372036854775807'}
{$godot: 'Color', r: 0.2, g: 0.4, b: 0.6, a: 1}   // also Vector2, Vector3, Rect2, Transform2D
{$godot: 'Object', handle: '123456789'}
```

A `Color` works wherever React Native takes a color, such as `style={{backgroundColor: tint}}`.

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
mounts a plain View. `ReactNativeHost.get_last_error()` returns the latest uncaught JavaScript error with
its stack. The game goes on after one, so each is reported.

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
`onModuleChanged(name, callback)` and `useGodotModule(name)`, which returns
`{module, value, sequence}`: what `getGodotModule()` gives, and the latest snapshot with its
number. It returns `null` while the module isn't registered.

```jsx
const scoreboard = useGodotModule('Scoreboard');
return <Button title={`${scoreboard?.value.score ?? 0}`} onPress={() => scoreboard?.module.callAsync('add', 1)} />;
```

### Messages

| Direction | Godot | JavaScript (`godot-react-native/messages`) |
|---|---|---|
| Godot to one root | `root.post_message(name, payload)` | `useGodotMessage(name, handler)` |
| Godot to the application | `ReactNativeHost.post_message(name, payload)` | `onGodotMessage(name, handler)` |
| One root to Godot | signal `root.message_received(name, payload)` | `usePostGodotMessage()(name, payload)` |
| The application to Godot | signal `ReactNativeHost.message_received(name, payload)` | `postGodotMessage(name, payload)` |

Messages arrive in order and return nothing. They can't carry Objects. A scene can post to its
root from `_ready()`: messages wait until the root's first components have run their effects,
where `useGodotMessage` starts to listen, and those for the application until the bundle and the
components of the first roots have. A component that mounts later only gets the messages posted
after that. A message for a root outside the tree is dropped with a warning.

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
`maxHealth_2`), and each event is an `on<Event>` prop. An event sends as many arguments as its
contract declares and leaves out the rest, so one without any can be an `onPress`. `build-godot` and `run-godot`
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
  applies inherited opacity twice and can't nest. A `Text` whose lines don't fit its box is cut at
  the box together with its own shadow and outline.
- **`filter`, `mixBlendMode`, `isolation: 'isolate'` and `godotMaterial`** render the subtree
  through an internal `SubViewport`. Godot maps input through it, but screen readers announce
  focus inside it as the window.
- **`opacity`** fades every view of the subtree by itself, so views that overlap show through each
  other, as on Android. To fade a panel and its contents as one picture, add
  `isolation: 'isolate'` to it; each such view draws into its own viewport.
- Transforms pivot at the view's center; skew is ignored with a one-time warning. `cursor`
  sets the Godot cursor shape, inherited where descendants use `auto`.
- Views that only lay out are flattened away, as upstream does.
- Godot starts a new draw call when the texture, the material or the clip changes. Solid
  backgrounds, borders and outlines, text and images of up to 64 × 64 pixels that Godot
  imported draw from textures React Native shares between them, so they draw together. Corners
  may be rounded, by up to 96 pixels of the screen. Boxes that are rotated, borders whose edges
  have several colors or that are dashed or dotted, gradients, shadows, distance-field, bitmap,
  LCD-antialiased and mipmapped fonts, text under `oversampling_with_scale`, color emoji and
  other images take draw calls of their own. A shader that a game sets on the Godot control of a Text or an Image sees the
  shared texture as `TEXTURE`.
  These textures hold up to 2048 × 1024 pixels in all. When they are full, new glyphs and images
  draw on their own until the textures are filled again with the images mounted under all roots
  and their text, except in views that a ScrollView leaves out of rendering. If those don't fit
  either, React Native tries again less and less often, down to about once a minute.
- An Image clips only when it could draw outside its box, and a Text only when its lines, by
  their widths and their fonts' ascents and descents, don't fit it.
- A ScrollView leaves the views it doesn't show out of rendering, along with any nodes the game
  added inside them. They stay visible to Godot, so they keep focus, input and accessibility, and
  their text draws when it first shows. A view stays rendered when React Native can't bound
  where it draws: one with a transform, and those around a native animation of one, a Godot
  scene, a Godot skin or material, or a component other than View, Text and Image.

### Godot resources on views

- `godotThemeType` picks a Theme type variation (`Panel` on a View, `RichTextLabel` on a
  Text). A View's `panel` StyleBox replaces its background and borders; a Text takes the
  font, size and color its style leaves unset.
- `godotStyleBox` names a StyleBox (for example a 9-slice `StyleBoxTexture`) that replaces
  background and borders. It is a resource path or a `Type/name` of the root's theme, such as
  `Button/normal`. It paints only; padding stays in the style.
- `godotMaterial` names a ShaderMaterial that sees the view and its children as `TEXTURE`
  (premultiplied: use `render_mode blend_premul_alpha`); `godotShaderParameters` sets its
  uniforms per view.
- `tooltip` sets `tooltip_text`.

Resources load on a loader thread and accept `res://` and `user://`. A failed load reports
`E_RESOURCE`.

### Text

A Text without a `color` takes `default_color` of the theme's `RichTextLabel`, and one without
a `fontFamily` its `normal_font`. An explicit `color: 'black'` stays black. Without a
`fontSize`, text is 14 high as everywhere in React Native, unless `godotThemeType` picks a type
with its own size. Text draws the layout the JS thread measured, with per-span colors,
decorations, shadows, line heights, ellipsis modes and `adjustsFontSizeToFit`. Selectable
`Text` mounts as `SelectableParagraph`. Fonts come from `text/font_aliases` or
`fontFamily(require('./font.woff2'))` from `godot-react-native/fonts` (TTF, OTF, WOFF, WOFF2).
Font sizes and spacing round to integers.

A View inside `Text` sits on the baseline like a word: it wraps, aligns and orders with the
text, and is hidden when an ellipsis or `numberOfLines` removes it. Copied text leaves it out.

### Native components

- **TextInput** uses Godot's `LineEdit`/`TextEdit`, which own editing, IME, undo and the
  clipboard. Prefer uncontrolled `defaultValue`; controlled `value` with `onChangeText` works.
- **ScrollView** is a `ScrollContainer`, with Tween-animated scrolling, snapping and paging.
- **Button** has the `normal` and `disabled` boxes and font colors of the theme's `Button`. A
  `color` replaces the box, with white text on it as on Android.
- **Modal** is an overlay in its window, over the panel of the theme's `AcceptDialog` unless it
  is `transparent` or has a `backdropColor`; `godot-react-native/GodotWindow` opens a real Godot
  `Window`.
- **ActivityIndicator** is an indeterminate `ProgressBar`; **Switch** is a `CheckButton`.
- **Image** loads PNG, JPEG, static WebP, base64, `res://`, `user://` and HTTP sources,
  decoding on Godot's worker pool. Identical sources share one download and cache entry,
  except HTTP sources whose headers carry `Authorization` or `Cookie`.
- `@react-native-community/slider` works over `HSlider`/`VSlider`; Godot sliders always seek
  to the click.

### Godot components

Each is the default export of its own path:

```jsx
import GodotScene from 'godot-react-native/GodotScene';

<GodotScene source="res://ui/minimap.tscn" style={{width: 200, height: 200}} />;
```

All take the props of `View` and the ones below. `?` marks an optional prop, and the value in
parentheses is its default; after an event, the parentheses hold what its `nativeEvent` carries:

| Import from `godot-react-native/` | Wraps | Props |
|---|---|---|
| `GodotScene` | A `PackedScene`, loaded on a thread. Non-Control scenes render in a `SubViewport` | `source` (a `res://` path), `onLoad?`, `onError?` (`message`) |
| `GodotProgressBar` | `ProgressBar` | `value?` (0), `minimumValue?` (0), `maximumValue?` (100), `step?` (0, continuous), `fillMode?` (`'beginToEnd'`, `'endToBegin'`, `'topToBottom'`, `'bottomToTop'`), `showPercentage?` (false) |
| `GodotTextureProgressBar` | `TextureProgressBar` | The range props of `GodotProgressBar`; `fillMode?` (`'leftToRight'`, `'rightToLeft'`, `'topToBottom'`, `'bottomToTop'`, `'clockwise'`, `'counterClockwise'`, `'bilinearLeftAndRight'`, `'bilinearTopAndBottom'`, `'clockwiseAndCounterClockwise'`); `underTexture?`, `progressTexture?` and `overTexture?` (image sources); `underTint?`, `progressTint?` and `overTint?`; `radialInitialAngle?` (0), `radialFillDegrees?` (360) and `radialCenterOffset?` (`{x, y}`); `nineSliceStretch?` (false) and `stretchMargins?` (`{left, top, right, bottom}`) |
| `GodotRichText` | `RichTextLabel` | `bbcode?`, `customEffects?` (paths of `RichTextEffect` resources), `visibleRatio?` (1), `visibleCharactersBehavior?` (`'charsBeforeShaping'`, `'charsAfterShaping'`, `'glyphsLayoutDirection'`, `'glyphsLeftToRight'`, `'glyphsRightToLeft'`), `selectionEnabled?` (false), `scrollActive?` (false), `onMetaClick?`, `onMetaHoverStarted?` and `onMetaHoverEnded?` (`meta`), `onRevealFinished?`. `GodotRichTextCommands.reveal(ref, toRatio, seconds)` types the text out |
| `GodotViewportView` | A [registered viewport](#viewports) | `viewport` (its name), `resizeMode?` (`'cover'`, `'contain'`, `'stretch'`, `'center'`, `'repeat'`), `matchSize?` (false), `forwardInput?` (false), `onLoad?`, `onError?` (`message`) |
| `GodotVideo` | `VideoStreamPlayer` | `source` (a `res://` path or a required asset), `autoplay?` (false), `paused?` (false), `loop?` (false), `volume?` (1), `bus?` (`'Master'`), `expand?` (true), `onLoad?`, `onEnd?`, `onError?` (`message`). `GodotVideoCommands` has `play(ref)` and `seek(ref, seconds)` |
| `GodotWindow` | `Window` | `title?` (`'React Native'`), `width?` (640), `height?` (480), `visible?` (true), `onShow?`, `onDismiss?`, `onRequestClose?`, `onResize?` (`width`, `height`) |

The first value listed for a prop that takes one of several is its default.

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
| fetch, XHR | Godot's `HTTPClient` on a thread of its own, at most `max_active_requests` at once: TLS, redirects, timeouts, cancellation, decompression, multipart, Blob and binary bodies. Up to that many unused connections stay open for 30 seconds, for later requests to the same server. Images download on as many connections of their own, so a slow image server never keeps a fetch waiting. Responses arrive complete, not streamed. The game never waits for a server, not even to reload or quit |
| Cookies | None automatically, as in Godot: requests send only the `Cookie` headers JavaScript sets, and `clearCookies` reports `false` |
| WebSocket | `WebSocketPeer`, text and binary, subprotocols, graceful close; no reconnect |
| Blob, FileReader | Native Blob storage released when the last wrapper closes |
| Audio | `godot-react-native/audio`: `GodotAudio.play(source, {bus, volumeDb, pitchScale})`, bus volume and mute |
| Translations | `godot-react-native/i18n`: `tr`, `trN`, `useTranslation()` over Godot's catalogs |
| AsyncStorage | `@react-native-async-storage/async-storage`, stored in `user://react_native/async_storage/`, a file for each database |
| Alerts | `Alert.alert` and per-root presenters, see [alerts](#alerts) |
| AppState, Appearance, Dimensions, PixelRatio | The application window and screen; Appearance follows `appearance/*` |
| Clipboard, Linking.openURL, Vibration, Keyboard | Godot's `DisplayServer` and `OS` where the platform provides them. `openURL` rejects paths and `file:` URLs, which could run a program |

Memory: HTTP buffers are bounded by `max_active_requests × max_body_bytes` (64 MiB by default), once
for JavaScript's requests and once for images, WebSocket buffers by 4 × `max_message_bytes`.

A decoded image counts 4 bytes per pixel towards `images/total_bytes` while it is displayed or
cached; one that its `Image` is replacing no longer counts. Images that don't fit wait, in order,
for others to go: the cache gives up its images first, and a warning says when displayed ones fill
the total. While an image waits for room, every `Image.prefetch` and `Image.getSize` that hasn't
finished fails with `E_LIMIT`, whatever its size, since no `Image` might ever go away. Of the
others, only an image that could never fit fails with `E_LIMIT`: one over `max_encoded_bytes`, or
over `max_decoded_bytes` or the total once decoded. Images downloading or waiting for their decode
hold at most about a quarter of the total, each download counting as `max_encoded_bytes`. Textures
that Godot imported load whatever the total.

HTTPS and WebSockets trust the certificates Godot does. On iOS, which lists none, Godot's bundled ones
can't be read, so with `trusted_certificates` set only that file is trusted, with a warning; a
`network/tls/certificate_bundle_override` file adds others.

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
- **LogBox** opens in its own root above every layer. Only uncaught errors open it
  unless the app calls `LogBox.ignoreAllLogs(false)`, which also shows a notification for
  each warning.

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

Packages written only in JavaScript need no setup. [Native libraries](native-libraries.md)
describes how to link the ones with a Godot part and how to write one, and
[limitations](limitations.md#packages-with-native-code) what the rest can't do.


## Android

Games run on Android 7.0 (API 24) or newer, on `arm64-v8a` and `x86_64`, from the GDExtension and the
official Godot templates. Set up [Godot's Android export](https://docs.godotengine.org/en/4.8/tutorials/export/exporting_for_android.html),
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

## macOS

Games run on Apple silicon with macOS 13 or newer and on Intel with macOS 11 or newer, as Godot's
templates do, from one universal library per target. Set up [Godot's macOS export](https://docs.godotengine.org/en/4.8/tutorials/export/exporting_for_macos.html),
and in the project turn on `rendering/textures/vram_compression/import_etc2_astc`, which
universal exports need.

The addon's libraries are signed ad hoc. The game's export signs them again with its own identity
and, for a game people download, notarizes the whole app; the addon isn't notarized by itself.
Signing with a Developer ID and notarization are untested, and so are Intel Macs.

`localhost` doesn't reach a server that listens only on IPv4, see
[limitations](limitations.md#refused-connections-on-macos-and-ios).

## iOS

Games run on iOS 15 or newer, on arm64 devices and on the simulator. Godot's simulator templates only
have x86_64 code, so Xcode builds for the simulator need `ARCHS=x86_64`, and an Apple silicon Mac
needs Rosetta and a simulator runtime that runs such apps. Godot 4.8's templates also
[don't link for the simulator](https://github.com/godotengine/godot/issues/118161) as they are: their
AccessKit only has arm64 code there. Until Godot fixes that, change the exported
`AccessKit.xcframework` before building, as `scripts/run_ios_check.py` does. Device builds aren't
affected.

1. Replace the library in its simulator folder with `lib/ios-simulator/x86_64/static/libaccesskit.a`
   from [AccessKit's 0.23.1 release](https://github.com/AccessKit/accesskit-c/releases/tag/0.23.1).
2. In its `Info.plist`, change the simulator's `SupportedArchitectures` from `arm64` to `x86_64`.

Exporting takes a Mac with Xcode 26, whose SDK Godot's templates need. Set up [Godot's iOS export](https://docs.godotengine.org/en/4.8/tutorials/export/exporting_for_ios.html),
turn on `import_etc2_astc` as for macOS, and set a project icon or the preset's 1024x1024 one,
without which the export fails. The export embeds the addon's and the native libraries'
frameworks in the Xcode project.

The checks run games only on a simulator. Builds for a device compile and link without signing, so
signing, running on an iPhone or iPad and submitting to the App Store are untested. To repeat the
checks on a Mac:

```sh
python3 scripts/run_ios_check.py
```

It uses the newest iPhone simulator that runs x86_64 apps, or the one whose identifier `IOS_SIMULATOR` holds.

## Licenses

React Native for Godot is MIT licensed ([LICENSE](../LICENSE)).
[THIRD_PARTY_NOTICES.txt](../THIRD_PARTY_NOTICES.txt) holds the licenses of everything it
ships, and every archive, the npm package and the addon include both files. The package's
Alert, Button, ExceptionsManager, TextInput, TextInputState, Modal and TextNativeComponent are whole-file copies of
React Native 0.89.1's, under its MIT license, checked against their originals by `overrides.json`. The sample fonts carry
their SIL Open Font Licenses beside them in `samples/game-ui/assets/`.
