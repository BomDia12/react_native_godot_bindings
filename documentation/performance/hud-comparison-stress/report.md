# HUD comparison report

## Comparisons

| Comparison | Measure | Name | Scale | Estimate | 95% interval | Slots | Medians |
|---|---|---|---|---|---|---|---|
| C − B | M1 | p95 frame time (ms) | log ratio | 0.05092 | [0.008856, 0.1056] | 12 | C 1.389, B 1.324 |
| C − B | M2 | median frame time (ms) | log ratio | -0.2 | [-0.2016, -0.198] | 12 | C 0.905, B 1.106 |
| C − B | M3 | p99 frame time (ms) | log ratio | 0.176 | [0.06828, 0.2592] | 12 | C 3.815, B 3.155 |
| C − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, B 0 |
| C − B | M5 | process CPU ms per second | log ratio | 0.005245 | [0.002198, 0.007842] | 12 | C 83.72, B 83.2 |
| C − B | M6 | main-thread CPU ms per second | log ratio | -0.1607 | [-0.1634, -0.1566] | 12 | C 60.22, B 70.67 |
| C − B | M7 | median input latency (ms) | difference | 0.9414 | [0.7415, 1.153] | 12 | C 3.253, B 2.402 |
| C − B | M8 | peak RSS (bytes) | difference | 7.89e+07 | [7.807e+07, 7.931e+07] | 12 | C 3.672e+08, B 2.89e+08 |
| C − B | M9 | startup (ms) | difference | 100 | [90, 125] | 12 | C 1030, B 930 |
| C − B | M13 | median draw calls per frame | difference | -49 | [-49, -49] | 12 | C 110, B 159 |
| C − A | M1 | p95 frame time (ms) | log ratio | 1.397 | [1.372, 1.432] | 12 | C 1.389, A 0.351 |
| C − A | M2 | median frame time (ms) | log ratio | 1.111 | [1.103, 1.118] | 12 | C 0.905, A 0.2975 |
| C − A | M3 | p99 frame time (ms) | log ratio | 1.557 | [1.508, 1.61] | 12 | C 3.815, A 0.824 |
| C − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, A 0 |
| C − A | M5 | process CPU ms per second | log ratio | 0.8812 | [0.8756, 0.8869] | 12 | C 83.72, A 34.61 |
| C − A | M6 | main-thread CPU ms per second | log ratio | 1.087 | [1.081, 1.092] | 12 | C 60.22, A 20.36 |
| C − A | M8 | peak RSS (bytes) | difference | 1.866e+08 | [1.856e+08, 1.87e+08] | 12 | C 3.672e+08, A 1.815e+08 |
| C − A | M9 | startup (ms) | difference | 397.5 | [380, 425] | 12 | C 1030, A 630 |
| C − A | M13 | median draw calls per frame | difference | 104 | [104, 104] | 12 | C 110, A 6 |
| B − A | M1 | p95 frame time (ms) | log ratio | 1.346 | [1.323, 1.37] | 12 | B 1.324, A 0.351 |
| B − A | M2 | median frame time (ms) | log ratio | 1.31 | [1.303, 1.317] | 12 | B 1.106, A 0.2975 |
| B − A | M3 | p99 frame time (ms) | log ratio | 1.353 | [1.329, 1.448] | 12 | B 3.155, A 0.824 |
| B − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | B 0, A 0 |
| B − A | M5 | process CPU ms per second | log ratio | 0.8775 | [0.8715, 0.8814] | 12 | B 83.2, A 34.61 |
| B − A | M6 | main-thread CPU ms per second | log ratio | 1.247 | [1.241, 1.252] | 12 | B 70.67, A 20.36 |
| B − A | M8 | peak RSS (bytes) | difference | 1.076e+08 | [1.074e+08, 1.077e+08] | 12 | B 2.89e+08, A 1.815e+08 |
| B − A | M9 | startup (ms) | difference | 295 | [280, 310] | 12 | B 930, A 630 |
| B − A | M13 | median draw calls per frame | difference | 153 | [153, 153] | 12 | B 159, A 6 |

A minus comparison subtracts the second pair's value from the first's in each slot.

## Descriptive measures

```json
{
  "M12": {
    "A": {
      "arm": "A",
      "editor": {
        "sha256": "8d106cbe6144c2dc7e881d61d2429c1a8a76e6b22ef48bd5e48dcf934953f71e"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "d9f79ab89b5ae369aeed11c6052d402e8218cd503bf85b4a235f9c30c46a7c63"
      },
      "binary": {
        "bytes": 73519416,
        "sha256": "d9f79ab89b5ae369aeed11c6052d402e8218cd503bf85b4a235f9c30c46a7c63"
      },
      "pck": {
        "bytes": 40280,
        "sha256": "3b9f00e0f259ba4187bc1b60c4b8b268afdb996f162061b874ac50e8a667baf9"
      }
    },
    "B": {
      "arm": "B",
      "editor": {
        "sha256": "8d106cbe6144c2dc7e881d61d2429c1a8a76e6b22ef48bd5e48dcf934953f71e"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "d9f79ab89b5ae369aeed11c6052d402e8218cd503bf85b4a235f9c30c46a7c63"
      },
      "binary": {
        "bytes": 73519416,
        "sha256": "d9f79ab89b5ae369aeed11c6052d402e8218cd503bf85b4a235f9c30c46a7c63"
      },
      "pck": {
        "bytes": 40280,
        "sha256": "79edae1d182ad27b521806157fd69935fdba82e46060366069f7d39448cdb8a3"
      }
    },
    "C": {
      "arm": "C",
      "editor": {
        "sha256": "8d106cbe6144c2dc7e881d61d2429c1a8a76e6b22ef48bd5e48dcf934953f71e"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "d9f79ab89b5ae369aeed11c6052d402e8218cd503bf85b4a235f9c30c46a7c63"
      },
      "binary": {
        "bytes": 73519416,
        "sha256": "d9f79ab89b5ae369aeed11c6052d402e8218cd503bf85b4a235f9c30c46a7c63"
      },
      "pck": {
        "bytes": 1016000,
        "sha256": "4914a01813cebaf848d049f46734ceeb2bb9d7e448a5af5491ce8952056bdd9e"
      },
      "library": {
        "bytes": 67299536,
        "sha256": "2b056930553d94d802bf31fef0c3f3cfb61a4e9129ae63dac69403e57ccc792a"
      }
    }
  }
}
```

## Budgets

```json
{
  "level": 0.9875,
  "slotsPerCheck": 4,
  "budgets": {
    "M3": 1.6736965205584737,
    "M8": 188133376.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.355 | 0.299 | 0.851 |  |  |  |  | 1.815e+08 | 630 | 6 |
| unlimited | 0 | B | 1.31 | 1.099 | 3.146 |  |  |  |  | 2.89e+08 | 920 | 159 |
| unlimited | 0 | C | 1.461 | 0.903 | 4.056 |  |  |  |  | 3.671e+08 | 1020 | 110 |
| unlimited | 1 | A | 0.344 | 0.294 | 0.815 |  |  |  |  | 1.814e+08 | 650 | 6 |
| unlimited | 1 | C | 1.376 | 0.902 | 3.793 |  |  |  |  | 3.672e+08 | 1020 | 110 |
| unlimited | 1 | B | 1.401 | 1.107 | 3.16 |  |  |  |  | 2.891e+08 | 930 | 159 |
| unlimited | 2 | B | 1.304 | 1.101 | 3.142 |  |  |  |  | 2.89e+08 | 940 | 159 |
| unlimited | 2 | A | 0.343 | 0.295 | 0.828 |  |  |  |  | 1.814e+08 | 640 | 6 |
| unlimited | 2 | C | 1.387 | 0.899 | 3.837 |  |  |  |  | 3.671e+08 | 1030 | 110 |
| unlimited | 3 | B | 1.319 | 1.106 | 3.233 |  |  |  |  | 2.896e+08 | 940 | 159 |
| unlimited | 3 | C | 1.471 | 0.906 | 4.346 |  |  |  |  | 3.694e+08 | 1030 | 110 |
| unlimited | 3 | A | 0.351 | 0.301 | 0.828 |  |  |  |  | 1.812e+08 | 630 | 6 |
| unlimited | 4 | C | 1.618 | 0.904 | 4.749 |  |  |  |  | 3.694e+08 | 1050 | 110 |
| unlimited | 4 | A | 0.35 | 0.297 | 0.859 |  |  |  |  | 1.818e+08 | 660 | 6 |
| unlimited | 4 | B | 1.327 | 1.106 | 3.144 |  |  |  |  | 2.889e+08 | 960 | 159 |
| unlimited | 5 | C | 1.369 | 0.905 | 3.647 |  |  |  |  | 3.672e+08 | 1040 | 110 |
| unlimited | 5 | B | 1.442 | 1.107 | 3.825 |  |  |  |  | 2.891e+08 | 1000 | 159 |
| unlimited | 5 | A | 0.354 | 0.304 | 0.825 |  |  |  |  | 1.814e+08 | 640 | 6 |
| unlimited | 6 | C | 1.368 | 0.905 | 3.617 |  |  |  |  | 3.671e+08 | 1020 | 110 |
| unlimited | 6 | B | 1.32 | 1.106 | 3.136 |  |  |  |  | 2.89e+08 | 920 | 159 |
| unlimited | 6 | A | 0.352 | 0.3 | 0.819 |  |  |  |  | 1.815e+08 | 610 | 6 |
| unlimited | 7 | C | 1.372 | 0.907 | 3.635 |  |  |  |  | 3.671e+08 | 1040 | 110 |
| unlimited | 7 | A | 0.35 | 0.296 | 0.816 |  |  |  |  | 1.818e+08 | 630 | 6 |
| unlimited | 7 | B | 1.306 | 1.104 | 3.149 |  |  |  |  | 2.89e+08 | 910 | 159 |
| unlimited | 8 | B | 1.387 | 1.11 | 3.98 |  |  |  |  | 2.891e+08 | 910 | 159 |
| unlimited | 8 | C | 1.377 | 0.913 | 3.736 |  |  |  |  | 3.672e+08 | 1020 | 110 |
| unlimited | 8 | A | 0.347 | 0.296 | 0.816 |  |  |  |  | 1.815e+08 | 630 | 6 |
| unlimited | 9 | B | 1.362 | 1.106 | 3.151 |  |  |  |  | 2.891e+08 | 920 | 159 |
| unlimited | 9 | A | 0.351 | 0.298 | 0.828 |  |  |  |  | 1.817e+08 | 620 | 6 |
| unlimited | 9 | C | 1.39 | 0.906 | 3.68 |  |  |  |  | 3.67e+08 | 1080 | 110 |
| unlimited | 10 | A | 0.352 | 0.296 | 0.816 |  |  |  |  | 1.815e+08 | 620 | 6 |
| unlimited | 10 | C | 1.472 | 0.905 | 4.196 |  |  |  |  | 3.695e+08 | 1070 | 110 |
| unlimited | 10 | B | 1.386 | 1.104 | 3.777 |  |  |  |  | 2.89e+08 | 930 | 159 |
| unlimited | 11 | A | 0.352 | 0.301 | 0.823 |  |  |  |  | 1.813e+08 | 720 | 6 |
| unlimited | 11 | B | 1.321 | 1.106 | 3.159 |  |  |  |  | 2.89e+08 | 930 | 159 |
| unlimited | 11 | C | 1.463 | 0.905 | 4.115 |  |  |  |  | 3.695e+08 | 1030 | 110 |
| presented | 0 | A |  |  |  | 0 | 34.31 | 20.21 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 83.38 | 70.85 | 2.338 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 84 | 60.57 | 3.181 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.61 | 20.36 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 83.9 | 60.34 | 3.53 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 83.52 | 70.99 | 2.389 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 83.86 | 71.33 | 2.323 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 34.98 | 20.37 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 83.9 | 60.5 | 3.188 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 83.2 | 70.63 | 2.66 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 83.81 | 60.22 | 3.169 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.98 | 20.54 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 83.93 | 60.52 | 3.681 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.62 | 20.36 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 82.76 | 70.22 | 2.494 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 83.36 | 60.14 | 3.222 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 83.22 | 70.65 | 2.526 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.47 | 20.03 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 83.88 | 60.49 | 3.285 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 83.02 | 70.49 | 2.543 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.47 | 20.37 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 83.38 | 59.99 | 3.653 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.96 | 20.53 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 82.76 | 70.38 | 2.301 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 83.02 | 70.66 | 2.419 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 83.36 | 59.97 | 3.655 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.31 | 20.21 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 83.21 | 70.68 | 2.415 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.64 | 20.2 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 83.03 | 59.93 | 3.091 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 34.49 | 20.39 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 83.64 | 60.22 | 3.091 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 83.07 | 70.7 | 2.292 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.79 | 20.36 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 83.56 | 70.99 | 2.349 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 83.55 | 60.15 | 3.513 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.69 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.69 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.81 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.83 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.83 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.94 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.94 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.95 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.95 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 0.95 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 0.96 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.04 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.04 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.04 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.19 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.18 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.16 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.29 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.29 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.22 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.22 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.19 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.19 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.31 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.29 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.26 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.22 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.20 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.27 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.27 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.31 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.28 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.28 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.32 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.43 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.24 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.40 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.22 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.19 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.14 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.53 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.18 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.30 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.36 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.50 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.56 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.28 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.27 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.20 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.35 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.37 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.19 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.25 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.36 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.14 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.08 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.34 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.42 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.21 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.21 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.39 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.41 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.14 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.38 | powersave |  |
