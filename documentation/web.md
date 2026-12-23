# Web

The releases don't support the web. A prototype on the
[`work/web-prototype`](https://github.com/BomDia12/react_native_godot_bindings/tree/work/web-prototype)
branch runs React Native in a browser, and shows how web support should work and what it still needs.

## Decision

Web support will compile Hermes and the extension to one WebAssembly library that Godot's official
web template loads. It is the same engine and bytecode as on every other platform, and in the
[HUD benchmark](performance/README.md) it holds 60 FPS on the reference computer.

The alternative was to run JavaScript on the browser's own engine, behind a second implementation of
React Native's JavaScript interface. It would have been needed only if Hermes were too slow, so it
wasn't built.

No custom template is needed. The official one is built without C++ exceptions, which React Native
throws, so the library carries a C++ runtime of its own.

## Cost

The benchmark's game with Godot's own controls and with React Native, exported with the release
templates. A game without extensions ships the smaller template.

| Download | Raw | gzip -9 | brotli -q11 |
|---|---|---|---|
| Godot controls, no extensions | 39.2 MB | 10.2 MB | 7.0 MB |
| Godot controls, template with extensions | 47.9 MB | 11.5 MB | 7.9 MB |
| React Native | 59.8 MB | 14.7 MB | 10.0 MB |

| Three runs each, at 1280×720 | No extensions | With extensions | React Native |
|---|---|---|---|
| Navigation to the first frame with the HUD, from localhost | 1.43–1.45 s | 1.98–2.09 s | 2.54–2.75 s |
| Frame time without a frame limit: median | 1.48 ms | 1.49 ms | 1.36–1.42 ms |
| p95 | 2.01–2.05 ms | 2.03–2.08 ms | 2.40–2.97 ms |
| p99 | 2.64–2.71 ms | 2.53–2.64 ms | 4.70–5.20 ms |

At 60 Hz no interval between frames exceeded 25 ms, so no frame was missed. Headless Chrome ran on
Linux with an NVIDIA GeForce RTX 3060 Ti. Other browsers, phones and slower computers are untested.

## What it still needs

- **`fetch`:** 17 of 60 requests succeeded. Godot's web `HTTPClient` loses responses when a thread
  other than the main one polls it, so on the web the main thread has to.
- **AsyncStorage:** the last write was missing after a reload in two of three runs. Replacing a file
  from a worker thread can make Godot's copy to the browser's IndexedDB fail, and Godot doesn't retry.
- **Threads:** a game needs a pool of 16. With Godot's default of 8 it stalls for 10 seconds as it
  quits. The server must send the headers that isolate the page, without which browsers have no
  threads.
- **Native libraries** don't load, characters outside ASCII don't change case or normalize, and dates
  have no localized format.
- **Releases:** there is no CI build, browser check or package for the web.
