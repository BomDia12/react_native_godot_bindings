# JavaScript and Godot interop

JavaScript runs on React Native's JS thread and Godot runs on the main thread. Godot
TurboModules (`GodotScene`, `GodotAlert`, the application, network and image modules, and
[library](autolinking.md) modules such as `ExampleScene`) are implemented in C++ against
codegen'd specs, so React Native checks their argument and result types. Values that Godot scripts declare at runtime cross
through one schema-driven codec, which either converts a value completely or reports a
structured error; it never truncates, stringifies an unknown value, or silently
substitutes null.

## Threads and synchronous calls

TurboModule methods run on the JS thread. A method that needs Godot posts its work to
the main thread. Synchronous methods, such as `GodotScene.call`, block the JS thread until
that work finishes and then convert the result on the JS thread; asynchronous methods
return a Promise that settles later. The main thread never waits for JavaScript. Once the
host shuts down or a reload retires a runtime, that runtime's pending and new
synchronous calls fail with `E_CANCELLED`, and its queued Godot work is discarded. Nodes and scene-owned resources are only touched on the main thread; the
JS thread uses only `FileAccess`, `ResourceLoader`, `TextServer` and fonts, which it
loads and varies itself.

The main thread answers synchronous calls at two points of each frame: when the scene tree
processes (`SceneTree.process_frame`), and once every node has processed, from an internal node
that processes last (priority 2147483647, at the back of the root). Nodes in a main-thread
process group with a later `process_thread_group_order` still process after it. A call made
while the game processes its frame is answered in that frame. Godot flushes its message queue
right after, so the redraws, size updates and container sorts that mounting queued run before
the frame draws. Work that Godot runs after nodes process, such as timers, tweens and deferred
calls, and a call made while Godot renders or waits for the display, are answered when the next
frame starts. When a frame period paces the loop, a frame waits for the React work it started
before Godot draws it (see [Godot platform](godot-platform.md#threads-and-surfaces)), and a
call made during that wait is answered at once. During the wait, Godot's own deferred calls
don't run, so a synchronous call sees each control's position, size and properties as set but
not its queued redraws or sorts. A call made after the wait stopped waits for the next frame's
drain. A draw that game code forces with `RenderingServer.force_draw()` answers nothing, so
React Native mounts no views in the middle of it. Frames that don't draw, such as in headless
runs, behind a hidden window, or in low-processor mode with nothing changed, have both points.

React Native makes no synchronous call into Godot on its own: text measurement builds its
fonts on the JS thread, and `useGodotScene`, `withGodotContract` and `useGodotModule`
receive their snapshots with change events (see [Snapshots](#snapshots)). These calls
stay synchronous because they read live engine state on demand, and each can wait up to a
frame:

- `GodotScene.call`, `callModule`, `getBinding`, `read`, `getModule` and `readModule`;
- `GodotHost.getRootState`;
- the `GodotInput` and `GodotAudio` getters;
- `Image.queryCache`;
- measuring `GodotRichText`, because `RichTextLabel` shapes text only inside the scene
  tree.

Prefer `callAsync` and the hooks where the answer can arrive later.

`ReactNativeHost.evaluate(code)` evaluates JavaScript from Godot without blocking. It
returns a signal that completes with the converted result:

```gdscript
var count = await ReactNativeHost.evaluate("globalThis.counter")
```

## Values

Supported values are null, booleans, finite numbers, safe integers, strings without an
embedded NUL, arrays, plain records, and `Uint8Array`. Typed wrappers represent `int64`,
`Color`, `Vector2`, `Vector3`, `Rect2`, `Transform2D` and registered objects.
`react-native-godot/values` builds them. `Uint8Array` uses its actual byte offset and
length and is copied into independent `PackedByteArray` storage. Full-range integers use
a canonical signed decimal wrapper:

```js
{$godot: 'int64', value: '9223372036854775807'}
```

`INTEGER` schemas accept values from -9,007,199,254,740,991 through
9,007,199,254,740,991. Use an `INT64` schema for larger signed 64-bit values. Without a
schema, exact safe JavaScript integers become Godot integers; other finite numbers,
including negative zero, stay floating point.

Functions, symbols, BigInt, sparse arrays, class instances, HostObjects, cycles,
non-finite numbers, unsafe integers, unknown wrappers and unsupported Variant kinds are
rejected. Each conversion has these limits, which Project Settings set:

| Setting | Default | Limit |
|---|---|---|
| `react_native/interop/max_depth` | 32 | container levels |
| `react_native/interop/max_container_entries` | 4,096 | fields or elements in one container |
| `react_native/interop/max_visited_values` | 65,536 | values in one conversion |
| `react_native/interop/max_payload_bytes` | 16 MiB | aggregate UTF-8 and binary payload |

A value over a limit fails the whole conversion with `E_LIMIT` and the path where it
broke, such as `value[3999].name`. Nothing is truncated. Initial properties are checked
against the same limits; a property over one is left out with an `E_LIMIT` error.

## Snapshots

A root's or module's snapshot reaches JavaScript with its change events. The hooks watch
the scope with `watch(rootTag)` or `watchModule(name)`, which posts to the main thread and
returns at once. Godot then reads the snapshot at the main thread's next answer after the
binding changed (see [threads](#threads-and-synchronous-calls)), so a signal emitted in
`_process` or `_physics_process` reaches React that frame, one emitted from a timer, a
tween or a deferred call reaches it the next frame, and a burst of signals costs one
snapshot. Each such read
arrives as a change whose `event` is `"snapshot"` and whose `snapshot` holds `sequence`
and `payload`, or `error` when the snapshot couldn't be read. The hooks return `null` until
the first snapshot arrives, which is one render after mounting.

Every hook and `onChanged` callback in a runtime shares one subscription to these changes,
so each change is converted for JavaScript once and routed to its root or module. A scope
is watched once however many hooks follow it, and a hook that starts watching a scope
another hook already follows gets its latest snapshot in a microtask, after subscribing
returns. Signal events reach JavaScript only while something listens to their scope with
`onChanged` or `onModuleChanged`, which post `listen(rootTag)` or `listenModule(name)` to
the main thread. They arrive as they are emitted from the frame in which the main thread
handles that call, and a watched scope's next snapshot carries any change made before.

## Errors

Godot errors reach JavaScript as thrown errors or Promise rejections with a `code` and
`message`. Stable codes are `E_VALIDATION`, `E_UNSUPPORTED`, `E_STALE_HANDLE`,
`E_OBJECT_GONE`, `E_CANCELLED`, `E_NATIVE` and `E_LIMIT`. A component name without a
Godot view prints `E_UNKNOWN_COMPONENT` to the Godot log once and mounts a plain View.
JavaScript errors and unhandled Promise rejections follow upstream React Native's error
handling; the host prints them and `ReactNativeHost.get_last_error()` returns the latest.

## Objects

JavaScript never supplies an ObjectID. Native code registers an existing Godot object
under a capability and returns an opaque handle that belongs to one root. Resolution
checks the root, the capability and the object's current lifetime on the main thread.
Destroying the object or stopping the root revokes its handles.

## Script capability resources

Attach an `RNSceneBinding` Resource with `root.attach_scene_binding(target, resource)`.
It returns an empty Dictionary on success or an error Dictionary; attachment is atomic.
Exported fields are `capability`, positive `schema_version`, `snapshot_method`,
`snapshot_schema`, `commands`, and `signals`. GDScript and `.tres` resources use the
same validated grammar. The target may precede tree entry; its binding is ready once
it is live inside the SceneTree. Leaving the tree/death/rebinding revokes old handles.

Value schemas are Dictionaries with a `type`: `void`, `dynamic`, `null`, `boolean`,
`number`, `integer`, `string`, `array`, `record`, `Uint8Array`, `int64`, `Color`,
`Vector2`, `Vector3`, `Rect2`, `Transform2D` or `Object`. `nullable` is
optional. Array schemas require `element`; records require `fields`, default to closed,
and can set `closed=false`. Record fields allow `optional` and a validated `default`.
Object schemas require a capability; Rect2 can allow negative size explicitly.
Unknown/misplaced options, cycles and structural/payload overflow fail before use.

Commands map a public name to `{method, mode, arguments, result}`. `mode` is `sync` or
`queued`. Ordered arguments use `{name, value, optional?, nullable?, default?}`;
omitted trailing arguments can use native script defaults. Required arguments must
precede optional/defaulted arguments. Nullable primitive and collection parameters
require untyped `Variant` script parameters; Object parameters may accept null. Signals map a native signal
to `{event, arguments, payload}`: argument names zip to a record payload. A name that both the
script and `add_user_signal()` declare is checked against the script's declaration. Methods,
arity, typed signatures, defaults and mapped signal fields are checked on attachment;
arguments/returns/emitted values are checked on every call. Only declared public methods
are callable; there is no unrestricted reflection from JS. Object-typed arguments
resolve their opaque handles against the calling root and declared capability
before invocation. Object results, snapshot fields and signal fields are registered
and returned as `{$godot: 'Object', handle}` wrappers, including declared array/record
fields and nullable values. Declared `int64` results preserve their decimal-string
wrappers through the scene response envelope. Godot retains ownership of the objects; destroyed objects
fail resolution and stopping the root invalidates their handles.

`react-native-godot/scene` exports `getBinding`, `read`, `call`, `callAsync`, `onChanged`
and `useGodotScene(rootTag)`; each takes the root tag of the calling surface. Responses
carry `ready`, an opaque `binding` handle, a monotonic `sequence`, `event`, `payload`,
`capability` and `schemaVersion`. `onChanged` delivers each change once. The hook waits
for readiness, re-reads the snapshot on later sequences and removes its subscription on
cleanup. Handles cannot cross roots. Scene calls run on Godot's main thread; a call that
reloads a root takes effect on the next frame.

A root whose component has a [contract](component-contracts.md) is its own binding:
`attach_scene_binding` fails on it with `E_VALIDATION`. Contract events are commands that
emit a signal instead of calling a method, and are always queued.

## Application modules

A module is a GDScript object, such as an autoload, that every root can use. It is declared
with the same `RNSceneBinding` grammar as a root's binding:

```gdscript
func _ready() -> void:
	var error := ReactNativeHost.register_module("Scoreboard", self, preload("res://scoreboard_binding.tres"))
	assert(error.is_empty(), str(error))
```

`register_module(name, target, binding)` returns an empty Dictionary or an error Dictionary,
and replaces an earlier module of the same name. `unregister_module(name)` removes it.
Modules belong to `ReactNativeHost`, not to a runtime, so they survive hard reloads.
Object handles a module returns belong to the module rather than to a root: any root can
use them, and they are revoked when the module is replaced or unregistered.

`react-native-godot/modules` exports `getGodotModule(name)`, which returns
`{ready, read(), call(command, ...args), callAsync(command, ...args), onChanged(callback)}`,
`onModuleChanged(name, callback)`, and `useGodotModule(name)`, which returns
`{module, value, sequence}` or `null` while the module isn't registered. Module changes carry
`module` instead of `rootTag`. Subscribing with `onModuleChanged` connects Godot to the
module's signals once the main thread handles it, as asking for the module does. A module
registered again needs a fresh `getGodotModule()`.

## Viewports

`ReactNativeHost.register_viewport(name, viewport)` gives a `SubViewport` a name that
`GodotViewportView` shows, and `unregister_viewport(name)` removes it. JavaScript only ever
holds the name. Names belong to the host, so they survive hard reloads, and views follow a
name to whichever viewport it means next. The `viewport_changed(name)` signal reports both.

## Drag data

A drag from a React view hands Godot a Dictionary with a `type` String and the other fields
of `godotDragData`, converted as the [values](#values) above are, including the Color and
Vector wrappers. Payloads holding Objects are rejected, as messages reject them. GDScript
controls read these Dictionaries in `_can_drop_data` and `_drop_data`. A GDScript control's
`_get_drag_data` that returns a Dictionary with a `type` drops onto React views the same way.
Callables a game sets on a React view's control with `set_drag_forwarding()` run in a different
order in each build. In the engine module, the drag and can-drop callables run only where the
view has no `godotDragData` or `godotDropTypes`, and the drop callable never runs. In the
GDExtension, Godot calls them instead of React's handling, as it does for its own controls.

## Messages

Messages carry any value the codec carries, without a schema:

| Direction | Godot | JavaScript (`react-native-godot/messages`) |
|---|---|---|
| Godot to one root | `root.post_message(name, payload)` | `useGodotMessage(name, handler)`, or `onGodotMessage(name, handler, rootTag)` |
| Godot to the application | `ReactNativeHost.post_message(name, payload)` | `onGodotMessage(name, handler)` |
| one root to Godot | signal `root.message_received(name, payload)` | `usePostGodotMessage()(name, payload)`, or `postGodotMessage(name, payload, rootTag)` |
| the application to Godot | signal `ReactNativeHost.message_received(name, payload)` | `postGodotMessage(name, payload)` |

`useGodotMessage` and `usePostGodotMessage` address the root the component renders in.
Messages arrive in order and return nothing. JavaScript posts reach Godot on the main thread
on the next frame. A message for a root that isn't running is dropped with a warning, and
a payload holding an Object is dropped with an error, because Objects need a declared
capability. For the same reason, `postGodotMessage` throws `E_VALIDATION` for a payload
holding an Object wrapper.

## Binary and network ownership

Strings reject embedded NUL. Networking text uses byte transport, preserving NUL and
replacing lone UTF-16 surrogates or malformed UTF-8 with U+FFFD. Blobs live in the native
Blob service and follow upstream `BlobManager` ownership: native backing is released
after the last wrapper closes and its garbage collector notification drains on the main
thread. Native HTTP or WebSocket readers keep their own pins. As on iOS, an object URL
names a Blob range and holds no reference: `fetch` fails once the Blob is closed, and
`URL.revokeObjectURL` does nothing.

HTTPRequest nodes are lazy, bounded, always processing and shared by fetch/XHR/images.
A lease moves through IDLE → LEASED → DRAINING; cancellation releases no slot until the
old native completion/deferred drain barrier. Queue timeout includes waiting time;
zero means no caller deadline. Blob response descriptors preserve the case-insensitive
Content-Type response header; object URL responses carry no Content-Type. Metadata and data delivery share a response ownership
guard: listener failures release storage unless a Blob descriptor was successfully
handed off. Response headers use a prototype-free record, preserving names such as
`constructor` and `__proto__`; duplicate field names merge case-insensitively
under the first spelling. Image cancellation reports immediate release only for
queued work; active cancellation still completes its reservation. Credentials isolate
image cache/deduplication; no-store/no-cache stays uncacheable. Redirect hops apply cookies
and final URLs; query-only/fragment/relative references retain the current URL context
and normalize literal dot segments. Cross-origin sensitive headers are removed. Cookies are bounded and
in-memory and host-only. Set-Cookie headers with any Domain attribute are rejected;
parent-domain and public-suffix cookies are outside this subset. Path, Secure and expiry
rules still apply. Secure cookie prefixes are checked case-insensitively before
replacement: `__Secure-` requires Secure over HTTPS, and `__Host-` additionally requires
an explicit `Path=/` and no Domain attribute, following the
[cookie-prefix requirements](https://datatracker.ietf.org/doc/draft-ietf-httpbis-rfc6265bis/16/#section-5.6).
Ordinary Secure cookies also reject insecure replacement, deletion and child-path
overlays, using the asymmetric path/domain matching rules in the same specification.
Expired Secure entries do not block a new cookie. Oversized replacement values are
ignored before erasing an existing cookie; explicit expiry still deletes it. There is no browser persistence.

HTTPRequest uses Godot worker threads, bounded by the active request limit. Network
progress continues independently of render FPS. Completion callbacks are deferred onto
the main thread, and cancellation joins the worker before the lease drains.
`ReactNativeHost.get_service_stats()` reports pool and Blob usage.

WebSocketPeer owns protocol framing/TLS. Polling continues through CLOSING, with limits
on peers, messages, queues, retained bytes and packets delivered per frame. A message can
overshoot the per-frame byte target once so a legal packet cannot starve. Normal close,
failure, cancellation and generation reset release native peers once.
A socket reports open before its first message. Handshake, connect and packet failures
report `websocketFailed` once and release the peer. If a Blob-mode message cannot
allocate its binary backing, the socket fails the same way.

## Editor service limits

Limits below live under `react_native/`, expose editor ranges and are immutable per
generation. Invalid types/ranges, HTTP idle > active, or HTTP body > aggregate buffer
limits fail startup. A zero HTTP wait
queue permits immediate leases only; zero idle retires every completed node. Zero cookie
limits disable storage.

| Setting suffix | Default |
|---|---|
| network/http/max_active_requests / max_idle_requests / max_queued_requests | 8 / 2 / 128 |
| network/http/max_body_bytes / max_buffered_bytes / max_redirects | 8 MiB / 32 MiB / 8 |
| network/cookies/max_entries / max_bytes | 256 / 256 KiB |
| network/websocket/max_message_bytes / max_queued_packets / max_buffered_bytes | 1 MiB / 256 / 4 MiB |
| network/websocket/packets_per_frame / close_timeout_ms | 64 / 2000 |
| binary/max_blob_bytes | 32 MiB |
| appearance/color_scheme / follow_system | light / false |
| text/font_scale | 1.0 (changes apply at runtime) |
| network/tls/trusted_certificates | empty |

WebSocket message settings reserve codec envelope headroom below 16 MiB. Existing
image cache/decode/total ceilings and font aliases remain separate generation snapshots;
HTTP reservations account for image requests without taking ownership of image caches.
