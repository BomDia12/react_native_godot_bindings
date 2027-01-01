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

## Text by language on Windows and Android

Hermes is built without Unicode data on Windows and Android. There, `localeCompare` compares character
codes, `normalize` returns the string unchanged, as `toUpperCase` and `toLowerCase` do when
any character is outside ASCII, and `toLocaleString`, `toLocaleDateString` and `toLocaleTimeString` don't format a
`Date`.

## Shadows of one platform

`shadowColor`, `shadowOffset`, `shadowOpacity` and `shadowRadius`, which React Native draws only on
iOS, and `elevation`, which it draws only on Android, are ignored. `boxShadow` draws in Godot, as it
does on both.

## Phone keyboards

Godot chooses a phone's keyboard by one type, which `keyboardType` and `inputMode` set: `number-pad`,
`decimal-pad`, `phone-pad`, `email-address`, `url` or, for `secureTextEntry`, a password. `numeric`
is `decimal-pad`, and the other types show the default keyboard. A `multiline` input always shows
Godot's multiline keyboard.

Godot has no counterpart for `returnKeyType`, `enterKeyHint`, `enablesReturnKeyAutomatically`,
`autoCapitalize`, `autoCorrect`, `autoComplete`, `spellCheck`, `textContentType`, `importantForAutofill`,
`keyboardAppearance` or `inputAccessoryViewID`, so they do nothing. The return key still submits a
single line.

## Focus of native controls

A `Switch` and the other components that wrap a Godot control keep that control's own focus mode, so
`focusable={false}` has no effect on them.

## Drags that start on a TextInput

A drag that starts on a `TextInput` selects text in Godot's `LineEdit` or `TextEdit`, as in any Godot
game, and doesn't scroll the `ScrollView` around it. On a phone, it would. Leave some space beside the
inputs of a long form, where a finger can scroll it.

## Text alignment of multiline inputs

Godot's `TextEdit` always starts its lines at the edge where the layout direction does, so `textAlign`
has no effect on a `TextInput` with `multiline`.

## Line height and case of inputs

Godot's `LineEdit` and `TextEdit` draw text as it was typed, with their font's line height, so
`lineHeight` and `textTransform` have no effect on a `TextInput`.

## Font variation settings

The `fontVariationSettings` style is ignored. A `FontVariation` resource with its own coordinates,
registered as a font family, sets the axes of a variable font.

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

## Refused connections on macOS and iOS

Godot on macOS and iOS takes a refused connection as an open one, so an address nothing listens on
fails only when it is used, and `localhost`, which tries IPv6 first, never reaches a server that
listens only on IPv4. Use `127.0.0.1` for such a server.

## Intl

Hermes is built without its internationalization APIs, so `Intl` is not defined. `toLocaleString`
ignores its locale and options: a number gets no thousands separators, and a `Date` doesn't follow
the player's language. Hermes' own `Intl` wouldn't help, as its version for Linux, Windows and
Godot's Android doesn't format numbers.

JavaScript packages do both. [`@formatjs/intl-numberformat`](https://formatjs.github.io/docs/polyfills/intl-numberformat)
defines `Intl.NumberFormat` and makes the `toLocaleString` of numbers work, and
[`dayjs`](https://day.js.org) formats dates in the player's time zone. Install the versions of FormatJS
that React Native's Babel preset compiles:

```sh
npm install @formatjs/intl-getcanonicallocales@2 @formatjs/intl-locale@4 @formatjs/intl-pluralrules@5 @formatjs/intl-numberformat@8 dayjs
```

Import them at the top of the entry file, with each language that the game has:

```js
import '@formatjs/intl-getcanonicallocales/polyfill.js';
import '@formatjs/intl-locale/polyfill.js';
import '@formatjs/intl-pluralrules/polyfill.js';
import '@formatjs/intl-pluralrules/locale-data/pt.js';
import '@formatjs/intl-numberformat/polyfill.js';
import '@formatjs/intl-numberformat/locale-data/pt.js';
import dayjs from 'dayjs';
import 'dayjs/locale/pt-br';

(1250000).toLocaleString('pt-BR'); // 1.250.000
dayjs(savedAt).locale('pt-br').format('D [de] MMMM'); // 31 de dezembro
```

In a release bundle, FormatJS takes about 450 KB and 30 KB more for each language, and `dayjs` takes
15 KB. A game that only needs separators in whole numbers can do without FormatJS:
`String(gold).replace(/\B(?=(\d{3})+$)/g, '.')`.

## Mobile service checks

Vibration, the virtual keyboard's events and the system's memory warnings go through Godot's own
API, and no test has run them on a phone yet.

## Web

No release runs in a browser. [Web](web.md) has the chosen approach, what a prototype of it measured,
and what it still needs.
