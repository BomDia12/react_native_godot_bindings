# HUD comparison report

## Comparisons

| Comparison | Measure | Name | Scale | Estimate | 95% interval | Slots | Medians |
|---|---|---|---|---|---|---|---|
| C − B | M1 | p95 frame time (ms) | log ratio | -0.4579 | [-0.4773, -0.4507] | 12 | C 0.836, B 1.323 |
| C − B | M2 | median frame time (ms) | log ratio | -1.032 | [-1.039, -1.024] | 12 | C 0.3925, B 1.102 |
| C − B | M3 | p99 frame time (ms) | log ratio | -0.0223 | [-0.03357, -0.01126] | 12 | C 3.106, B 3.18 |
| C − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, B 0 |
| C − B | M5 | process CPU ms per second | log ratio | -0.4295 | [-0.4398, -0.4194] | 12 | C 54.06, B 83.4 |
| C − B | M6 | main-thread CPU ms per second | log ratio | -0.8556 | [-0.8706, -0.8387] | 12 | C 29.98, B 70.85 |
| C − B | M7 | median input latency (ms) | difference | 0.0565 | [-0.052, 0.12] | 12 | C 2.463, B 2.423 |
| C − B | M8 | peak RSS (bytes) | difference | 7.479e+07 | [7.472e+07, 7.484e+07] | 12 | C 3.64e+08, B 2.892e+08 |
| C − B | M9 | startup (ms) | difference | 135 | [110, 170] | 12 | C 1065, B 930 |
| C − B | M13 | median draw calls per frame | difference | -141 | [-141, -141] | 12 | C 18, B 159 |
| C − A | M1 | p95 frame time (ms) | log ratio | 0.8668 | [0.8577, 0.88] | 12 | C 0.836, A 0.3515 |
| C − A | M2 | median frame time (ms) | log ratio | 0.2725 | [0.2638, 0.2813] | 12 | C 0.3925, A 0.298 |
| C − A | M3 | p99 frame time (ms) | log ratio | 1.321 | [1.3, 1.341] | 12 | C 3.106, A 0.8265 |
| C − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, A 0 |
| C − A | M5 | process CPU ms per second | log ratio | 0.4461 | [0.4359, 0.4631] | 12 | C 54.06, A 34.71 |
| C − A | M6 | main-thread CPU ms per second | log ratio | 0.3922 | [0.3797, 0.4061] | 12 | C 29.98, A 20.3 |
| C − A | M8 | peak RSS (bytes) | difference | 1.823e+08 | [1.822e+08, 1.825e+08] | 12 | C 3.64e+08, A 1.817e+08 |
| C − A | M9 | startup (ms) | difference | 415 | [390, 460] | 12 | C 1065, A 650 |
| C − A | M13 | median draw calls per frame | difference | 12 | [12, 12] | 12 | C 18, A 6 |
| B − A | M1 | p95 frame time (ms) | log ratio | 1.329 | [1.316, 1.345] | 12 | B 1.323, A 0.3515 |
| B − A | M2 | median frame time (ms) | log ratio | 1.304 | [1.299, 1.308] | 12 | B 1.102, A 0.298 |
| B − A | M3 | p99 frame time (ms) | log ratio | 1.347 | [1.333, 1.358] | 12 | B 3.18, A 0.8265 |
| B − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | B 0, A 0 |
| B − A | M5 | process CPU ms per second | log ratio | 0.8789 | [0.8683, 0.8892] | 12 | B 83.4, A 34.71 |
| B − A | M6 | main-thread CPU ms per second | log ratio | 1.247 | [1.236, 1.26] | 12 | B 70.85, A 20.3 |
| B − A | M8 | peak RSS (bytes) | difference | 1.075e+08 | [1.074e+08, 1.077e+08] | 12 | B 2.892e+08, A 1.817e+08 |
| B − A | M9 | startup (ms) | difference | 290 | [255, 310] | 12 | B 930, A 650 |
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
        "sha256": "c4b8a7e20f2ba9932f7d926962483c7befd0d5894a4a7c3767d6cfc42c8e68fe"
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
        "sha256": "0a490c1009650c9847bb9d051ab0bcade9458800b3e21a5026ebbb4a876858ab"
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
        "sha256": "76d0716d107e6733af7b8d3adadcb8734a447c8c9db7cf28f295216ad38f24af"
      },
      "library": {
        "bytes": 67365072,
        "sha256": "65b1f93b1986e6392383ada0600b1770809a06f39969c2025cc8c6d418305a2a"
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
    "M3": 1.3578376963396468,
    "M8": 182640640.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.357 | 0.303 | 0.83 |  |  |  |  | 1.814e+08 | 640 | 6 |
| unlimited | 0 | B | 1.377 | 1.106 | 3.193 |  |  |  |  | 2.891e+08 | 920 | 159 |
| unlimited | 0 | C | 0.835 | 0.393 | 3.13 |  |  |  |  | 3.638e+08 | 1050 | 18 |
| unlimited | 1 | B | 1.304 | 1.101 | 3.199 |  |  |  |  | 2.891e+08 | 930 | 159 |
| unlimited | 1 | A | 0.35 | 0.298 | 0.84 |  |  |  |  | 1.819e+08 | 650 | 6 |
| unlimited | 1 | C | 0.827 | 0.396 | 3.065 |  |  |  |  | 3.639e+08 | 1080 | 18 |
| unlimited | 2 | C | 0.834 | 0.388 | 3.078 |  |  |  |  | 3.64e+08 | 1120 | 18 |
| unlimited | 2 | B | 1.317 | 1.102 | 3.173 |  |  |  |  | 2.892e+08 | 970 | 159 |
| unlimited | 2 | A | 0.353 | 0.298 | 0.817 |  |  |  |  | 1.819e+08 | 620 | 6 |
| unlimited | 3 | C | 0.866 | 0.395 | 3.143 |  |  |  |  | 3.641e+08 | 1050 | 18 |
| unlimited | 3 | A | 0.352 | 0.298 | 0.823 |  |  |  |  | 1.818e+08 | 660 | 6 |
| unlimited | 3 | B | 1.369 | 1.099 | 3.142 |  |  |  |  | 2.892e+08 | 970 | 159 |
| unlimited | 4 | A | 0.353 | 0.3 | 0.834 |  |  |  |  | 1.82e+08 | 720 | 6 |
| unlimited | 4 | B | 1.38 | 1.102 | 3.162 |  |  |  |  | 2.892e+08 | 930 | 159 |
| unlimited | 4 | C | 0.839 | 0.39 | 3.025 |  |  |  |  | 3.64e+08 | 1030 | 18 |
| unlimited | 5 | B | 1.309 | 1.1 | 3.188 |  |  |  |  | 2.891e+08 | 930 | 159 |
| unlimited | 5 | A | 0.351 | 0.3 | 0.825 |  |  |  |  | 1.814e+08 | 650 | 6 |
| unlimited | 5 | C | 0.84 | 0.392 | 3.116 |  |  |  |  | 3.639e+08 | 1120 | 18 |
| unlimited | 6 | C | 0.846 | 0.396 | 3.162 |  |  |  |  | 3.64e+08 | 1050 | 18 |
| unlimited | 6 | B | 1.33 | 1.101 | 3.207 |  |  |  |  | 2.892e+08 | 930 | 159 |
| unlimited | 6 | A | 0.348 | 0.298 | 0.816 |  |  |  |  | 1.817e+08 | 650 | 6 |
| unlimited | 7 | C | 0.836 | 0.392 | 3.062 |  |  |  |  | 3.639e+08 | 1070 | 18 |
| unlimited | 7 | A | 0.357 | 0.301 | 0.841 |  |  |  |  | 1.818e+08 | 640 | 6 |
| unlimited | 7 | B | 1.302 | 1.094 | 3.157 |  |  |  |  | 2.892e+08 | 950 | 159 |
| unlimited | 8 | A | 0.356 | 0.299 | 0.845 |  |  |  |  | 1.817e+08 | 670 | 6 |
| unlimited | 8 | B | 1.321 | 1.097 | 3.122 |  |  |  |  | 2.891e+08 | 950 | 159 |
| unlimited | 8 | C | 0.828 | 0.393 | 3.095 |  |  |  |  | 3.64e+08 | 1060 | 18 |
| unlimited | 9 | B | 1.331 | 1.111 | 3.174 |  |  |  |  | 2.892e+08 | 920 | 159 |
| unlimited | 9 | A | 0.349 | 0.296 | 0.814 |  |  |  |  | 1.811e+08 | 710 | 6 |
| unlimited | 9 | C | 0.836 | 0.391 | 3.118 |  |  |  |  | 3.638e+08 | 1090 | 18 |
| unlimited | 10 | C | 0.832 | 0.386 | 3.043 |  |  |  |  | 3.64e+08 | 1160 | 18 |
| unlimited | 10 | B | 1.315 | 1.103 | 3.187 |  |  |  |  | 2.891e+08 | 930 | 159 |
| unlimited | 10 | A | 0.347 | 0.298 | 0.828 |  |  |  |  | 1.813e+08 | 630 | 6 |
| unlimited | 11 | C | 0.841 | 0.398 | 3.212 |  |  |  |  | 3.64e+08 | 1040 | 18 |
| unlimited | 11 | A | 0.351 | 0.298 | 0.814 |  |  |  |  | 1.816e+08 | 630 | 6 |
| unlimited | 11 | B | 1.324 | 1.102 | 3.206 |  |  |  |  | 2.892e+08 | 940 | 159 |
| presented | 0 | A |  |  |  | 0.0002778 | 35.16 | 20.72 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 82.39 | 69.99 | 2.334 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 54.01 | 30.06 | 2.51 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 82.59 | 70.05 | 2.413 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.45 | 20.19 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 53.45 | 29.9 | 2.558 |  |  |  |
| presented | 2 | C |  |  |  | 0 | 54.65 | 30.75 | 2.511 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 82.88 | 70.31 | 2.433 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35 | 20.73 |  |  |  |  |
| presented | 3 | C |  |  |  | 0 | 53.29 | 29.23 | 2.433 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.79 | 20.19 |  |  |  |  |
| presented | 3 | B |  |  |  | 0 | 83.88 | 71.18 | 2.669 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.97 | 20.54 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 82.39 | 70.16 | 2.331 |  |  |  |
| presented | 4 | C |  |  |  | 0 | 54.99 | 31.09 | 2.469 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 82.88 | 70.51 | 2.296 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.78 | 20.53 |  |  |  |  |
| presented | 5 | C |  |  |  | 0 | 53.62 | 29.73 | 2.459 |  |  |  |
| presented | 6 | C |  |  |  | 0 | 53.64 | 29.74 | 2.422 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 83.14 | 70.59 | 2.44 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.45 | 20.19 |  |  |  |  |
| presented | 7 | C |  |  |  | 0.0002778 | 56.98 | 31.25 | 2.732 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.97 | 20.54 |  |  |  |  |
| presented | 7 | B |  |  |  | 0.001944 | 86.25 | 73.35 | 2.724 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.59 | 20.22 |  |  |  |  |
| presented | 8 | B |  |  |  | 0 | 83.83 | 71.31 | 2.373 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 53.3 | 29.41 | 2.462 |  |  |  |
| presented | 9 | B |  |  |  | 0 | 84.02 | 71.47 | 2.595 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.64 | 20.37 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 54.12 | 30.07 | 2.413 |  |  |  |
| presented | 10 | C |  |  |  | 0 | 54.15 | 29.75 | 2.425 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 83.88 | 71.18 | 2.397 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 33.97 | 20.04 |  |  |  |  |
| presented | 11 | C |  |  |  | 0 | 55.69 | 31.27 | 2.465 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.45 | 20.19 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 83.66 | 71.11 | 2.435 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.43 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.48 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.52 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.59 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.67 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.67 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.87 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.12 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.11 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.10 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.09 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.17 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.13 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.13 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 2.95 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 2.57 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 2.41 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 2.30 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 2.25 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 2.25 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 2.13 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 2.13 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 2.04 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.95 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.88 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.89 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.82 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.85 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.74 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.74 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.70 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.97 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 2.05 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.96 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.81 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.74 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.44 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.25 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.30 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.15 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.10 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.06 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.10 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.24 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.20 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.41 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.14 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.04 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.22 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.10 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.28 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.24 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.15 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.12 | powersave |  |
| presented | 7 | A | 1 | True |  | 1.62 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.35 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.45 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.33 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.54 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.43 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.16 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.59 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.76 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.87 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.34 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.30 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.20 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.20 | powersave |  |
