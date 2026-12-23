# Web

React Native runs in a browser inside Godot's official web template: Hermes and the extension
compile to one WebAssembly library that the template loads. The releases don't include it, so you
build it. [Limitations](limitations.md#web) lists what doesn't work there.

## Building

Install [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) at the
`EMSCRIPTEN_VERSION` of `baseline.env`, the one godot-cpp's own builds use, and source its
`emsdk_env.sh`. Godot 4.7.2's template is built with 4.0.20 and loads libraries built with 4.0.11.

```sh
scripts/bootstrap.sh
scripts/build_hermes.sh linux-x86_64-debugger
scripts/build_hermes.sh web-wasm32
scripts/build_extension.sh template_release --web
```

`template_debug` needs `build_hermes.sh web-wasm32-debugger` instead. Install the result with
`scripts/install_extension.cjs`.

## Exporting

The web preset needs these options:

- **Extensions Support** and **Thread Support** on. The export then uses the `web_dlink_*` templates.
- **Emscripten Pool Size** 16. A thread beyond the pool starts only when the main thread returns to
  the browser, and React Native waits for threads when it stops. With Godot's default of 8 the game
  stalls for 10 seconds as it quits; 12 was the smallest size without stalls.
- `dist/*` among the filters for non-resource files, for the JavaScript bundle.

The server must send `Cross-Origin-Opener-Policy: same-origin` and
`Cross-Origin-Embedder-Policy: require-corp`, without which browsers have no threads.

`scripts/run_web_check.py` exports smoke tests this way and runs them in headless Chrome.

## Cost

The [HUD benchmark](performance/README.md)'s game with Godot's own controls (B) and with React
Native (C), exported with the release templates. "B, no extensions" uses the template a game without
extensions ships.

| Download | Raw | gzip -9 | brotli -q11 |
|---|---|---|---|
| B, no extensions | 39.2 MB | 10.2 MB | 7.0 MB |
| B | 47.9 MB | 11.5 MB | 7.9 MB |
| C | 59.8 MB | 14.7 MB | 10.0 MB |

React Native's library is 10.9 MB of C, 1.8 MB with brotli. Another 0.85 MB with brotli is the
template with extension support.

| Three runs each, at 1280×720 | B, no extensions | B | C |
|---|---|---|---|
| Navigation to the first frame with the HUD, from localhost | 1.43–1.45 s | 1.98–2.09 s | 2.54–2.75 s |
| Frame time without a frame limit: median | 1.48 ms | 1.49 ms | 1.36–1.42 ms |
| p95 | 2.01–2.05 ms | 2.03–2.08 ms | 2.40–2.97 ms |
| p99 | 2.64–2.71 ms | 2.53–2.64 ms | 4.70–5.20 ms |
| Frames within 16.7 ms | 100% | 100% | 100% |
| Main thread's time per frame at 60 Hz: median | – | 3.57–3.60 ms | 3.43–3.56 ms |
| p95 | – | 4.25–4.34 ms | 4.15–4.40 ms |
| p99 | – | 5.73–5.88 ms | 5.30–6.80 ms |

At 60 Hz, 94.6–95.9% of C's intervals between frames and 94.8–96.0% of B's were within 16.7 ms:
the display's interval is 16.67 ms, so its jitter alone passes that limit. None exceeded 25 ms in
about 10,800 frames per arm, so no frame was missed. Headless Chrome ran on Linux with an NVIDIA GeForce RTX 3060 Ti through ANGLE's
Vulkan backend; other browsers, phones and slower computers are untested.
`scripts/web_measurement/measure.py` repeats the measurements.
