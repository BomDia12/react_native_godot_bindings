# Performance

This page sets the performance budgets that changes to React Native for Godot are checked
against, and describes the tools for measuring a game.

## The HUD comparison

`samples/hud-comparison` plays one game three ways on the same optimized `template_release`:
with no HUD (A), with a HUD written in GDScript and Godot controls (B), and with the same HUD
written in React Native (C). One scripted scenario drives every arm with the same input, and
one probe measures frame times, CPU, memory, input latency, startup and draw calls. The protocol
in [`protocol.json`](../../samples/hud-comparison/protocol.json) and the analysis in
[`analyze.py`](../../scripts/hud_comparison/analyze.py) were committed before the campaign ran.

The verdicts compare C with B by slot, with an exact one-sided Wilcoxon signed-rank test of
each measure's non-inferiority margin, Hodges–Lehmann estimates and intervals, and Holm's
adjustment across the secondary measures. [`report.md`](hud-comparison/report.md) has every
number, attempt and host reading, [`report.html`](hud-comparison/report.html) charts them with
each arm's frame-time and latency distributions, and [`hud-comparison/`](hud-comparison/) holds
the raw campaign. The campaign's exports are in [`exports.json`](hud-comparison/exports.json).

The campaign ran 12 slots of both lanes on the reference machine: an AMD Ryzen 7 5700X (16
threads), an NVIDIA GeForce RTX 3060 Ti (driver 620.73.04), 15 GiB of RAM and Linux
7.3.6-arch1-2, presenting on a 60 Hz Wayland display. All 96 measured runs were valid; one
timed out and was redone, as the protocol allows.

| Measure | B (GDScript) | C (React Native) | Verdict |
|---|---|---|---|
| p95 frame time (primary) | 0.875 ms | 1.056 ms | non-inferior |
| median frame time | 0.687 ms | 0.544 ms | non-inferior |
| p99 frame time | 1.14 ms | 1.55 ms | worse |
| share of long frames | 0.056% | 0.056% | non-inferior |
| process CPU | 52.2 ms/s | 68.3 ms/s | worse |
| main-thread CPU | 49.1 ms/s | 42.1 ms/s | non-inferior |
| median input latency | 1.2 ms | 34.1 ms | worse |
| peak RSS | 301 MB | 381 MB | worse |
| startup | 1160 ms | 1305 ms | non-inferior |

React Native's HUD does less work on the main thread than the GDScript HUD and has shorter
median frames. Its p95 frame time is about 21% longer (log ratio 0.19, interval 0.17 to 0.21),
which the pre-registered margin, a floor of 0.25 ms or about 29% here, accepts: the primary
verdict is non-inferiority within that margin, not parity. Its slowest 1% of frames are worse.
It costs a second thread of CPU time, about 80 MB of memory and, in the campaign's build, two
frames of input latency: a press reached JavaScript, and its synchronous calls into Godot,
including the scene hooks' reads, were answered once per frame. Commits, layouts and mounts
take about 0.05 ms at their 95th percentile, and React Native builds into a game that doesn't
use it cost 3 MB of memory and no measurable frame time. The React Native HUD issues 110 draw
calls to the GDScript HUD's 182.

### Under gamescope

[`hud-comparison-gamescope/`](hud-comparison-gamescope/report.md) holds a later campaign of
`protocol.json` on the reference machine, rendering off-screen in gamescope. It ran 12 slots of
both lanes, A, B and C, at b9fc838, with the template and the exporting editor built from
that commit. All 72 runs were valid, none redone. Its presented lane is limited to 60 frames per
second instead of V-Sync, so its numbers aren't comparable with the display campaign above.
[`report.html`](hud-comparison-gamescope/report.html) charts them,
[`report.json`](hud-comparison-gamescope/report.json) and
[`campaign.tar.gz`](hud-comparison-gamescope/campaign.tar.gz) hold the analysis and the raw
campaign, [`parity.json`](hud-comparison-gamescope/parity.json) its parity, and
[`exports.json`](hud-comparison-gamescope/exports.json) records the SHA-256 of each export and its
template.

| Measure | B (GDScript) | C (React Native) | C − B |
|---|---|---|---|
| p95 frame time (primary) | 0.887 ms | 0.803 ms | −9.1% (−11.0 to −7.5) |
| median frame time | 0.720 ms | 0.625 ms | −13.1% (−13.5 to −12.8) |
| p99 frame time | 1.13 ms | 1.00 ms | −11.3% (−14.2 to −8.9) |
| share of long frames | 0 | 0 | 0 (0 to 0) |
| process CPU | 56.7 ms/s | 54.7 ms/s | −3.5% (−4.4 to −2.8) |
| main-thread CPU | 43.9 ms/s | 38.8 ms/s | −11.7% (−12.4 to −11.1) |
| median input latency | 1.09 ms | 1.70 ms | +0.62 ms (0.59 to 0.65) |
| peak RSS | 224 MB | 246 MB | +23 MB (22 to 23) |
| startup | 685 ms | 710 ms | +30 ms (20 to 45) |
| draw calls | 159 | 110 | −49 in every slot |

Each C − B cell is the Hodges–Lehmann estimate across slots, with its 95% interval; every verdict
is non-inferior. React Native's HUD has shorter median, p95 and p99 frames than the GDScript HUD,
uses less CPU in all and on its main thread, and issues fewer draw calls, with intervals that
exclude zero. Its threads other than the main thread use 16.0 ms/s against the GDScript HUD's
12.7, by the medians, less than its main thread saves. It answers a press 0.62 ms later, uses
23 MB more memory and starts 30 ms later, all well within the margins.

### On the GDExtension

[`hud-comparison-gdextension/`](hud-comparison-gdextension/report.md) holds the same protocol run
on the [GDExtension build](../../README.md#gdextension-build) on the same day, also under
gamescope: A, B and C exported by the official Godot 4.7.2 editor onto its official release
template, C with React Native's GDExtension built from the same commit. All 72 runs were valid,
none redone. [`report.html`](hud-comparison-gdextension/report.html) charts them,
[`report.json`](hud-comparison-gdextension/report.json) and
[`campaign.tar.gz`](hud-comparison-gdextension/campaign.tar.gz) hold the analysis and the raw
campaign, [`parity.json`](hud-comparison-gdextension/parity.json) its parity, and
[`exports.json`](hud-comparison-gdextension/exports.json) records the exports as `A-official`,
`B-official` and `C-extension`. Both campaigns predate 4c520a7, which adds one call per frame to
check Godot's list of changed settings; the budget checks below ran on it.

| Measure | B (GDScript) | C (React Native) | C − B |
|---|---|---|---|
| p95 frame time (primary) | 0.881 ms | 0.829 ms | −5.4% (−7.8 to −3.2) |
| median frame time | 0.718 ms | 0.623 ms | −13.1% (−13.9 to −12.6) |
| p99 frame time | 1.11 ms | 1.05 ms | −5.5% (−8.7 to −1.5) |
| share of long frames | 0 | 0 | 0 (0 to 0) |
| process CPU | 56.2 ms/s | 55.0 ms/s | −2.1% (−2.5 to −0.6) |
| main-thread CPU | 43.3 ms/s | 38.9 ms/s | −10.2% (−10.8 to −8.6) |
| median input latency | 1.07 ms | 1.76 ms | +0.71 ms (0.66 to 0.83) |
| peak RSS | 210 MB | 253 MB | +43 MB (43 to 44) |
| startup | 680 ms | 720 ms | +40 ms (25 to 50) |
| draw calls | 159 | 110 | −49 in every slot |

Every verdict is non-inferior. React Native's HUD on the GDExtension has shorter median, p95 and
p99 frames than the GDScript HUD and uses less CPU in all and on its main thread, with intervals
that exclude zero. It uses 43 MB more memory.

Each build runs its arms on its own engine, so the builds compare through C's ratio to A:

| Measure | Engine module C / A | GDExtension C / A | Difference |
|---|---|---|---|
| p95 frame time | 0.8030 / 0.3665 = 2.191 | 0.8295 / 0.3500 = 2.370 | +8.2% |
| median frame time | 0.6245 / 0.3095 = 2.018 | 0.6235 / 0.2990 = 2.085 | +3.3% |
| main-thread CPU | 38.771 / 20.547 = 1.887 | 38.912 / 19.868 = 1.959 | +3.8% |

Each difference compares the unrounded ratios. Part of each difference is the engines': the
official template runs A faster than the module's template, and the GDScript HUD, which runs
none of React Native's code, has a larger ratio to A on the official template too:

| Measure | Engine module B / A | GDExtension B / A | Difference |
|---|---|---|---|
| p95 frame time | 0.8870 / 0.3665 = 2.420 | 0.8805 / 0.3500 = 2.516 | +3.9% |
| median frame time | 0.7195 / 0.3095 = 2.325 | 0.7185 / 0.2990 = 2.403 | +3.4% |
| main-thread CPU | 43.945 / 20.547 = 2.139 | 43.265 / 19.868 = 2.178 | +1.8% |

C itself has 3.3% longer p95 frames, 0.2% shorter median frames and uses 0.4% more main-thread
CPU on the GDExtension than in the engine module.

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

### godot-react-ui

[`protocol-react-ui.json`](../../samples/hud-comparison/protocol-react-ui.json) adds arm D, the
same HUD written with [godot-react-ui](https://github.com/BreakaClub/godot-react-ui) 0.11.0, which
draws one `ReactUiRoot` from React components that read the world from JavaScript on GodotJS. D
needs GodotJS's engine module, so it runs on a GodotJS release template beside A and B on that
template (A-js and B-js), while A, B and C run on this project's. Six exports share each slot in a
Williams design, and the analysis is descriptive: Hodges–Lehmann estimates and intervals, with no
margins or verdicts. D − C compares each HUD's change from the GDScript HUD on its own template,
so the templates' own difference cancels. Both React HUDs memoize their inventory rows on the
item's id and quantity and their `onUse` callback, so on a snapshot only the rows whose quantity
changed render their contents again, and `run.py parity` checks that every HUD's visible rows and
potion row show their current quantities. Both render all 100 rows in a ScrollView, as the
GDScript HUD's ScrollContainer holds them, and use an item through `world.use_item`, which returns
nothing, so a click ships no state back. The campaign below ran before the React Native HUD
memoized its rows, rendered them in a ScrollView instead of a FlatList and used items through the
world, and before React Native read the display once a second, shared one scene subscription and
exported scene values with one copy; [Under gamescope](#under-gamescope) has a later C − B.

The campaign ran 12 slots of both lanes on the reference machine, rendering off-screen in
gamescope, on the build with the frame wait. All 144 runs were valid, none redone. Its presented
lane is limited to 60 frames per second instead of V-Sync, so its numbers aren't comparable with
the campaign above.
[`report.md`](react-ui-comparison/report.md) has every number,
[`report.html`](react-ui-comparison/report.html) charts them, and
[`versions.json`](react-ui-comparison/versions.json) records the GodotJS, V8 and godot-react-ui
versions and the SHA-256 of the GodotJS template, its editor and godot-react-ui's library.

| Measure | D − B | C − B | D − C, each over its own B |
|---|---|---|---|
| median input latency | +1.4 ms (1.4 to 1.5) | +0.6 ms (0.6 to 0.6) | +0.8 ms (0.7 to 0.9) |
| p99 frame time | +139% (135 to 142) | +109% (107 to 111) | +14% (12 to 17) |
| p95 frame time | +34% (32 to 35) | +32% (31 to 39) | +0.9% (−4.1 to 3.2) |
| median frame time | +0.1% (−0.5 to 0.7) | +29% (28 to 29) | −22% (−23 to −22) |
| share of long frames | 0 | 0 | 0 |
| process CPU | +7.3% (6.9 to 7.9) | +50% (49 to 52) | −28% (−29 to −28) |
| main-thread CPU | +7.2% (6.5 to 7.9) | +15% (14 to 16) | −6.5% (−7.1 to −5.9) |
| peak RSS | +35 MB (34 to 36) | +46 MB (45 to 47) | −10 MB (−12 to −8.5) |
| startup | +20 ms (0 to 50) | +18 ms (−5 to 45) | +8 ms (−35 to 30) |
| draw calls | −5 | −49 | +44 |

Each cell is the Hodges–Lehmann estimate across slots, with its 95% interval; D − B is against B
on the GodotJS template. React Native's HUD answers a press 0.6 ms after the GDScript HUD (1.7 ms
against 1.1 ms), and godot-react-ui's 1.4 ms after it (2.6 ms against 1.1 ms), so React Native's
answers 0.8 ms sooner. godot-react-ui's median frame costs no more than the GDScript HUD's, where
React Native's costs 29% more, and both HUDs' p95 frames are a third longer. godot-react-ui's
slowest 1% of frames are the longest of the three: 2.68 ms, against 2.34 ms for React Native and
1.12 ms for GDScript. No run had a long frame. godot-react-ui uses 7% more CPU than the GDScript
HUD, React Native 50%, and 35 MB more memory to React Native's 46 MB. Startup differs by less
than its intervals. godot-react-ui issues 154 draw calls to the GDScript HUD's 159, React Native
110. The GodotJS template alone, A-js against A, has frame times and CPU within 1% of this
project's template, and uses 8 MB more memory.

Three things read differently for D. It runs JavaScript on the main thread and C on its own, so
process CPU (M5) is the CPU comparison, and main-thread CPU (M6) counts D's JavaScript but not
C's. Input latency (M7) includes any frame D's React scheduler waits before committing. A-js
against A compares the two templates, GodotJS in and this project's module out, not GodotJS
alone.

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

| Quantity | Budget | Current |
|---|---|---|
| p95 frame time of C over A, as a log ratio (unlimited lane) | 1.190 | 1.075 |
| share of long frames of C over A (presented lane) | 0.00069 | −0.00028 |
| median input latency of C | 17.57 ms | 17.42 ms |
| peak RSS of C | 90.1 MB over A | 83.8 MB over A |
| startup of C | 75 ms over A | 0 ms |
| p95 commit, layout and mount durations | 0.0501, 0.0437 and 0.0497 ms | 0.0445, 0.0389 and 0.0458 ms |
| draw calls of C over B | −72 | −72 |

[`budgets.json`](budgets.json) holds the exact values that `run.py check-budgets` reads. The
budgets come from the build that answers synchronous calls within the frame, decodes
fonts and images off the main thread and runs bytecode: it answers a press within a frame and
starts as fast as the game without a HUD. The current column is the median over that build's
valid slots.

Budgets are regression baselines on the reference machine, not targets. A check runs four
slots of both lanes and compares the median of each budgeted quantity over them with its
budget, which is the `1 − 0.025 / 8` percentile of 10,000 four-slot medians resampled from the
valid slots of that build's three checks, archived in
[`checks.tar.gz`](hud-comparison/checks.tar.gz). The long-frame share keeps the campaign's
tighter budget, because those checks kept only eight of their presented slots. A failing
quantity is checked once more with four new slots and fails only if it exceeds its budget
again. Draw calls fail at once when any slot exceeds theirs, and so does a check in which no
valid slot measured a budgeted quantity, as when a hidden window stops drawing. The draw-call
budget comes from the display, where the GDScript HUD issues 182 calls. Under gamescope it issues
159, so `run.py --output gamescope check-budgets` always fails on draw calls, and it still reports
each other quantity against its budget.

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

At 4c520a7 both builds pass, each in its first round:

| Quantity | Budget | Engine module | GDExtension |
|---|---|---|---|
| p95 frame time of C over A, as a log ratio | 1.190 | 1.000 | 1.086 |
| share of long frames of C over A | 0.00069 | 0 | 0.00028 |
| median input latency of C | 17.57 ms | 1.56 ms | 1.86 ms |
| peak RSS of C | 90.1 MB over A | 64.2 MB over A | 78.0 MB over A |
| startup of C | 75 ms over A | 25 ms | 70 ms |
| p95 commit, layout and mount durations | 0.0501, 0.0437 and 0.0497 ms | 0.0341, 0.0303 and 0.0297 ms | 0.0374, 0.0331 and 0.0405 ms |
| draw calls of C over B | −72 | −72 | −72 |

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
campaign ran instead, as the gamescope and GDExtension campaigns were analyzed, since
`export.py`'s file also holds exports of other builds. Runs appear on the display by default;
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
(default 0.5) and never into the time its recent renders took plus 1 ms. Under `max_fps` it
also stops at the third-longest of the last 32 times its React work took plus 0.5 ms, so rare
slow work shows a frame later instead of making the next frame short (see
[Godot platform](../godot-platform.md#threads-and-surfaces)). A change the game makes while it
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
