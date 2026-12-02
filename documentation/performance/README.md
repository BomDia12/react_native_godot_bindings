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
number, attempt and host reading, and [`hud-comparison/`](hud-comparison/) holds the raw
campaign.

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

React Native's HUD keeps up with the GDScript HUD on the main thread, where it does less work,
and in every frame-time measure but the slowest 1% of frames. It costs a second thread of CPU
time, about 80 MB of memory, and two frames of input latency, since a press travels to the
JavaScript thread and its update returns in a later frame. Commits, layouts and mounts take
about 0.05 ms at their 95th percentile, and React Native builds into a game that doesn't use
it cost 3 MB of memory and no measurable frame time. The React Native HUD issues 110 draw calls
to the GDScript HUD's 182.

## Budgets

| Quantity | Budget |
|---|---|
| p95 frame time of C over A, as a log ratio (unlimited lane) | 1.437 |
| share of long frames of C over A (presented lane) | 0.00069 |
| median input latency of C | 34.18 ms |
| peak RSS of C | 124.0 MB over A |
| startup of C | 255 ms over A |
| p95 commit, layout and mount durations | 0.0567, 0.0493 and 0.0663 ms |
| draw calls of C over B | −72 |

[`budgets.json`](budgets.json) holds the exact values that `run.py check-budgets` reads.

Budgets are regression baselines on the reference machine, not targets. A check runs four
slots of both lanes and compares the median of each budgeted quantity over them with its
budget, which is the `1 − 0.025 / 8` percentile of 10,000 four-slot medians resampled from the
campaign. A failing quantity is checked once more with four new slots and fails only if it
exceeds its budget again. Draw calls fail at once when any slot exceeds theirs.

Pull requests that change the JS-thread split, layout, value conversion or mounting record the
output of a check in their description, as they record negative controls:

```sh
python3 scripts/hud_comparison/export.py            # stage and export the arms
python3 scripts/hud_comparison/run.py check-budgets
```

The exports need `artifacts/hud-comparison/templates/module_template_release.x86_64`, a
`scripts/build_godot.sh --release template_release` build of the change, and
`control_template_release.x86_64` from `--release template_release --no-module` for arm A on
the control template. `run.py parity`, `self-check` and `campaign <name>` run the rest of the
protocol, and `analyze.py <campaign>` writes its report. Runs appear on the display by default;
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

React Native registers these Godot Performance monitors, which the editor's Monitors tab shows
and `Performance.get_custom_monitor` reads:

| Monitor | Value |
|---|---|
| `react_native/commit_ms` | mean commit duration of the transactions applied last frame |
| `react_native/layout_ms` | mean layout duration of those transactions |
| `react_native/mount_ms` | time spent mounting last frame |
| `react_native/main_thread_ms` | React Native's main-thread time last frame |
| `react_native/transactions` | transactions applied last frame |
| `react_native/sync_call_wait_ms` | mean JS-thread wait per synchronous call over the last second |
| `react_native/js_heap_allocated`, `react_native/js_heap_size` | the Hermes heap |
| `react_native/gc_collections` | garbage collections so far |
| `react_native/images_decoding` | image decodes in flight |
| `react_native/fonts` | cached font variations |

`ReactNativeHost.get_service_stats()` reports the same counts and totals, with each kind's
longest duration since the previous call. `start_js_profiler()` and `stop_js_profiler(path)`
record a `.cpuprofile` of the JavaScript thread, and `write_heap_snapshot(path)` a Chrome heap
snapshot; both work in exported games. Godot builds with `profiler=tracy` or
`profiler=perfetto` show React Native's main-thread work as zones next to the engine's.
