# Limitations

What doesn't work in Godot. Every `pending` row of the [compatibility matrices](compatibility/README.md)
links to its entry here.

## Packages with native code

Packages written only in JavaScript run unmodified, and the [package matrix](compatibility/ecosystem.md)
lists the tested ones. The native components and modules of packages with Android or iOS native
code don't exist in Godot. Such a package works when its authors ship a Godot implementation,
which `autolink-godot` [links](native-libraries.md); it warns about every direct dependency that
has native code and none. `@react-native-async-storage/async-storage` and
`@react-native-community/slider` are the exceptions: their native side is part of React Native for
Godot.

## 3D transforms and rendering

`perspective`, `rotateX`, `rotateY`, `translateZ` and `scaleZ` need geometry, clipping and input
mapping that a Godot `Control` doesn't have.

## Skew transforms

`skewX` and `skewY` have no equivalent in a Godot `Control`'s transform.

## RefreshControl

No Godot control shows a refresh indicator when a `ScrollView` is pulled past its start.

## autoscrollToTopThreshold

`maintainVisibleContentPosition` keeps the first visible child in place and never scrolls to the start
when new rows appear near it.

## Modal animations

`Modal` appears and disappears at once, whatever its `animationType`.

## StatusBar

Godot has no API for the color, style or visibility of a phone's status bar.

## Share

Godot has no API for the system's share sheet.

## Deep links

Godot doesn't tell a game which URL opened it, so `Linking` has no initial URL and no `url` events.

## Incremental XHR responses

A response reaches JavaScript whole, without progress events or partial `responseText`.

## Refused connections on Windows

Godot on Windows reports that nothing listens on a port only when its connect timeout runs out,
after 30 seconds, where other systems report it at once. `fetch` and WebSockets fail that late, and
`localhost` first tries IPv6. `network/limits/tcp/connect_timeout_seconds` in the project settings
shortens it.

## Intl

Hermes is built without its internationalization APIs, so `Intl` is not defined.

## Mobile service checks

Vibration, the virtual keyboard's events and the system's memory warnings go through Godot's own
API, and no test has run them on a phone yet.

## Web

Games [export for the web](web.md) with a library you build yourself. In a browser:

- `fetch` often fails or never answers, because Godot's web `HTTPClient` loses responses that are
  polled off the main thread.
- A write to `AsyncStorage` can be missing after the page reloads: replacing its file from a worker
  thread can make Godot's copy to the browser's IndexedDB fail, and Godot doesn't retry it.
- [Native libraries](native-libraries.md) don't load.
- `toUpperCase`, `toLowerCase` and `normalize` leave characters outside ASCII unchanged, and dates
  have no localized format.
- Hermes has no sampling profiler.
- Sound starts after the player's first click or key press, as in every web game.
