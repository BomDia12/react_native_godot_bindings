# Package compatibility

Packages written only in JavaScript run unmodified. `tests/ecosystem` installs the versions
below and drives the behavior each package exists for.

Packages with Android or iOS native code are out of scope, because their native components and
modules don't exist in Godot. They work when their authors ship a Godot implementation, which
`autolink-godot` [links](../reference.md#native-libraries); it warns about every direct
dependency that has native code and none. `@react-native-async-storage/async-storage` and
`@react-native-community/slider` are the exceptions: their native side is part of React Native
for Godot.

| ID | Surface | Status | Behavior / limitations | Implementation evidence | Test evidence |
|---|---|---|---|---|---|
| PACKAGE-ZUSTAND | `zustand` 5.1.1 | supported | Components render only for the state they select, from a press or a store change made outside React. | [screen](../../tests/ecosystem/screens/zustand.js) | [ECOSYSTEM-ZUSTAND-SMOKE](test-coverage.md) |
| PACKAGE-QUERY | `@tanstack/react-query` 5.108.9 | supported | Components share one request, a failed request retries, and a mutation refetches what it invalidates. | [screen](../../tests/ecosystem/screens/query.js) | [ECOSYSTEM-QUERY-SMOKE](test-coverage.md) |
| PACKAGE-HOOK-FORM | `react-hook-form` 7.94.0 | supported | `Controller` over `TextInput`: a failed submission focuses the invalid field, typing validates it, and a valid form submits. | [screen](../../tests/ecosystem/screens/hook_form.js) | [ECOSYSTEM-HOOK-FORM-SMOKE](test-coverage.md) |
| PACKAGE-I18NEXT | `react-i18next` 18.0.4 | supported | Interpolation, plurals with three forms, `Trans` with nested `Text`, and a language change at runtime, with `i18next` 27.2.16. Plurals need the `intl-pluralrules` 1.3.1 polyfill; version 2 of it and i18next's number, date and list formats need [`Intl`](apis.md), which doesn't exist here. | [screen](../../tests/ecosystem/screens/i18next.js) | [ECOSYSTEM-I18NEXT-SMOKE](test-coverage.md) |
| PACKAGE-NAVIGATION | `@react-navigation/native` 7.5.5 | supported | A custom navigator on `StackRouter`: parameters, options, focus effects, and Godot's back request leaving a screen. The ready-made stack, tab and drawer navigators need packages with native code. | [screen](../../tests/ecosystem/screens/navigation.js) | [ECOSYSTEM-NAVIGATION-SMOKE](test-coverage.md) |
| PACKAGE-ROUTER | `react-router-native` 6.30.6 | supported | `Link`, nested routes, path and search parameters, and going back. `useAndroidBackButton`, `useHardwareBackButton` and `useDeepLinking` call `removeEventListener` functions that React Native no longer has. | [screen](../../tests/ecosystem/screens/router.js) | [ECOSYSTEM-ROUTER-SMOKE](test-coverage.md) |
| PACKAGE-FLASH-LIST | `@shopify/flash-list` 2.3.3 | supported | Rows of three heights lay out from their measured sizes, wheel scrolling recycles mounted rows, and `scrollToIndex` reaches row 900 of 1,000. | [screen](../../tests/ecosystem/screens/flash_list.js) | [ECOSYSTEM-FLASH-LIST-SMOKE](test-coverage.md) |
| PACKAGE-LEGEND-LIST | `@legendapp/list` 3.10.0 | supported | Rows of three heights with recycling, `scrollToIndex`, rows added above without moving the visible ones, and `onEndReached`. Import it from `@legendapp/list/react-native`. | [screen](../../tests/ecosystem/screens/legend_list.js) | [ECOSYSTEM-LEGEND-LIST-SMOKE](test-coverage.md) |
| PACKAGE-STYLED-COMPONENTS | `styled-components` 6.7.0 | supported | `styled-components/native`: CSS sizes, padding, colors and fonts, styles that depend on props, `attrs`, and a theme change at runtime. | [screen](../../tests/ecosystem/screens/styled_components.js) | [ECOSYSTEM-STYLED-COMPONENTS-SMOKE](test-coverage.md) |
| PACKAGE-ANIMATABLE | `react-native-animatable` 1.4.0 | supported | A declarative animation with its callbacks, an imperative one that resolves when it ends, and a style transition. | [screen](../../tests/ecosystem/screens/animatable.js) | [ECOSYSTEM-ANIMATABLE-SMOKE](test-coverage.md) |
| PACKAGE-TOAST-MESSAGE | `react-native-toast-message` 2.5.2 | supported | A toast slides in, hides after `visibilityTime`, receives a press, and leaves with a swipe. | [screen](../../tests/ecosystem/screens/toast_message.js) | [ECOSYSTEM-TOAST-MESSAGE-SMOKE](test-coverage.md) |
| PACKAGE-CALENDARS | `react-native-calendars` 1.1314.0 | supported | `Calendar`: selecting and marking a day, `minDate`, the month arrows and swiping between months. | [screen](../../tests/ecosystem/screens/calendars.js) | [ECOSYSTEM-CALENDARS-SMOKE](test-coverage.md) |
