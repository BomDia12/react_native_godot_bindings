# Performance

This page sets the performance budgets that changes to React Native for Godot are checked
against, and describes the tools for measuring a game.

## The HUD comparison

`samples/hud-comparison` plays one game three ways on Godot's official `template_release`:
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
`artifacts/hud-comparison/parity/<protocol>/` keeps the frames as PNGs beside `parity.json`, which records
each frame's share of differing pixels.

Campaigns write their runs into `artifacts/hud-comparison/campaigns/<name>/`, which isn't
committed. A published campaign commits only its `report.md`, `report.html`, `report.json`,
`parity.json` and `exports.json`.

### The latest campaign

[`hud-comparison-gdextension/`](hud-comparison-gdextension/report.md) holds the latest campaign,
run under gamescope: A, B and C exported by the official Godot 4.8 editor onto its official
release template, C with React Native's GDExtension. All 72 runs were valid, none redone, and C's checkpoint frames differed from
B's in at most 0.38% of their pixels.
Both campaigns ran an earlier build in every slot too, which these reports leave out. The
median frame costs 0.076 ms more with C than with A, and the p95 frame 0.164 ms.

| Measure | B (GDScript) | C (React Native) | C − B |
|---|---|---|---|
| p95 frame time (primary) | 0.875 ms | 0.534 ms | −38.8% (−39.4 to −37.6) |
| median frame time | 0.722 ms | 0.392 ms | −45.6% (−46.0 to −45.0) |
| p99 frame time | 1.11 ms | 0.820 ms | −26.2% (−26.8 to −25.4) |
| share of long frames | 0 | 0 | 0 (0 to 0) |
| process CPU | 56.2 ms/s | 40.9 ms/s | −27.2% (−27.9 to −26.7) |
| main-thread CPU | 43.5 ms/s | 24.9 ms/s | −42.6% (−43.1 to −42.1) |
| median input latency | 1.05 ms | 1.44 ms | +0.40 ms (0.38 to 0.41) |
| peak RSS | 231 MB | 273 MB | +42.4 MB (41.3 to 43.4) |
| startup | 680 ms | 710 ms | +30 ms (10 to 50) |
| draw calls | 159 | 18 | −141 in every slot |

Each C − B cell is the Hodges–Lehmann estimate across slots, with its 95% interval; every verdict
is non-inferior.

```sh
scripts/fetch_godot_release.sh
scripts/build_extension.sh template_release
scripts/build_extension.sh editor
python3 scripts/hud_comparison/export.py
python3 scripts/hud_comparison/run.py parity
python3 scripts/hud_comparison/run.py --output gamescope campaign gdextension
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
| p95 frame time | 1.34 ms | 0.884 ms | −34.1% (−36.5 to −33.3) |
| median frame time | 1.11 ms | 0.409 ms | −63.3% (−63.5 to −63.2) |
| p99 frame time | 3.27 ms | 3.06 ms | −6.8% (−8.8 to −2.4) |
| share of long frames | 0 | 0 | 0 (0 to 0) |
| process CPU | 83.6 ms/s | 54.3 ms/s | −35.0% (−35.7 to −34.1) |
| main-thread CPU | 71.2 ms/s | 31.1 ms/s | −56.5% (−56.9 to −55.4) |
| median input latency | 2.53 ms | 2.64 ms | +0.12 ms (0.04 to 0.21) |
| peak RSS | 310 MB | 379 MB | +69.2 MB (68.4 to 69.7) |
| startup | 920 ms | 1,030 ms | +100 ms (70 to 130) |
| draw calls | 159 | 18 | −141 in every slot |

```sh
P=samples/hud-comparison/protocol-stress.json
python3 scripts/hud_comparison/run.py --protocol $P parity
python3 scripts/hud_comparison/run.py --output gamescope --protocol $P campaign stress
S=artifacts/hud-comparison/campaigns/stress
python3 scripts/hud_comparison/analyze.py $S --protocol $P --exports $S/exports.json
```

### Rounded shapes

The HUD above draws flat rectangles only. [`protocol-rounded.json`](../../samples/hud-comparison/protocol-rounded.json)
runs the same arms with `--rounded`, where both HUDs round their panels, slots and bars and put
a border on the enemy panels and the slots: B through its theme's `StyleBoxFlat`s, C through
`borderRadius` and `borderWidth`. Its analysis is descriptive, like the long list's.
[`hud-comparison-rounded/`](hud-comparison-rounded/report.md) holds its latest campaign, run like the
ones above; all 72 runs were valid, and C's checkpoint frames differed from B's in at most 0.40%
of their pixels.

| Measure | B (GDScript) | C (React Native) | C − B |
|---|---|---|---|
| p95 frame time | 0.885 ms | 0.568 ms | −35.3% (−36.9 to −32.7) |
| median frame time | 0.726 ms | 0.406 ms | −43.9% (−44.3 to −43.3) |
| p99 frame time | 1.13 ms | 0.861 ms | −24.3% (−25.0 to −23.0) |
| share of long frames | 0 | 0 | 0 (0 to 0) |
| process CPU | 56.4 ms/s | 41.5 ms/s | −26.5% (−26.9 to −25.9) |
| main-thread CPU | 43.5 ms/s | 25.5 ms/s | −41.4% (−41.9 to −40.9) |
| median input latency | 1.07 ms | 1.47 ms | +0.40 ms (0.38 to 0.42) |
| peak RSS | 231 MB | 274 MB | +43.1 MB (41.4 to 44.0) |
| startup | 670 ms | 700 ms | +30 ms (20 to 50) |
| draw calls | 159 | 18 | −141 in every slot |

Rounded shapes take as many draw calls as flat ones, but more rectangles each: up to seven for a
background and eight for a border. In a scene of 1,000 cells with a label each, in the editor on the
reference machine, the median frame takes 0.59 ms with square cells and 0.89 ms with
`borderRadius: 4`. Rounded cells took 5.0 ms and 2,000 draw calls before they drew from the
shared textures. What still draws on its own is listed under
[rendering](../reference.md#rendering).

```sh
P=samples/hud-comparison/protocol-rounded.json
python3 scripts/hud_comparison/run.py --protocol $P parity
python3 scripts/hud_comparison/run.py --output gamescope --protocol $P campaign rounded
S=artifacts/hud-comparison/campaigns/rounded
python3 scripts/hud_comparison/analyze.py $S --protocol $P --exports $S/exports.json
```

### godot-react-ui

[`protocol-react-ui.json`](../../samples/hud-comparison/protocol-react-ui.json) adds arm D, the
same HUD written with [godot-react-ui](https://github.com/BreakaClub/godot-react-ui) 0.11.0, which
draws one `ReactUiRoot` from React components that read the world from JavaScript on GodotJS. D
needs GodotJS's engine module, so it runs on a GodotJS release template beside A and B on that
template (A-js and B-js), while A, B and C run on the official one. Six exports share each slot in a
Williams design, and the analysis is descriptive. D − C compares each HUD's change from the
GDScript HUD on its own template, so the templates' own difference cancels. D runs JavaScript on
the main thread and C on its own, so process CPU (M5) is the CPU comparison, and main-thread CPU
(M6) counts D's JavaScript but not C's.

GodotJS publishes no build for Godot 4.7, so
[`build_godotjs.sh`](../../scripts/hud_comparison/build_godotjs.sh) compiles the template and
the editor that exports to it into `artifacts/`, from the Godot and GodotJS commits and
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
python3 scripts/hud_comparison/run.py --output gamescope --protocol $P campaign react-ui
python3 scripts/hud_comparison/analyze.py artifacts/hud-comparison/campaigns/react-ui --protocol $P
```

## Budgets

| Quantity | Budget | With 1,000 rows |
|---|---|---|
| p95 frame time of C over A, as a log ratio (unlimited lane) | 0.403 | |
| p99 frame time of C over A, as a log ratio (unlimited lane) | | 1.436 |
| share of long frames of C over A (presented lane) | 0 | |
| median input latency of C | 1.48 ms | |
| peak RSS of C | 69.0 MB over A | 173.8 MB over A |
| startup of C | 130 ms over A | |
| p95 commit, layout and mount durations (presented lane) | 0.077, 0.0678 and 0.0288 ms | |
| draw calls of C | 18 | |

[`budgets.json`](budgets.json) and [`budgets-stress.json`](budgets-stress.json) hold the exact values
that `run.py check-budgets` reads, from the two campaigns above. A protocol names its budgets file in
`budgets` and the quantities it covers in `budgeted`, and `analyze.py <campaign> --protocol
<protocol> --write-budgets` writes that file from a campaign.
The probe reads the commit, layout and mount durations once a second, and the unlimited lane's
window can be too short for two readings, so they come from the presented lane, where they are
longer than in reports whose budgets came from the unlimited one.
Peak RSS includes the shared textures that Texts, Images and fills draw from, whose pages keep 1 MB
each in memory besides the GPU's copy.
Budgets are regression baselines on the reference machine, not targets. A check runs four
slots of both lanes and compares the median of each budgeted quantity over them with its
budget, which is the `1 − 0.025 / n` percentile, for n budgets besides draw calls, of 10,000
four-slot medians resampled from the valid slots of the build the budgets come from. A failing quantity is checked once more with
four new slots and fails only if it exceeds its budget again. Draw calls fail at once when any
slot exceeds theirs, and so does a check in which no valid slot measured a budgeted quantity,
as when a hidden window stops drawing. The campaigns ran under gamescope, so checks do too: on a
display, V-Sync adds to the input latency.

Pull requests that change the JS-thread split, layout, value conversion or mounting record the
output of a check in their description, as they record negative controls:

```sh
python3 scripts/hud_comparison/export.py            # stage and export the arms
for protocol in protocol protocol-stress; do
	P=samples/hud-comparison/$protocol.json
	python3 scripts/hud_comparison/run.py --protocol $P parity
	python3 scripts/hud_comparison/run.py --output gamescope --protocol $P check-budgets
done
```

A check also prints two quantities that have no budget yet. M16 is the share of presented-lane
frame intervals longer than 1.2 periods, C − A: at 60 frames per second, times the 3,600 measured
frames, it counts the intervals over 20 ms, which the long-frame share's 1.5 periods misses when a
frame draws late and the next is short. M17 is the share of C's damage updates whose latency is
over one period, the updates that missed their frame. Until M16 has a budget, those pull requests
also record M16 and C's presented-lane intervals over 20 ms.

`export.py` exports the arms with the official editor onto the official release template, which
`fetch_godot_release.sh` copies to
`artifacts/hud-comparison/templates/official_template_release.x86_64`, and installs React
Native's GDExtension from `extension/bin/` into C. Each campaign's `exports.json` records the
exports it ran. `run.py parity`, `self-check` and `campaign <name>` run the rest of the protocol, and `analyze.py <campaign>` writes `report.json`, `report.md` and
`report.html`, a self-contained page of charts, into the campaign, with the export sizes from
`export.py`'s `exports.json`. `--exports <campaign>/exports.json` takes them from the exports the
campaign ran instead, which later exports don't change. Runs appear on the display by default;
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
host adds `frame_render_usec`, the render time the frame wait's deadline leaves, measured only
while a frame period paces the loop,
`frame_after_drain_usec`, the time from the drain to the render it also leaves, and
`frame_answer_usec`, the third-longest of the last 32 times frames' React work took, or 0 until
three are known, which with 0.5 ms more is how long a frame paced by `max_fps` waits, up to its
budget, and `display_reads`, how many times the runtime has read the display server.
`start_js_profiler()` and `stop_js_profiler(path)`
record a `.cpuprofile` of the JavaScript thread, and `write_heap_snapshot(path)` a Chrome heap
snapshot; both work in exported games. Godot builds with `profiler=tracy` or
`profiler=perfetto` show React Native's main-thread work as zones next to the engine's.
