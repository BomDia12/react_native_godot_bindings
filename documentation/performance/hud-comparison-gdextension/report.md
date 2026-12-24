# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2525 | -0.1056 | [-0.1157, -0.09294] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2997 | -0.1407 | [-0.145, -0.1363] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.2062 | -0.04694 | [-0.06097, -0.0229] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.02837 | [-0.03092, -0.02504] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.1138 | [-0.1182, -0.1049] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.6551 | [0.6317, 0.6955] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 4.278e+07 | [4.272e+07, 4.286e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 45 | [20, 65] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.8705, C 0.782
- M2 (median frame time (ms)): B 0.7155, C 0.621
- M3 (p99 frame time (ms)): B 1.091, C 1.042
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 55.71, C 54.21
- M6 (main-thread CPU ms per second): B 42.97, C 38.34
- M7 (median input latency (ms)): B 1.022, C 1.681
- M8 (peak RSS (bytes)): B 2.1e+08, C 2.527e+08
- M9 (startup (ms)): B 670, C 720

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.03939510489510489,
      "maxMs": 0.366
    },
    "layout": {
      "p95MeanMs": 0.03459090909090909,
      "maxMs": 0.343
    },
    "mount": {
      "p95MeanMs": 0.019267075390363063,
      "maxMs": 0.055
    }
  },
  "M13": {
    "perSlot": {
      "0": -49.0,
      "1": -49.0,
      "2": -49.0,
      "3": -49.0,
      "4": -49.0,
      "5": -49.0,
      "6": -49.0,
      "7": -49.0,
      "8": -49.0,
      "9": -49.0,
      "10": -49.0,
      "11": -49.0
    },
    "medians": {
      "A": 6.0,
      "B": 159.0,
      "C": 110.0
    }
  },
  "C-A": {
    "M1": {
      "estimate": 0.7997921482591743,
      "interval": [
        0.786015868628833,
        0.8104119471883244
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.7267742375310711,
      "interval": [
        0.7175982764241097,
        0.7375989431307791
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 0.9904280709242285,
      "interval": [
        0.9680524482610472,
        1.0129179776322972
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
      "estimate": 0.46409664458561967,
      "interval": [
        0.4578212890844071,
        0.47439100337938717
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.6644147580420304,
      "interval": [
        0.6538157031946381,
        0.6829739838961741
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 71744512.0,
      "interval": [
        71620608.0,
        71862272.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 65.00000017695123,
      "interval": [
        39.999999804423055,
        105.00000009778853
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
  "level": 0.996875,
  "slotsPerCheck": 4,
  "budgets": {
    "M1": 0.8200717266063178,
    "M4": 0.0005555555555555556,
    "M7": 1.91275,
    "M8": 72013824.0,
    "M9": 155.00000002793956,
    "M10.commit": 0.048363636363636366,
    "M10.layout": 0.042475524475524475,
    "M10.mount": 0.022286688488816146,
    "M13": 110.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.359 | 0.303 | 0.404 |  |  |  |  | 1.806e+08 | 640 | 6 |
| unlimited | 0 | B | 0.871 | 0.719 | 1.095 |  |  |  |  | 2.098e+08 | 660 | 159 |
| unlimited | 0 | C | 0.768 | 0.615 | 1.022 |  |  |  |  | 2.526e+08 | 690 | 110 |
| unlimited | 1 | A | 0.355 | 0.304 | 0.39 |  |  |  |  | 1.808e+08 | 640 | 6 |
| unlimited | 1 | C | 0.78 | 0.62 | 1.032 |  |  |  |  | 2.527e+08 | 700 | 110 |
| unlimited | 1 | B | 0.864 | 0.714 | 1.082 |  |  |  |  | 2.1e+08 | 670 | 159 |
| unlimited | 2 | B | 0.868 | 0.715 | 1.088 |  |  |  |  | 2.098e+08 | 660 | 159 |
| unlimited | 2 | A | 0.354 | 0.303 | 0.397 |  |  |  |  | 1.812e+08 | 610 | 6 |
| unlimited | 2 | C | 0.776 | 0.621 | 1.027 |  |  |  |  | 2.528e+08 | 740 | 110 |
| unlimited | 3 | B | 0.872 | 0.72 | 1.089 |  |  |  |  | 2.1e+08 | 650 | 159 |
| unlimited | 3 | C | 0.796 | 0.634 | 1.065 |  |  |  |  | 2.527e+08 | 720 | 110 |
| unlimited | 3 | A | 0.35 | 0.3 | 0.38 |  |  |  |  | 1.811e+08 | 680 | 6 |
| unlimited | 4 | C | 0.786 | 0.62 | 1.046 |  |  |  |  | 2.527e+08 | 800 | 110 |
| unlimited | 4 | A | 0.347 | 0.295 | 0.38 |  |  |  |  | 1.812e+08 | 620 | 6 |
| unlimited | 4 | B | 0.857 | 0.716 | 1.078 |  |  |  |  | 2.101e+08 | 700 | 159 |
| unlimited | 5 | C | 0.803 | 0.622 | 1.099 |  |  |  |  | 2.528e+08 | 730 | 110 |
| unlimited | 5 | B | 0.866 | 0.712 | 1.086 |  |  |  |  | 2.1e+08 | 760 | 159 |
| unlimited | 5 | A | 0.364 | 0.308 | 0.41 |  |  |  |  | 1.808e+08 | 690 | 6 |
| unlimited | 6 | C | 0.774 | 0.62 | 1.019 |  |  |  |  | 2.527e+08 | 720 | 110 |
| unlimited | 6 | B | 0.882 | 0.71 | 1.157 |  |  |  |  | 2.101e+08 | 680 | 159 |
| unlimited | 6 | A | 0.354 | 0.299 | 0.389 |  |  |  |  | 1.811e+08 | 650 | 6 |
| unlimited | 7 | C | 0.781 | 0.62 | 1.045 |  |  |  |  | 2.527e+08 | 720 | 110 |
| unlimited | 7 | A | 0.353 | 0.302 | 0.391 |  |  |  |  | 1.811e+08 | 620 | 6 |
| unlimited | 7 | B | 0.868 | 0.714 | 1.094 |  |  |  |  | 2.099e+08 | 660 | 159 |
| unlimited | 8 | B | 0.87 | 0.714 | 1.096 |  |  |  |  | 2.1e+08 | 680 | 159 |
| unlimited | 8 | C | 0.798 | 0.622 | 1.092 |  |  |  |  | 2.528e+08 | 690 | 110 |
| unlimited | 8 | A | 0.352 | 0.299 | 0.382 |  |  |  |  | 1.809e+08 | 660 | 6 |
| unlimited | 9 | B | 0.877 | 0.716 | 1.096 |  |  |  |  | 2.099e+08 | 670 | 159 |
| unlimited | 9 | A | 0.351 | 0.3 | 0.385 |  |  |  |  | 1.809e+08 | 630 | 6 |
| unlimited | 9 | C | 0.783 | 0.624 | 1.041 |  |  |  |  | 2.527e+08 | 730 | 110 |
| unlimited | 10 | A | 0.347 | 0.297 | 0.378 |  |  |  |  | 1.811e+08 | 730 | 6 |
| unlimited | 10 | C | 0.78 | 0.622 | 1.03 |  |  |  |  | 2.527e+08 | 710 | 110 |
| unlimited | 10 | B | 0.871 | 0.718 | 1.086 |  |  |  |  | 2.098e+08 | 670 | 159 |
| unlimited | 11 | A | 0.349 | 0.297 | 0.379 |  |  |  |  | 1.811e+08 | 650 | 6 |
| unlimited | 11 | B | 0.873 | 0.719 | 1.098 |  |  |  |  | 2.099e+08 | 690 | 159 |
| unlimited | 11 | C | 0.783 | 0.621 | 1.044 |  |  |  |  | 2.528e+08 | 710 | 110 |
| presented | 0 | A |  |  |  | 0 | 33.79 | 19.36 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 56.16 | 43.29 | 1.029 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 54.26 | 38.4 | 1.703 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 33.95 | 19.69 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 54.59 | 38.9 | 1.748 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 56.11 | 43.59 | 1.038 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 55.64 | 42.78 | 1.02 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 34.11 | 19.68 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 54.27 | 38.41 | 1.647 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 55.54 | 42.97 | 1.01 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 54.15 | 38.19 | 1.644 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.3 | 20.03 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 53.98 | 38.11 | 1.697 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.12 | 19.69 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 55.66 | 42.95 | 1.022 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 54.15 | 38.27 | 1.65 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 55.88 | 42.97 | 1.019 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.3 | 19.86 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 53.96 | 38.09 | 1.668 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 55.71 | 42.8 | 1.039 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.29 | 20.03 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 54 | 38.45 | 1.64 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.29 | 20.2 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 55.67 | 42.97 | 1.027 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 58.68 | 45.14 | 1.099 |  |  |  |
| presented | 8 | C |  |  |  | 0.001111 | 62.09 | 43.01 | 2.077 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.1 | 19.68 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 55.63 | 42.76 | 1.019 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.1 | 19.68 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 54.15 | 38.61 | 1.692 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 34.12 | 19.69 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 54.27 | 38.24 | 1.671 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 55.98 | 43.28 | 1.021 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 33.94 | 19.68 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 55.71 | 42.8 | 1.02 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 54.32 | 38.27 | 1.7 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.58 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.58 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.62 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.65 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.65 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.75 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.85 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.87 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.88 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 0.88 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 0.89 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 0.90 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 0.82 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 0.84 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 0.84 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 0.85 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 0.94 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 0.95 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 0.95 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 0.95 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.04 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.04 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.03 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.03 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.03 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.19 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.19 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.17 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.16 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.16 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.22 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.21 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.19 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.17 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.17 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.16 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.21 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.35 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.23 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.18 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.14 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.18 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.27 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.46 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.45 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.42 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.35 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.23 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.15 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.21 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.12 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.07 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.42 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.17 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.16 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.16 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.28 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.87 | powersave |  |
| presented | 8 | A | 1 | True |  | 2.00 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.71 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.48 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.29 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.21 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.13 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.42 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.38 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.15 | powersave |  |
