# HUD comparison report

## Comparisons

| Comparison | Measure | Name | Scale | Estimate | 95% interval | Slots | Medians |
|---|---|---|---|---|---|---|---|
| C − B | M1 | p95 frame time (ms) | log ratio | -0.4576 | [-0.4699, -0.446] | 12 | C 0.8345, B 1.321 |
| C − B | M2 | median frame time (ms) | log ratio | -1.035 | [-1.038, -1.032] | 12 | C 0.393, B 1.104 |
| C − B | M3 | p99 frame time (ms) | log ratio | -0.03337 | [-0.04364, -0.01086] | 12 | C 3.048, B 3.16 |
| C − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, B 0 |
| C − B | M5 | process CPU ms per second | log ratio | -0.4454 | [-0.4534, -0.4369] | 12 | C 53.23, B 83.03 |
| C − B | M6 | main-thread CPU ms per second | log ratio | -0.873 | [-0.8861, -0.8622] | 12 | C 29.5, B 70.59 |
| C − B | M7 | median input latency (ms) | difference | 0.04513 | [-0.06375, 0.1865] | 12 | C 2.492, B 2.435 |
| C − B | M8 | peak RSS (bytes) | difference | 7.447e+07 | [7.378e+07, 7.464e+07] | 12 | C 3.636e+08, B 2.891e+08 |
| C − B | M9 | startup (ms) | difference | 130 | [110, 140] | 12 | C 1065, B 940 |
| C − B | M13 | median draw calls per frame | difference | -141 | [-141, -141] | 12 | C 18, B 159 |
| C − A | M1 | p95 frame time (ms) | log ratio | 0.8734 | [0.8562, 0.8911] | 12 | C 0.8345, A 0.352 |
| C − A | M2 | median frame time (ms) | log ratio | 0.2736 | [0.2675, 0.2797] | 12 | C 0.393, A 0.299 |
| C − A | M3 | p99 frame time (ms) | log ratio | 1.303 | [1.292, 1.318] | 12 | C 3.048, A 0.831 |
| C − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, A 0 |
| C − A | M5 | process CPU ms per second | log ratio | 0.432 | [0.4265, 0.4385] | 12 | C 53.23, A 34.63 |
| C − A | M6 | main-thread CPU ms per second | log ratio | 0.3757 | [0.3686, 0.3864] | 12 | C 29.5, A 20.36 |
| C − A | M8 | peak RSS (bytes) | difference | 1.815e+08 | [1.805e+08, 1.822e+08] | 12 | C 3.636e+08, A 1.817e+08 |
| C − A | M9 | startup (ms) | difference | 420 | [400, 445] | 12 | C 1065, A 640 |
| C − A | M13 | median draw calls per frame | difference | 12 | [12, 12] | 12 | C 18, A 6 |
| B − A | M1 | p95 frame time (ms) | log ratio | 1.328 | [1.318, 1.351] | 12 | B 1.321, A 0.352 |
| B − A | M2 | median frame time (ms) | log ratio | 1.308 | [1.303, 1.313] | 12 | B 1.104, A 0.299 |
| B − A | M3 | p99 frame time (ms) | log ratio | 1.332 | [1.319, 1.344] | 12 | B 3.16, A 0.831 |
| B − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | B 0, A 0 |
| B − A | M5 | process CPU ms per second | log ratio | 0.8761 | [0.869, 0.8887] | 12 | B 83.03, A 34.63 |
| B − A | M6 | main-thread CPU ms per second | log ratio | 1.247 | [1.239, 1.258] | 12 | B 70.59, A 20.36 |
| B − A | M8 | peak RSS (bytes) | difference | 1.072e+08 | [1.064e+08, 1.077e+08] | 12 | B 2.891e+08, A 1.817e+08 |
| B − A | M9 | startup (ms) | difference | 295 | [280, 310] | 12 | B 940, A 640 |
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
        "sha256": "df4f0be3dd71b5bef570386cf565c52a18b0a662374b72b3284400f5d4fd1434"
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
        "sha256": "69d37fbd37b04689e874e189d0a8d9af42988806da4bf2eb10e85abef28fd670"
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
        "bytes": 1017296,
        "sha256": "f57aca12d2c48f3406cf3b159c5977ab5e194db11e77d3a19fe0fc63ea2edb68"
      },
      "library": {
        "bytes": 67348688,
        "sha256": "4c1bc64802de461e2320764d6a0c1e8df64d34292019445c7c0cffce20f7eb0e"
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
    "M3": 1.3326671374510553,
    "M8": 182538240.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.352 | 0.3 | 0.862 |  |  |  |  | 1.837e+08 | 640 | 6 |
| unlimited | 0 | B | 1.312 | 1.105 | 3.154 |  |  |  |  | 2.892e+08 | 920 | 159 |
| unlimited | 0 | C | 0.859 | 0.393 | 3.315 |  |  |  |  | 3.623e+08 | 1060 | 18 |
| unlimited | 1 | B | 1.331 | 1.106 | 3.184 |  |  |  |  | 2.893e+08 | 960 | 159 |
| unlimited | 1 | A | 0.344 | 0.297 | 0.83 |  |  |  |  | 1.813e+08 | 630 | 6 |
| unlimited | 1 | C | 0.86 | 0.394 | 3.102 |  |  |  |  | 3.636e+08 | 1040 | 18 |
| unlimited | 2 | C | 0.836 | 0.39 | 3.069 |  |  |  |  | 3.636e+08 | 1070 | 18 |
| unlimited | 2 | B | 1.318 | 1.101 | 3.16 |  |  |  |  | 2.891e+08 | 930 | 159 |
| unlimited | 2 | A | 0.348 | 0.296 | 0.834 |  |  |  |  | 1.815e+08 | 660 | 6 |
| unlimited | 3 | C | 0.829 | 0.393 | 3.024 |  |  |  |  | 3.638e+08 | 1070 | 18 |
| unlimited | 3 | A | 0.353 | 0.299 | 0.831 |  |  |  |  | 1.837e+08 | 650 | 6 |
| unlimited | 3 | B | 1.305 | 1.101 | 3.137 |  |  |  |  | 2.89e+08 | 950 | 159 |
| unlimited | 4 | A | 0.354 | 0.301 | 0.822 |  |  |  |  | 1.832e+08 | 640 | 6 |
| unlimited | 4 | B | 1.331 | 1.104 | 3.221 |  |  |  |  | 2.914e+08 | 940 | 159 |
| unlimited | 4 | C | 0.832 | 0.391 | 3.01 |  |  |  |  | 3.641e+08 | 1060 | 18 |
| unlimited | 5 | B | 1.323 | 1.104 | 3.182 |  |  |  |  | 2.891e+08 | 940 | 159 |
| unlimited | 5 | A | 0.353 | 0.301 | 0.86 |  |  |  |  | 1.83e+08 | 640 | 6 |
| unlimited | 5 | C | 0.827 | 0.391 | 3.025 |  |  |  |  | 3.635e+08 | 1080 | 18 |
| unlimited | 6 | C | 0.827 | 0.393 | 3.05 |  |  |  |  | 3.637e+08 | 1180 | 18 |
| unlimited | 6 | B | 1.333 | 1.108 | 3.18 |  |  |  |  | 2.889e+08 | 940 | 159 |
| unlimited | 6 | A | 0.354 | 0.301 | 0.823 |  |  |  |  | 1.81e+08 | 630 | 6 |
| unlimited | 7 | C | 0.844 | 0.393 | 3.122 |  |  |  |  | 3.636e+08 | 1080 | 18 |
| unlimited | 7 | A | 0.351 | 0.298 | 0.848 |  |  |  |  | 1.81e+08 | 630 | 6 |
| unlimited | 7 | B | 1.318 | 1.104 | 3.154 |  |  |  |  | 2.891e+08 | 960 | 159 |
| unlimited | 8 | A | 0.352 | 0.3 | 0.826 |  |  |  |  | 1.817e+08 | 650 | 6 |
| unlimited | 8 | B | 1.305 | 1.103 | 3.16 |  |  |  |  | 2.89e+08 | 920 | 159 |
| unlimited | 8 | C | 0.83 | 0.391 | 3.039 |  |  |  |  | 3.635e+08 | 1060 | 18 |
| unlimited | 9 | B | 1.368 | 1.099 | 3.144 |  |  |  |  | 2.891e+08 | 930 | 159 |
| unlimited | 9 | A | 0.344 | 0.296 | 0.831 |  |  |  |  | 1.817e+08 | 640 | 6 |
| unlimited | 9 | C | 0.837 | 0.393 | 3.108 |  |  |  |  | 3.635e+08 | 1070 | 18 |
| unlimited | 10 | C | 0.874 | 0.397 | 3.047 |  |  |  |  | 3.638e+08 | 1030 | 18 |
| unlimited | 10 | B | 1.385 | 1.111 | 3.176 |  |  |  |  | 2.89e+08 | 930 | 159 |
| unlimited | 10 | A | 0.352 | 0.299 | 0.84 |  |  |  |  | 1.824e+08 | 640 | 6 |
| unlimited | 11 | C | 0.833 | 0.393 | 3.041 |  |  |  |  | 3.635e+08 | 1040 | 18 |
| unlimited | 11 | A | 0.348 | 0.296 | 0.827 |  |  |  |  | 1.818e+08 | 680 | 6 |
| unlimited | 11 | B | 1.319 | 1.114 | 3.152 |  |  |  |  | 2.892e+08 | 950 | 159 |
| presented | 0 | A |  |  |  | 0 | 34.46 | 20.2 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 83.07 | 70.5 | 2.54 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 53.15 | 29.42 | 2.506 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 84.19 | 71.5 | 2.535 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.79 | 20.36 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 53.77 | 29.89 | 2.464 |  |  |  |
| presented | 2 | C |  |  |  | 0 | 53.67 | 29.59 | 2.414 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 84.58 | 71.84 | 2.386 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 34.61 | 20.36 |  |  |  |  |
| presented | 3 | C |  |  |  | 0 | 53.12 | 29.4 | 2.436 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.79 | 20.36 |  |  |  |  |
| presented | 3 | B |  |  |  | 0 | 82.66 | 70.14 | 2.426 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.96 | 20.53 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 83.04 | 70.51 | 2.462 |  |  |  |
| presented | 4 | C |  |  |  | 0 | 53.65 | 29.58 | 2.574 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 82.38 | 70.35 | 2.295 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.44 | 20.36 |  |  |  |  |
| presented | 5 | C |  |  |  | 0.0002778 | 55.29 | 30.74 | 2.912 |  |  |  |
| presented | 6 | C |  |  |  | 0 | 53.29 | 29.57 | 2.523 |  |  |  |
| presented | 6 | B |  |  |  | 0.002222 | 89.74 | 76.17 | 3.445 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.4 | 20.04 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 52.94 | 29.22 | 2.414 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.63 | 20.2 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 83.19 | 70.83 | 2.47 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.8 | 20.37 |  |  |  |  |
| presented | 8 | B |  |  |  | 0 | 82.85 | 70.66 | 2.418 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 52.94 | 29.39 | 2.444 |  |  |  |
| presented | 9 | B |  |  |  | 0 | 82.88 | 70.35 | 2.377 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.64 | 20.37 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 53.62 | 29.9 | 2.596 |  |  |  |
| presented | 10 | C |  |  |  | 0 | 53 | 29.42 | 2.478 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 82.52 | 70.16 | 2.291 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 34.63 | 20.37 |  |  |  |  |
| presented | 11 | C |  |  |  | 0 | 53.18 | 29.43 | 2.537 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.31 | 20.21 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 83.02 | 70.66 | 2.444 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.81 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.81 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.82 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.93 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.01 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.01 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 1.01 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.01 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.17 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.17 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.24 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.19 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.26 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.38 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.39 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.49 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.53 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.45 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.49 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.53 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.57 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.57 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.71 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.76 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.76 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.78 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.81 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.93 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.93 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.94 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.86 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.81 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.81 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.83 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.70 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.26 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.11 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.03 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.11 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.04 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.50 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.77 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.57 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.48 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.27 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.30 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.14 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.11 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.06 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.26 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.20 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.09 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.35 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.21 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.68 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.30 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.35 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.37 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.38 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.11 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.04 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.12 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.12 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.10 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.03 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.29 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.24 | powersave |  |
