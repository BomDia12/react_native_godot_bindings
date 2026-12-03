# Platform compatibility

| ID | Surface | Status | Behavior / limitations | Implementation evidence | Test evidence |
|---|---|---|---|---|---|
| PLATFORM-LINUX-EDITOR | `Linux editor` | supported | Pinned Godot editor and external module build in CI, with the example library's native module autolinked. `react-native build-godot-editor` builds the same editor for a project's linked native modules. | [workflow](../../.github/workflows/linux-baseline.yml) | [BASELINE-BUILD](test-coverage.md) |
| PLATFORM-LINUX-HEADLESS | `Linux headless` | supported | Runs renderer regressions, the retained upstream gallery and the script-authoritative game without a display server. Native Linux display behavior has a separate Xvfb/software OpenGL gate; OS IME candidates remain unverified. | [smoke runner](../../scripts/run_smoke_tests.py) | [BASELINE-SMOKE](test-coverage.md), [COMPONENT-CONTRACTS](test-coverage.md), [COMPONENT-DISPLAY](test-coverage.md) |
| PLATFORM-BYTECODE | `Release bundles` | supported | Release bundles and segments, including the editor's export builds, compile to Hermes bytecode with the `hermes-compiler` that `react-native` installs, whose bytecode version the module's Hermes runs. Development bundles stay JavaScript. | [bundle builder](../../packages/react-native-godot/cli/build.cjs), [compiler](../../packages/react-native-godot/cli/hermes.cjs) | [BYTECODE-BUILD](test-coverage.md) |
| PLATFORM-METRO-ANDROID | `Godot Metro compatibility path` | adapted for Godot | The tested Linux Godot path builds and consumes the Godot-targeted Metro bundle (`--platform godot`) and decodes explicit RGBA colors; this is a Godot adaptation, not an Android export. | [Metro config](../../packages/react-native-godot/metro.cjs), [bundle builder](../../packages/react-native-godot/cli/build.cjs), [smoke runner](../../scripts/run_smoke_tests.py) | [BASELINE-SMOKE](test-coverage.md), [JS-ADAPTER-UNIT](test-coverage.md) |
| PLATFORM-WINDOWS | `Windows` | pending | Not built or tested. | none | none |
| PLATFORM-MACOS | `macOS` | pending | Not built or tested. | none | none |
| PLATFORM-IOS | `iOS` | pending | Not built or tested. | none | none |
| PLATFORM-ANDROID | `Android` | partially supported | The arm64 `template_release` library compiles and links with the module and static Hermes on every merge to `main`. Packaging, exporting and running it are pending. | [release workflow](../../.github/workflows/_linux-release-build.yml) | Android job exit status |
| PLATFORM-WEB | `Web` | pending | Requires a separate platform strategy. | none | none |
