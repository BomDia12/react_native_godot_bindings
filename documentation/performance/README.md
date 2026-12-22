# Performance

This page sets the performance budgets that changes to React Native for Godot are checked
against, and describes the tools for measuring a game.

## The HUD comparison

`samples/hud-comparison` plays one game three ways on the same optimized `template_release`:
with no HUD (A), with a HUD written in GDScript and Godot controls (B), and with the same HUD
written in React Native (C). B's theme, [`godot_hud_theme.tres`](../../samples/hud-comparison/godot_hud_theme.tres),
draws the React Native HUD's flat colors and spacing, so both HUDs draw the same picture. One
scripted scenario drives every arm with the same input, and one probe measures frame times, CPU,
memory, input latency, startup and draw calls. The protocol in
[`protocol.json`](../../samples/hud-comparison/protocol.json) and the analysis in
[`analyze.py`](../../scripts/hud_comparison/analyze.py) are fixed before a campaign runs.

The verdicts compare C with B by slot, with an exact one-sided Wilcoxon signed-rank test of
each measure's non-inferiority margin, Hodges–Lehmann estimates and intervals, and Holm's
adjustment across the secondary measures.

Parity runs every arm once and stops the campaign unless the world's state matches in every arm
and each HUD shows it at five checkpoints. At each checkpoint the scenario draws one frame without
input and saves it at a quarter of its size; a pixel differs when a channel differs by more than
16 of 255, and each HUD's frame may differ from B's in at most 1% of its pixels. A frame without
the HUD differs from B's in about a quarter of its pixels, and C's from B's in under 0.4%, where Godot's scroll bar beside the list is wider than React
Native's scroll indicator.
`artifacts/hud-comparison/parity/` keeps the frames as PNGs beside `parity.json`, which records
each frame's share of differing pixels.

Campaigns write their runs into `artifacts/hud-comparison/campaigns/<name>/`, which isn't
committed. A published campaign commits only its `report.md`, `report.html`, `report.json`,
`parity.json` and `exports.json`.

### On the GDExtension

[`hud-comparison-gdextension/`](hud-comparison-gdextension/report.md) holds the latest campaign,
run on the [GDExtension build](../../README.md#gdextension-build) under gamescope: A, B and C
exported by the official Godot 4.7.2 editor onto its official release template, C with React
Native's GDExtension. All 72 runs were valid, none redone, and C's checkpoint frames differed from
B's in at most 0.37% of their pixels.

| Measure | B (GDScript) | C (React Native) | C − B |
|---|---|---|---|
| p95 frame time (primary) | 0.891 ms | 0.816 ms | −10.0% (−12.6 to −5.5) |
| median frame time | 0.718 ms | 0.622 ms | −13.4% (−13.8 to −13.1) |
| p99 frame time | 1.15 ms | 1.10 ms | −6.6% (−10.4 to −4.9) |
| share of long frames | 0 | 0 | 0 (0 to 0) |
| process CPU | 55.7 ms/s | 54.1 ms/s | −2.9% (−3.5 to −2.5) |
| main-thread CPU | 42.9 ms/s | 38.2 ms/s | −10.9% (−11.5 to −10.4) |
| median input latency | 1.03 ms | 1.68 ms | +0.66 ms (0.64 to 0.68) |
| peak RSS | 210 MB | 253 MB | +42.8 MB (42.7 to 42.8) |
| startup | 680 ms | 710 ms | +30 ms (10 to 35) |
| draw calls | 159 | 110 | −49 in every slot |

Each C − B cell is the Hodges–Lehmann estimate across slots, with its 95% interval; every verdict
is non-inferior.

```sh
scripts/fetch_godot_release.sh
scripts/build_extension.sh template_release
scripts/build_extension.sh editor
python3 scripts/hud_comparison/export.py --extension extension/bin
python3 scripts/hud_comparison/run.py --extension parity
python3 scripts/hud_comparison/run.py --output gamescope --extension campaign gdextension
C=artifacts/hud-comparison/campaigns/gdextension
python3 scripts/hud_comparison/analyze.py $C --exports $C/exports.json
```

### A long list

[`protocol-stress.json`](../../samples/hud-comparison/protocol-stress.json) runs the same arms
with 1,000 inventory rows instead of 100, passing `--rows=1000` to every run, where both HUDs
build every row. Its analysis is descriptive: Hodges–Lehmann estimates and intervals of C − B,
C − A and B − A, with no margins or verdicts.
[`hud-comparison-stress/`](hud-comparison-stress/report.md) holds its latest campaign, run like the
one above; all 72 runs were valid.

| Measure | B (GDScript) | C (React Native) | C − B |
|---|---|---|---|
| p95 frame time | 1.32 ms | 1.37 ms | +4.2% (3.0 to 6.7) |
| median frame time | 1.10 ms | 0.903 ms | −18.3% (−18.4 to −18.1) |
| p99 frame time | 3.16 ms | 3.65 ms | +16.2% (14.5 to 22.3) |
| share of long frames | 0 | 0 | 0 (0 to 0.0001) |
| process CPU | 83.1 ms/s | 84.3 ms/s | +1.4% (1.1 to 2.0) |
| main-thread CPU | 70.6 ms/s | 60.2 ms/s | −14.6% (−14.9 to −14.1) |
| median input latency | 2.42 ms | 3.28 ms | +0.85 ms (0.83 to 1.01) |
| peak RSS | 289 MB | 368 MB | +78.9 MB (78.5 to 79.0) |
| startup | 930 ms | 1,010 ms | +85 ms (75 to 105) |
| draw calls | 159 | 110 | −49 in every slot |

```sh
P=samples/hud-comparison/protocol-stress.json
python3 scripts/hud_comparison/run.py --protocol $P --extension parity
python3 scripts/hud_comparison/run.py --output gamescope --protocol $P --extension campaign stress
S=artifacts/hud-comparison/campaigns/stress
python3 scripts/hud_comparison/analyze.py $S --protocol $P --exports $S/exports.json
```

### godot-react-ui

[`protocol-react-ui.json`](../../samples/hud-comparison/protocol-react-ui.json) adds arm D, the
same HUD written with [godot-react-ui](https://github.com/BreakaClub/godot-react-ui) 0.11.0, which
draws one `ReactUiRoot` from React components that read the world from JavaScript on GodotJS. D
needs GodotJS's engine module, so it runs on a GodotJS release template beside A and B on that
template (A-js and B-js), while A, B and C run on this project's. Six exports share each slot in a
Williams design, and the analysis is descriptive. D − C compares each HUD's change from the
GDScript HUD on its own template, so the templates' own difference cancels. D runs JavaScript on
the main thread and C on its own, so process CPU (M5) is the CPU comparison, and main-thread CPU
(M6) counts D's JavaScript but not C's.

GodotJS publishes no build for Godot 4.7, so
[`build_godotjs.sh`](../../scripts/hud_comparison/build_godotjs.sh) compiles the template and
the editor that exports to it into `artifacts/`, from `GODOT_COMMIT` and the GodotJS commit and
patches godot-react-ui qualifies. V8 and godot-react-ui's native library are downloaded prebuilt.
One more GodotJS patch,
[`godotjs_patches/`](../../scripts/hud_comparison/godotjs_patches/), reads a GDExtension method's
argument types from its `PropertyInfo` in release builds, where Godot leaves them empty; without
it, D's first call into `ReactUiRoot` crashes a release template.

```sh
scripts/hud_comparison/build_godotjs.sh
python3 scripts/hud_comparison/export.py --only A B C check A-js B-js D check-js
P=samples/hud-comparison/protocol-react-ui.json
python3 scripts/hud_comparison/run.py --protocol $P parity
python3 scripts/hud_comparison/run.py self-check
python3 scripts/hud_comparison/run.py self-check --export check-js
python3 scripts/hud_comparison/run.py --output gamescope --protocol $P campaign react-ui --no-control
python3 scripts/hud_comparison/analyze.py artifacts/hud-comparison/campaigns/react-ui --protocol $P
```

## Budgets

| Quantity | Budget |
|---|---|
| p95 frame time of C over A, as a log ratio (unlimited lane) | 1.190 |
| share of long frames of C over A (presented lane) | 0.00069 |
| median input latency of C | 17.57 ms |
| peak RSS of C | 90.1 MB over A |
| startup of C | 75 ms over A |
| p95 commit, layout and mount durations | 0.0501, 0.0437 and 0.0497 ms |
| draw calls of C | 110 |

[`budgets.json`](budgets.json) holds the exact values that `run.py check-budgets` reads.
Budgets are regression baselines on the reference machine, not targets. A check runs four
slots of both lanes and compares the median of each budgeted quantity over them with its
budget, which is the `1 − 0.025 / 8` percentile of 10,000 four-slot medians resampled from the
valid slots of the build the budgets come from. A failing quantity is checked once more with
four new slots and fails only if it exceeds its budget again. Draw calls fail at once when any
slot exceeds theirs, and so does a check in which no valid slot measured a budgeted quantity,
as when a hidden window stops drawing. C issues the same draw calls on a display and under
gamescope, so the budget holds for every output.

Pull requests that change the JS-thread split, layout, value conversion or mounting record the
output of a check in their description, as they record negative controls:

```sh
python3 scripts/hud_comparison/export.py            # stage and export the arms
python3 scripts/hud_comparison/run.py check-budgets
```

Changes to the GDExtension record the same check on it, with the same budgets, as each arm
there is compared with A on the official engine:

```sh
python3 scripts/hud_comparison/export.py --extension extension/bin
python3 scripts/hud_comparison/run.py --extension parity
python3 scripts/hud_comparison/run.py --extension check-budgets
```

A check also prints two quantities that have no budget yet. M16 is the share of presented-lane
frame intervals longer than 1.2 periods, C − A: at 60 frames per second, times the 3,600 measured
frames, it counts the intervals over 20 ms, which the long-frame share's 1.5 periods misses when a
frame draws late and the next is short. M17 is the share of C's damage updates whose latency is
over one period, the updates that missed their frame. Until M16 has a budget, those pull requests
also record M16 and C's presented-lane intervals over 20 ms.

The exports need `artifacts/hud-comparison/templates/module_template_release.x86_64`, a
`scripts/build_godot.sh --release template_release` build of the change copied from
`godot/bin/godot.linuxbsd.template_release.x86_64.react_native`, and
`control_template_release.x86_64` from `--release template_release --no-module`, copied from
`godot/bin/godot.linuxbsd.template_release.x86_64`, for arm A on the control template.
`export.py --extension <bin dir>` exports `A-official`, `B-official` and `C-extension` instead,
with the official editor, onto the official release template that `fetch_godot_release.sh` copies to
`artifacts/hud-comparison/templates/official_template_release.x86_64`; C-extension installs React
Native's GDExtension from the bin directory. `run.py --extension` runs them wherever the protocol
names A, B and C, in `parity`, `campaign` and `check-budgets`, keeps its parity in
`artifacts/hud-comparison/parity-extension/`, records the exports in each campaign's
`exports.json` and has no control arm. `run.py parity`, `self-check` and `campaign <name>` run
the rest of the protocol, and `analyze.py <campaign>` writes `report.json`, `report.md` and
`report.html`, a self-contained page of charts, into the campaign, with the export sizes from
`export.py`'s `exports.json`. `--exports <campaign>/exports.json` takes them from the exports the
campaign ran instead, since `export.py`'s file also holds exports of other builds. Runs appear on the display by default;
`--output gamescope` renders them off-screen on the GPU, and `--output xvfb` in Xvfb, both with
the presented lane limited to 60 frames per second instead of V-Sync.

### Stress budgets

Every CI run checks these limits in the stress smokes:

| Smoke | Limit |
|---|---|
| `stress-lists` | no frame spends more than 500 ms mounting, twice what the 2,000-view mount takes in a development build on the reference machine; the main-thread queue empties within 10 frames of each step |
| `stress-updates` | the main-thread queue never holds more than 64 tasks; one runtime |
| `stress-lifecycle` | after every cycle, no runtime but the current one, no active request, socket, Blob, scene binding, watch, image load or queued task, and only the timers the bundle keeps without roots; after 25 cycles, objects, nodes, resources, texture memory and signal connections as after 5, and a JavaScript heap within 10% |

Time limits apply only at normal speed: the sanitizer jobs scale timeouts with
`RN_SMOKE_TIMEOUT_SCALE` and skip them.

## Measuring a game

When V-Sync that waits for the display or `Engine.max_fps` paces the loop, each frame waits before it draws for the React
work it started, for at most `react_native/rendering/max_frame_wait` of the frame period
(default 0.5) and never into the time its recent renders took plus 1 ms. The host drains after
every node of the game has processed, those with the highest `process_priority` too, and before
Godot runs the game's timers, tweens and deferred calls. Under `max_fps` it
also stops at the third-longest of the last 32 times its React work took plus 0.5 ms, so rare
slow work shows a frame later instead of making the next frame short (see
[frames and threads](../reference.md#frames-and-threads)). A change the game makes while it
processes, and the views React mounts for it, then draw in the same frame. Setting it to 0
brings back a frame of latency in exchange for never blocking the main thread.

React Native registers these Godot Performance monitors, which the editor's Monitors tab shows
and `Performance.get_custom_monitor` reads:

| Monitor | Value |
|---|---|
| `react_native/commit_ms` | mean commit duration of the transactions applied last frame |
| `react_native/layout_ms` | mean layout duration of those transactions |
| `react_native/mount_ms` | time spent mounting last frame |
| `react_native/main_thread_ms` | React Native's main-thread time last frame, without the redraws and resizes Godot runs for its mounts after the drain |
| `react_native/transactions` | transactions applied last frame |
| `react_native/sync_call_wait_ms` | mean JS-thread wait per synchronous call over the last second |
| `react_native/frame_wait_ms` | time the last frame spent blocked waiting for React work before it drew, which `main_thread_ms` doesn't count |
| `react_native/js_heap_allocated`, `react_native/js_heap_size` | the Hermes heap |
| `react_native/gc_collections` | garbage collections so far |
| `react_native/images_decoding` | image decodes in flight |
| `react_native/fonts` | cached font variations |

`ReactNativeHost.get_service_stats()` reports the same counts and totals, with each kind's
longest duration since the previous call, the pointer events this runtime's roots sent,
`scene_conversions`, how many scene changes it converted for JavaScript, `scene_listens`, the
scopes whose signal events JavaScript receives,
`images_decoding_most`, the most image decodes in flight at once, `theme_captures`, how
many times roots have measured their theme for layout, `frame_wait`, the time frames spent
blocked waiting for React work, and `frame_waits_expired`, how many of those waits reached
their deadline or limit, and `frame_wait_budget_usec`, how long the last frame could wait. The
host adds `frame_render_usec`, the render time the frame wait's deadline leaves,
`frame_after_drain_usec`, the time from the drain to the render it also leaves, and
`frame_answer_usec`, the third-longest of the last 32 times frames' React work took, or 0 until
three are known, which with 0.5 ms more is how long a frame paced by `max_fps` waits, up to its
budget, and `display_reads`, how many times the runtime has read the display server.
`start_js_profiler()` and `stop_js_profiler(path)`
record a `.cpuprofile` of the JavaScript thread, and `write_heap_snapshot(path)` a Chrome heap
snapshot; both work in exported games. Godot builds with `profiler=tracy` or
`profiler=perfetto` show React Native's main-thread work as zones next to the engine's.
