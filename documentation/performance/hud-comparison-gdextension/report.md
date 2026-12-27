# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2513 | -0.4909 | [-0.5014, -0.4723] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2975 | -0.6094 | [-0.616, -0.5987] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.2034 | -0.3034 | [-0.3122, -0.2931] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.3177 | [-0.3267, -0.3105] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.5544 | [-0.5632, -0.5463] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.3958 | [0.3818, 0.4105] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 4.239e+07 | [4.13e+07, 4.336e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 30 | [10, 50] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.875, C 0.5335
- M2 (median frame time (ms)): B 0.7215, C 0.3915
- M3 (p99 frame time (ms)): B 1.109, C 0.8195
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 56.22, C 40.91
- M6 (main-thread CPU ms per second): B 43.47, C 24.89
- M7 (median input latency (ms)): B 1.048, C 1.44
- M8 (peak RSS (bytes)): B 2.306e+08, C 2.726e+08
- M9 (startup (ms)): B 680, C 710

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.07351190476190476,
      "maxMs": 0.362
    },
    "layout": {
      "p95MeanMs": 0.06508333333333334,
      "maxMs": 0.338
    },
    "mount": {
      "p95MeanMs": 0.025833333333333333,
      "maxMs": 0.062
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
      "estimate": 0.36841304771128847,
      "interval": [
        0.3534768028219798,
        0.38240142501814745
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.2135992132086953,
      "interval": [
        0.20541789604935964,
        0.2258135245787057
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 0.7183427235392912,
      "interval": [
        0.6822376568626254,
        0.7295567633786615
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
      "estimate": 0.1535408651582051,
      "interval": [
        0.14771679106160623,
        0.16196277727975253
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.18535437877318314,
      "interval": [
        0.17975458861566931,
        0.19202955593086196
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 67309568.0,
      "interval": [
        66562048.0,
        68104192.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 74.99999989522618,
      "interval": [
        54.99999993480748,
        95.00000008847604
      ],
      "scale": "difference"
    }
  },
  "M12": {
    "A": {
      "arm": "A",
      "editor": {
        "sha256": "282e94c68452b889e85f8ce42bc08ddc3bab8fce0633c567ddd4856c02e1942a"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "binary": {
        "bytes": 75827976,
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "pck": {
        "bytes": 40280,
        "sha256": "2a5e158e0ffe83fff4d2c028edfe849df448962dc96076414daf69cd51270e5e"
      }
    },
    "B": {
      "arm": "B",
      "editor": {
        "sha256": "282e94c68452b889e85f8ce42bc08ddc3bab8fce0633c567ddd4856c02e1942a"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "binary": {
        "bytes": 75827976,
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "pck": {
        "bytes": 40280,
        "sha256": "792d0739a32d146d83e15958bdbb5d025ade09b18162fc8e255e641b4e994de1"
      }
    },
    "C": {
      "arm": "C",
      "editor": {
        "sha256": "282e94c68452b889e85f8ce42bc08ddc3bab8fce0633c567ddd4856c02e1942a"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "binary": {
        "bytes": 75827976,
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "pck": {
        "bytes": 965536,
        "sha256": "03fe7fb1b7615b1b34c2e06b096213195df21f59829923e5cb49065b8c089e8d"
      },
      "library": {
        "bytes": 64915536,
        "sha256": "e9c6d42744495889989a0c7e7086f787a32ba530b21724160d3b1aa3219660d8"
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
    "M1": 0.40254320373974617,
    "M4": 0.0,
    "M7": 1.4757500000000001,
    "M8": 69025792.0,
    "M9": 130.000000004657,
    "M10.commit": 0.077,
    "M10.layout": 0.06783333333333333,
    "M10.mount": 0.0288,
    "M13": 18.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.369 | 0.318 | 0.395 |  |  |  |  | 2.058e+08 | 620 | 6 |
| unlimited | 0 | B | 0.871 | 0.719 | 1.104 |  |  |  |  | 2.308e+08 | 650 | 159 |
| unlimited | 0 | C | 0.537 | 0.391 | 0.813 |  |  |  |  | 2.738e+08 | 700 | 18 |
| unlimited | 1 | B | 0.871 | 0.721 | 1.103 |  |  |  |  | 2.298e+08 | 670 | 159 |
| unlimited | 1 | A | 0.362 | 0.312 | 0.393 |  |  |  |  | 2.051e+08 | 650 | 6 |
| unlimited | 1 | C | 0.534 | 0.39 | 0.82 |  |  |  |  | 2.727e+08 | 690 | 18 |
| unlimited | 2 | C | 0.532 | 0.392 | 0.812 |  |  |  |  | 2.739e+08 | 700 | 18 |
| unlimited | 2 | B | 0.876 | 0.721 | 1.108 |  |  |  |  | 2.308e+08 | 640 | 159 |
| unlimited | 2 | A | 0.364 | 0.314 | 0.393 |  |  |  |  | 2.051e+08 | 620 | 6 |
| unlimited | 3 | C | 0.533 | 0.392 | 0.819 |  |  |  |  | 2.719e+08 | 700 | 18 |
| unlimited | 3 | A | 0.37 | 0.319 | 0.402 |  |  |  |  | 2.053e+08 | 660 | 6 |
| unlimited | 3 | B | 0.872 | 0.721 | 1.109 |  |  |  |  | 2.307e+08 | 690 | 159 |
| unlimited | 4 | A | 0.368 | 0.316 | 0.397 |  |  |  |  | 2.054e+08 | 620 | 6 |
| unlimited | 4 | B | 0.867 | 0.72 | 1.101 |  |  |  |  | 2.302e+08 | 750 | 159 |
| unlimited | 4 | C | 0.528 | 0.391 | 0.814 |  |  |  |  | 2.739e+08 | 720 | 18 |
| unlimited | 5 | B | 0.88 | 0.722 | 1.107 |  |  |  |  | 2.323e+08 | 680 | 159 |
| unlimited | 5 | A | 0.366 | 0.314 | 0.394 |  |  |  |  | 2.054e+08 | 640 | 6 |
| unlimited | 5 | C | 0.555 | 0.396 | 0.832 |  |  |  |  | 2.719e+08 | 720 | 18 |
| unlimited | 6 | C | 0.586 | 0.409 | 0.87 |  |  |  |  | 2.739e+08 | 740 | 18 |
| unlimited | 6 | B | 0.908 | 0.737 | 1.158 |  |  |  |  | 2.296e+08 | 730 | 159 |
| unlimited | 6 | A | 0.435 | 0.333 | 0.532 |  |  |  |  | 2.073e+08 | 630 | 6 |
| unlimited | 7 | C | 0.527 | 0.391 | 0.82 |  |  |  |  | 2.722e+08 | 730 | 18 |
| unlimited | 7 | A | 0.37 | 0.319 | 0.4 |  |  |  |  | 2.057e+08 | 690 | 6 |
| unlimited | 7 | B | 0.883 | 0.725 | 1.127 |  |  |  |  | 2.302e+08 | 680 | 159 |
| unlimited | 8 | A | 0.375 | 0.321 | 0.417 |  |  |  |  | 2.05e+08 | 650 | 6 |
| unlimited | 8 | B | 0.874 | 0.722 | 1.11 |  |  |  |  | 2.303e+08 | 680 | 159 |
| unlimited | 8 | C | 0.531 | 0.389 | 0.816 |  |  |  |  | 2.726e+08 | 710 | 18 |
| unlimited | 9 | B | 0.882 | 0.724 | 1.154 |  |  |  |  | 2.307e+08 | 700 | 159 |
| unlimited | 9 | A | 0.368 | 0.316 | 0.401 |  |  |  |  | 2.072e+08 | 640 | 6 |
| unlimited | 9 | C | 0.536 | 0.394 | 0.83 |  |  |  |  | 2.717e+08 | 690 | 18 |
| unlimited | 10 | C | 0.543 | 0.403 | 0.833 |  |  |  |  | 2.745e+08 | 710 | 18 |
| unlimited | 10 | B | 0.865 | 0.716 | 1.097 |  |  |  |  | 2.305e+08 | 680 | 159 |
| unlimited | 10 | A | 0.371 | 0.315 | 0.401 |  |  |  |  | 2.053e+08 | 630 | 6 |
| unlimited | 11 | C | 0.527 | 0.388 | 0.816 |  |  |  |  | 2.726e+08 | 780 | 18 |
| unlimited | 11 | A | 0.368 | 0.316 | 0.408 |  |  |  |  | 2.056e+08 | 630 | 6 |
| unlimited | 11 | B | 0.878 | 0.728 | 1.115 |  |  |  |  | 2.319e+08 | 670 | 159 |
| presented | 0 | A |  |  |  | 0 | 34.95 | 20.87 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 56.13 | 43.43 | 1.039 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 41.26 | 25.13 | 1.45 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 56.55 | 43.65 | 1.042 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.78 | 20.53 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 40.59 | 24.72 | 1.438 |  |  |  |
| presented | 2 | C |  |  |  | 0 | 40.76 | 24.89 | 1.457 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 55.71 | 42.97 | 1.057 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.13 | 20.7 |  |  |  |  |
| presented | 3 | C |  |  |  | 0 | 40.91 | 24.95 | 1.44 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 35.13 | 20.7 |  |  |  |  |
| presented | 3 | B |  |  |  | 0 | 55.89 | 43.15 | 1.035 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 35.5 | 21.06 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 56.71 | 43.66 | 1.049 |  |  |  |
| presented | 4 | C |  |  |  | 0 | 41.08 | 25.05 | 1.421 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 56.22 | 43.48 | 1.05 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.79 | 20.53 |  |  |  |  |
| presented | 5 | C |  |  |  | 0 | 41.46 | 25.41 | 1.494 |  |  |  |
| presented | 6 | C |  |  |  | 0 | 41.08 | 24.88 | 1.456 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 56.13 | 43.26 | 1.045 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.75 | 20.55 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 41.09 | 25.06 | 1.45 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 35.82 | 21.05 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 55.96 | 42.76 | 1.038 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.98 | 20.88 |  |  |  |  |
| presented | 8 | B |  |  |  | 0 | 56.23 | 43.49 | 1.047 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 40.76 | 24.89 | 1.429 |  |  |  |
| presented | 9 | B |  |  |  | 0 | 57.11 | 43.92 | 1.067 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 35.12 | 20.53 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 40.9 | 24.88 | 1.436 |  |  |  |
| presented | 10 | C |  |  |  | 0 | 40.92 | 24.79 | 1.439 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 56.34 | 43.47 | 1.048 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 35.34 | 20.73 |  |  |  |  |
| presented | 11 | C |  |  |  | 0 | 40.74 | 24.88 | 1.415 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.79 | 20.53 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 56.96 | 44.27 | 1.05 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.62 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.65 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.68 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.71 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.75 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.85 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.95 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.95 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.95 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 0.95 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.04 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.12 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.11 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.10 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.17 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.44 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.49 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.53 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.81 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.74 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.74 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.76 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.89 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.89 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.97 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.90 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.82 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.93 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.94 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.86 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.87 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.88 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.88 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.97 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 2.27 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.49 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.64 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.57 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.43 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.39 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.27 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.26 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.55 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.54 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.18 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.20 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.71 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.57 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.58 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.25 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.35 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.28 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.46 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.35 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.44 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.28 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.27 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.40 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.12 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.33 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.50 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.45 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.15 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.08 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.10 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.43 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.14 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.13 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.06 | powersave |  |
