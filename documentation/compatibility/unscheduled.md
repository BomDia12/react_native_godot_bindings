# Unscheduled work

What React Native has and Godot doesn't yet. Every `pending` row of the matrices links to its entry here.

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

## Intl

Hermes is built without its internationalization APIs, so `Intl` is not defined.

## Mobile service checks

Vibration, the virtual keyboard's events and the system's memory warnings go through Godot's own
API, and no test has run them on a phone yet.

## Web

Hermes and React Native's C++ runtime don't build for browsers, so the web needs another runtime.
