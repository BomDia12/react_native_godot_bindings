# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.253 | -0.5167 | [-0.5413, -0.5035] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.3006 | -0.6427 | [-0.6518, -0.6373] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.2057 | -0.3343 | [-0.387, -0.2999] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.3359 | [-0.3432, -0.3281] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.584 | [-0.5917, -0.5746] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.3526 | [0.3445, 0.3645] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 4.388e+07 | [4.274e+07, 4.504e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 35 | [10, 60] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.8685, C 0.5215
- M2 (median frame time (ms)): B 0.713, C 0.3755
- M3 (p99 frame time (ms)): B 1.095, C 0.783
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 56.07, C 40.07
- M6 (main-thread CPU ms per second): B 43.14, C 24.04
- M7 (median input latency (ms)): B 1.041, C 1.389
- M8 (peak RSS (bytes)): B 2.102e+08, C 2.551e+08
- M9 (startup (ms)): B 670, C 710

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.10403571428571429,
      "maxMs": 0.592
    },
    "layout": {
      "p95MeanMs": 0.09507142857142858,
      "maxMs": 0.557
    },
    "mount": {
      "p95MeanMs": 0.028726190476190475,
      "maxMs": 0.076
    }
  },
  "M13": {
    "perSlot": {
      "0": -141.0,
      "1": -141.0,
      "2": -141.0,
      "3": -141.0,
      "4": -141.0,
      "5": -141.0,
      "6": -141.0,
      "7": -141.0,
      "8": -141.0,
      "9": -141.0,
      "10": -141.0,
      "11": -141.0
    },
    "medians": {
      "A": 6.0,
      "B": 159.0,
      "C": 18.0
    }
  },
  "C-A": {
    "M1": {
      "estimate": 0.38528719055746674,
      "interval": [
        0.3672055331910663,
        0.40311216258945815
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.2248355165980029,
      "interval": [
        0.21608400417480728,
        0.2344506222289013
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 0.6975760568038447,
      "interval": [
        0.6705335469696571,
        0.7421866141977074
      ],
      "scale": "log ratio"
    },
    "M4": {
      "estimate": 0.0,
      "interval": [
        0.0,
        0.0
      ],
      "scale": "difference"
    },
    "M5": {
      "estimate": 0.15578903104963945,
      "interval": [
        0.14952913197718126,
        0.16577049630152307
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.19150733768963546,
      "interval": [
        0.17584266631819767,
        0.20640193312713578
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 71811072.0,
      "interval": [
        70750208.0,
        72929280.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 74.99999995343424,
      "interval": [
        45.000000041909516,
        94.99999985564546
      ],
      "scale": "difference"
    }
  },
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
  "level": 0.996875,
  "slotsPerCheck": 4,
  "budgets": {
    "M1": 0.42255776816943175,
    "M4": 0.0,
    "M7": 1.43075,
    "M8": 74262528.0,
    "M9": 104.99999998137349,
    "M10.commit": 0.11614285714285714,
    "M10.layout": 0.10620238095238095,
    "M10.mount": 0.03283333333333333,
    "M13": 18.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.362 | 0.3 | 0.403 |  |  |  |  | 1.808e+08 | 640 | 6 |
| unlimited | 0 | B | 0.87 | 0.712 | 1.088 |  |  |  |  | 2.121e+08 | 660 | 159 |
| unlimited | 0 | C | 0.525 | 0.376 | 0.78 |  |  |  |  | 2.55e+08 | 750 | 18 |
| unlimited | 1 | B | 0.966 | 0.716 | 1.308 |  |  |  |  | 2.102e+08 | 740 | 159 |
| unlimited | 1 | A | 0.371 | 0.299 | 0.434 |  |  |  |  | 1.829e+08 | 740 | 6 |
| unlimited | 1 | C | 0.546 | 0.378 | 0.809 |  |  |  |  | 2.554e+08 | 730 | 18 |
| unlimited | 2 | C | 0.53 | 0.381 | 0.837 |  |  |  |  | 2.551e+08 | 720 | 18 |
| unlimited | 2 | B | 0.87 | 0.719 | 1.094 |  |  |  |  | 2.102e+08 | 730 | 159 |
| unlimited | 2 | A | 0.348 | 0.298 | 0.38 |  |  |  |  | 1.834e+08 | 690 | 6 |
| unlimited | 3 | C | 0.511 | 0.373 | 0.78 |  |  |  |  | 2.552e+08 | 710 | 18 |
| unlimited | 3 | A | 0.369 | 0.304 | 0.407 |  |  |  |  | 1.849e+08 | 630 | 6 |
| unlimited | 3 | B | 0.869 | 0.716 | 1.095 |  |  |  |  | 2.101e+08 | 670 | 159 |
| unlimited | 4 | A | 0.348 | 0.299 | 0.388 |  |  |  |  | 1.855e+08 | 630 | 6 |
| unlimited | 4 | B | 0.867 | 0.712 | 1.095 |  |  |  |  | 2.102e+08 | 690 | 159 |
| unlimited | 4 | C | 0.517 | 0.369 | 0.779 |  |  |  |  | 2.551e+08 | 690 | 18 |
| unlimited | 5 | B | 0.871 | 0.715 | 1.095 |  |  |  |  | 2.122e+08 | 650 | 159 |
| unlimited | 5 | A | 0.355 | 0.302 | 0.397 |  |  |  |  | 1.813e+08 | 640 | 6 |
| unlimited | 5 | C | 0.522 | 0.376 | 0.787 |  |  |  |  | 2.528e+08 | 740 | 18 |
| unlimited | 6 | C | 0.521 | 0.379 | 0.78 |  |  |  |  | 2.528e+08 | 730 | 18 |
| unlimited | 6 | B | 0.864 | 0.713 | 1.079 |  |  |  |  | 2.103e+08 | 670 | 159 |
| unlimited | 6 | A | 0.355 | 0.302 | 0.391 |  |  |  |  | 1.812e+08 | 640 | 6 |
| unlimited | 7 | C | 0.532 | 0.375 | 0.848 |  |  |  |  | 2.53e+08 | 710 | 18 |
| unlimited | 7 | A | 0.348 | 0.2985 | 0.381 |  |  |  |  | 1.831e+08 | 620 | 6 |
| unlimited | 7 | B | 0.867 | 0.713 | 1.099 |  |  |  |  | 2.102e+08 | 700 | 159 |
| unlimited | 8 | A | 0.354 | 0.299 | 0.389 |  |  |  |  | 1.814e+08 | 610 | 6 |
| unlimited | 8 | B | 0.864 | 0.713 | 1.094 |  |  |  |  | 2.121e+08 | 680 | 159 |
| unlimited | 8 | C | 0.523 | 0.375 | 0.787 |  |  |  |  | 2.529e+08 | 710 | 18 |
| unlimited | 9 | B | 0.865 | 0.711 | 1.092 |  |  |  |  | 2.102e+08 | 670 | 159 |
| unlimited | 9 | A | 0.35 | 0.298 | 0.382 |  |  |  |  | 1.832e+08 | 640 | 6 |
| unlimited | 9 | C | 0.503 | 0.371 | 0.774 |  |  |  |  | 2.547e+08 | 690 | 18 |
| unlimited | 10 | C | 0.519 | 0.378 | 0.786 |  |  |  |  | 2.553e+08 | 690 | 18 |
| unlimited | 10 | B | 0.868 | 0.712 | 1.091 |  |  |  |  | 2.101e+08 | 640 | 159 |
| unlimited | 10 | A | 0.349 | 0.296 | 0.377 |  |  |  |  | 1.811e+08 | 630 | 6 |
| unlimited | 11 | C | 0.508 | 0.37 | 0.764 |  |  |  |  | 2.553e+08 | 710 | 18 |
| unlimited | 11 | A | 0.353 | 0.299 | 0.382 |  |  |  |  | 1.81e+08 | 630 | 6 |
| unlimited | 11 | B | 0.903 | 0.722 | 1.18 |  |  |  |  | 2.103e+08 | 650 | 159 |
| presented | 0 | A |  |  |  | 0 | 34.47 | 20.2 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 55.99 | 43.12 | 1.046 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 40.23 | 24.44 | 1.4 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 56.4 | 43.15 | 1.026 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.47 | 20.03 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 40.07 | 24.04 | 1.382 |  |  |  |
| presented | 2 | C |  |  |  | 0 | 40.08 | 24.05 | 1.403 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 56.49 | 43.46 | 1.045 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 34.11 | 19.85 |  |  |  |  |
| presented | 3 | C |  |  |  | 0 | 40.09 | 23.89 | 1.371 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.47 | 20.2 |  |  |  |  |
| presented | 3 | B |  |  |  | 0 | 55.29 | 42.6 | 1.01 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.92 | 20.22 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 56.22 | 43.34 | 1.05 |  |  |  |
| presented | 4 | C |  |  |  | 0 | 39.6 | 23.73 | 1.39 |  |  |  |
| presented | 5 | B |  |  |  | 0.0002778 | 56.99 | 43.96 | 1.07 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.13 | 19.86 |  |  |  |  |
| presented | 5 | C |  |  |  | 0 | 41.63 | 24.91 | 1.448 |  |  |  |
| presented | 6 | C |  |  |  | 0 | 40.11 | 24.07 | 1.413 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 55.69 | 42.81 | 1.03 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.3 | 19.7 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 39.58 | 24.05 | 1.363 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 33.95 | 19.69 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 55.51 | 42.63 | 1.028 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.11 | 19.68 |  |  |  |  |
| presented | 8 | B |  |  |  | 0 | 55.29 | 42.43 | 1.018 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 39.76 | 23.72 | 1.363 |  |  |  |
| presented | 9 | B |  |  |  | 0 | 56.14 | 43.44 | 1.059 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 33.97 | 19.53 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 40.27 | 24.4 | 1.411 |  |  |  |
| presented | 10 | C |  |  |  | 0 | 39.77 | 23.89 | 1.378 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 56.33 | 43.62 | 1.04 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 33.74 | 19.54 |  |  |  |  |
| presented | 11 | C |  |  |  | 0 | 39.58 | 23.55 | 1.387 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.14 | 20.04 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 55.96 | 42.93 | 1.042 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 1.50 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 1.50 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 1.46 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.55 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.74 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.76 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 1.70 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.73 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.67 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.67 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.77 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.87 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.88 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.89 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.90 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.83 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.94 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.94 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.95 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.96 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.96 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 2.04 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 2.04 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 2.03 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.95 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.95 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.87 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.74 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.92 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.85 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.78 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.72 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.66 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.66 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.61 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.64 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.50 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.48 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.31 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.52 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.87 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.72 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.38 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.41 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.36 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.12 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.49 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.16 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.49 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.35 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.16 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.28 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.46 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.88 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.84 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.42 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.23 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.30 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.16 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.28 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.23 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.20 | powersave |  |
| presented | 9 | A | 1 | True |  | 1.92 | powersave |  |
| presented | 9 | C | 1 | True |  | 1.06 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.26 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.36 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.66 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.40 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.19 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.31 | powersave |  |
