# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2514 | 0.1893 | [0.1674, 0.2061] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.3103 | -0.2364 | [-0.2485, -0.2277] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.1983 | 0.2862 | [0.2657, 0.3042] | 1 | 1 | worse |
| M4 | share of long frames | 0.01 | -6.944e-05 | [-0.0004167, 0.0002778] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | 0.2635 | [0.247, 0.2821] | 1 | 1 | worse |
| M6 | main-thread CPU ms per second | 0.09531 | -0.1592 | [-0.1762, -0.1369] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 32.9 | [32.87, 32.93] | 1 | 1 | worse |
| M8 | peak RSS (bytes) | 6.711e+07 | 7.944e+07 | [7.813e+07, 8.156e+07] | 0.9998 | 1 | worse |
| M9 | startup (ms) | 250 | 155 | [105, 170] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.8745, C 1.056
- M2 (median frame time (ms)): B 0.687, C 0.5435
- M3 (p99 frame time (ms)): B 1.14, C 1.546
- M4 (share of long frames): B 0.0005556, C 0.0005556
- M5 (process CPU ms per second): B 52.19, C 68.32
- M6 (main-thread CPU ms per second): B 49.09, C 42.1
- M7 (median input latency (ms)): B 1.195, C 34.11
- M8 (peak RSS (bytes)): B 3.01e+08, C 3.809e+08
- M9 (startup (ms)): B 1160, C 1305

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.05014236111111111,
      "maxMs": 0.673
    },
    "layout": {
      "p95MeanMs": 0.04334722222222222,
      "maxMs": 0.607
    },
    "mount": {
      "p95MeanMs": 0.06117021276595745,
      "maxMs": 0.747
    }
  },
  "M11": {
    "M2": {
      "estimate": 0.0015000000000000013,
      "interval": [
        -0.0020000000000000018,
        0.0050000000000000044
      ]
    },
    "M8": {
      "estimate": 3105792.0,
      "interval": [
        851968.0,
        4739072.0
      ]
    },
    "M5": {
      "estimate": 0.1595653449775467,
      "interval": [
        -0.05237243906939071,
        0.33536642100697556
      ]
    }
  },
  "M13": {
    "perSlot": {
      "0": -72.0,
      "1": -72.0,
      "2": -72.0,
      "3": -72.0,
      "4": -72.0,
      "5": -72.0,
      "6": -72.0,
      "7": -72.0,
      "8": -72.0,
      "9": -72.0,
      "10": -72.0,
      "11": -72.0
    },
    "medians": {
      "A": 6.0,
      "B": 182.0,
      "C": 110.0
    }
  },
  "C-A": {
    "M1": {
      "estimate": 1.402264321084965,
      "interval": [
        1.376898617067985,
        1.4178721266991179
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.9378939469139976,
      "interval": [
        0.9264695960201318,
        0.949706873696859
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 1.5145070982469095,
      "interval": [
        1.4624329478347504,
        1.569138247515692
      ],
      "scale": "log ratio"
    },
    "M4": {
      "estimate": -0.00013888888888888886,
      "interval": [
        -0.0005555555555555556,
        0.00027777777777777783
      ],
      "scale": "difference"
    },
    "M5": {
      "estimate": 1.1174957575742555,
      "interval": [
        1.1078402510154752,
        1.1362446422686652
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.7778504296576387,
      "interval": [
        0.7677079778471099,
        0.8042184138852513
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 119417856.0,
      "interval": [
        117702656.0,
        121376768.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 195.00000000062005,
      "interval": [
        169.99999999916508,
        215.00000000013995
      ],
      "scale": "difference"
    }
  },
  "M12": {
    "A": {
      "arm": "A",
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "c4ff0cc86e9ba30a3ccd7eba3c2c827968c01f9d33c1fb555120a37947b7cc8f"
      },
      "binary": {
        "bytes": 135503480,
        "sha256": "c4ff0cc86e9ba30a3ccd7eba3c2c827968c01f9d33c1fb555120a37947b7cc8f"
      },
      "pck": {
        "bytes": 33080,
        "sha256": "d07136b8fe32a335ffbe96647b61137cd40826d054a22a4de884e462764d96e8"
      }
    },
    "B": {
      "arm": "B",
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "c4ff0cc86e9ba30a3ccd7eba3c2c827968c01f9d33c1fb555120a37947b7cc8f"
      },
      "binary": {
        "bytes": 135503480,
        "sha256": "c4ff0cc86e9ba30a3ccd7eba3c2c827968c01f9d33c1fb555120a37947b7cc8f"
      },
      "pck": {
        "bytes": 33080,
        "sha256": "25d0b03c37ab4063fd5dcf048425a0ef533cdf5c8260bf3706a490604afaa2f8"
      }
    },
    "C": {
      "arm": "C",
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "c4ff0cc86e9ba30a3ccd7eba3c2c827968c01f9d33c1fb555120a37947b7cc8f"
      },
      "binary": {
        "bytes": 135503480,
        "sha256": "c4ff0cc86e9ba30a3ccd7eba3c2c827968c01f9d33c1fb555120a37947b7cc8f"
      },
      "pck": {
        "bytes": 926904,
        "sha256": "f2058d9bad6b5d2b4ed712d7dd6104549b96d6ae50b23c30c1ef21c0bcc8433b"
      }
    },
    "A-control": {
      "arm": "A",
      "template": {
        "file": "control_template_release.x86_64",
        "sha256": "dd4eebcd46bc684bcd655cc9c57f021e7c25d8b6d379b7350dfe85e24f7f4bac"
      },
      "binary": {
        "bytes": 86201688,
        "sha256": "dd4eebcd46bc684bcd655cc9c57f021e7c25d8b6d379b7350dfe85e24f7f4bac"
      },
      "pck": {
        "bytes": 33080,
        "sha256": "d50fcd079db458a33936bb50d3b4b88d36bf3f660cb22e071e0ad66443a8543d"
      }
    },
    "check": {
      "arm": "check",
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "c4ff0cc86e9ba30a3ccd7eba3c2c827968c01f9d33c1fb555120a37947b7cc8f"
      },
      "binary": {
        "bytes": 135503480,
        "sha256": "c4ff0cc86e9ba30a3ccd7eba3c2c827968c01f9d33c1fb555120a37947b7cc8f"
      },
      "pck": {
        "bytes": 33080,
        "sha256": "2b86b14a9201cc1c260ff6eb7e6a43a534e42f678dfc826e8fb178ab683fde58"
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
    "M1": 1.437304315970985,
    "M4": 0.0006944444444444445,
    "M7": 34.17675,
    "M8": 124006400.0,
    "M9": 255.00000000010994,
    "M10.commit": 0.0567395896656535,
    "M10.layout": 0.04925483789260385,
    "M10.mount": 0.06631386861313868,
    "M13": -72.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.254 | 0.209 | 0.343 |  |  |  |  | 2.609e+08 | 1100 | 6 |
| unlimited | 0 | B | 0.95 | 0.713 | 1.311 |  |  |  |  | 3.009e+08 | 1140 | 182 |
| unlimited | 0 | C | 1.075 | 0.545 | 1.684 |  |  |  |  | 3.795e+08 | 1300 | 110 |
| unlimited | 0 | A-control | 0.259 | 0.212 | 0.357 |  |  |  |  | 2.576e+08 | 1120 | 6 |
| unlimited | 1 | A | 0.267 | 0.214 | 0.357 |  |  |  |  | 2.611e+08 | 1120 | 6 |
| unlimited | 1 | C | 1.084 | 0.552 | 1.59 |  |  |  |  | 3.785e+08 | 1330 | 110 |
| unlimited | 1 | B | 0.904 | 0.687 | 1.265 |  |  |  |  | 3.004e+08 | 1170 | 182 |
| unlimited | 1 | A-control | 0.27 | 0.211 | 0.39 |  |  |  |  | 2.598e+08 | 1100 | 6 |
| unlimited | 2 | B | 0.873 | 0.692 | 1.137 |  |  |  |  | 3.013e+08 | 1190 | 182 |
| unlimited | 2 | A | 0.271 | 0.219 | 0.378 |  |  |  |  | 2.628e+08 | 1140 | 6 |
| unlimited | 2 | C | 1.052 | 0.542 | 1.502 |  |  |  |  | 3.817e+08 | 1270 | 110 |
| unlimited | 2 | A-control | 0.261 | 0.214 | 0.334 |  |  |  |  | 2.578e+08 | 1130 | 6 |
| unlimited | 3 | B | 0.876 | 0.688 | 1.136 |  |  |  |  | 3.009e+08 | 1140 | 182 |
| unlimited | 3 | C | 1.047 | 0.543 | 1.532 |  |  |  |  | 3.845e+08 | 1310 | 110 |
| unlimited | 3 | A | 0.26 | 0.214 | 0.319 |  |  |  |  | 2.639e+08 | 1100 | 6 |
| unlimited | 3 | A-control | 0.257 | 0.209 | 0.353 |  |  |  |  | 2.572e+08 | 1150 | 6 |
| unlimited | 4 | C | 1.079 | 0.544 | 1.605 |  |  |  |  | 3.854e+08 | 1270 | 110 |
| unlimited | 4 | A | 0.264 | 0.215 | 0.364 |  |  |  |  | 2.616e+08 | 1120 | 6 |
| unlimited | 4 | B | 0.868 | 0.687 | 1.163 |  |  |  |  | 3.009e+08 | 1140 | 182 |
| unlimited | 4 | A-control | 0.26 | 0.215 | 0.3 |  |  |  |  | 2.575e+08 | 1090 | 6 |
| unlimited | 5 | C | 1.052 | 0.539 | 1.519 |  |  |  |  | 3.817e+08 | 1300 | 110 |
| unlimited | 5 | B | 0.878 | 0.686 | 1.141 |  |  |  |  | 3.011e+08 | 1170 | 182 |
| unlimited | 5 | A | 0.256 | 0.209 | 0.348 |  |  |  |  | 2.613e+08 | 1120 | 6 |
| unlimited | 5 | A-control | 0.266 | 0.216 | 0.35 |  |  |  |  | 2.585e+08 | 1150 | 6 |
| unlimited | 6 | C | 1.053 | 0.539 | 1.558 |  |  |  |  | 3.798e+08 | 1320 | 110 |
| unlimited | 6 | B | 0.907 | 0.698 | 1.21 |  |  |  |  | 3.017e+08 | 1150 | 182 |
| unlimited | 6 | A | 0.278 | 0.216 | 0.365 |  |  |  |  | 2.639e+08 | 1110 | 6 |
| unlimited | 6 | A-control | 0.26 | 0.209 | 0.349 |  |  |  |  | 2.58e+08 | 1130 | 6 |
| unlimited | 7 | C | 1.05 | 0.541 | 1.503 |  |  |  |  | 3.798e+08 | 1340 | 110 |
| unlimited | 7 | A | 0.258 | 0.214 | 0.297 |  |  |  |  | 2.63e+08 | 1120 | 6 |
| unlimited | 7 | B | 0.859 | 0.68 | 1.13 |  |  |  |  | 3.009e+08 | 1170 | 182 |
| unlimited | 7 | A-control | 0.253 | 0.207 | 0.353 |  |  |  |  | 2.582e+08 | 1210 | 6 |
| unlimited | 8 | B | 0.878 | 0.688 | 1.193 |  |  |  |  | 3.02e+08 | 1140 | 182 |
| unlimited | 8 | C | 1.057 | 0.542 | 1.58 |  |  |  |  | 3.802e+08 | 1300 | 110 |
| unlimited | 8 | A | 0.263 | 0.215 | 0.352 |  |  |  |  | 2.607e+08 | 1080 | 6 |
| unlimited | 8 | A-control | 0.259 | 0.212 | 0.36 |  |  |  |  | 2.603e+08 | 1110 | 6 |
| unlimited | 9 | B | 0.858 | 0.687 | 1.12 |  |  |  |  | 3.01e+08 | 1140 | 182 |
| unlimited | 9 | A | 0.257 | 0.211 | 0.334 |  |  |  |  | 2.622e+08 | 1140 | 6 |
| unlimited | 9 | C | 1.062 | 0.545 | 1.546 |  |  |  |  | 3.796e+08 | 1320 | 110 |
| unlimited | 9 | A-control | 0.264 | 0.213 | 0.352 |  |  |  |  | 2.606e+08 | 1140 | 6 |
| unlimited | 10 | A | 0.267 | 0.212 | 0.366 |  |  |  |  | 2.612e+08 | 1140 | 6 |
| unlimited | 10 | C | 1.08 | 0.551 | 1.546 |  |  |  |  | 3.854e+08 | 1280 | 110 |
| unlimited | 10 | B | 0.861 | 0.683 | 1.139 |  |  |  |  | 3.19e+08 | 1320 | 182 |
| unlimited | 10 | A-control | 0.264 | 0.21 | 0.311 |  |  |  |  | 2.76e+08 | 1120 | 6 |
| unlimited | 11 | A | 0.252 | 0.21 | 0.295 |  |  |  |  | 2.616e+08 | 1090 | 6 |
| unlimited | 11 | B | 0.864 | 0.687 | 1.127 |  |  |  |  | 3.002e+08 | 1170 | 182 |
| unlimited | 11 | C | 1.055 | 0.544 | 1.543 |  |  |  |  | 3.829e+08 | 1380 | 110 |
| unlimited | 11 | A-control | 0.263 | 0.214 | 0.4 |  |  |  |  | 2.599e+08 | 1090 | 6 |
| presented | 0 | A |  |  |  | 0.001389 | 22.83 | 19.79 |  |  |  |  |
| presented | 0 | B |  |  |  | 0.0005556 | 53.3 | 50.08 | 1.265 |  |  |  |
| presented | 0 | C |  |  |  | 0.001111 | 70.27 | 43.41 | 34.16 |  |  |  |
| presented | 0 | A-control |  |  |  | 0.0002778 | 23 | 19.79 |  |  |  |  |
| presented | 1 | A |  |  |  | 0.0005556 | 23 | 19.79 |  |  |  |  |
| presented | 1 | C |  |  |  | 0.001389 | 69.63 | 42.76 | 34.13 |  |  |  |
| presented | 1 | B |  |  |  | 0.001389 | 53.96 | 50.57 | 1.273 |  |  |  |
| presented | 1 | A-control |  |  |  | 0.0005556 | 23.29 | 20.25 |  |  |  |  |
| presented | 2 | B |  |  |  | 0.0008333 | 52.93 | 49.72 | 1.281 |  |  |  |
| presented | 2 | A |  |  |  | 0.001111 | 22.84 | 19.79 |  |  |  |  |
| presented | 2 | C |  |  |  | 0.001389 | 69.31 | 42.77 | 34.16 |  |  |  |
| presented | 2 | A-control |  |  |  | 0.0005556 | 23.01 | 19.8 |  |  |  |  |
| presented | 3 | B |  |  |  | 0.001111 | 55.22 | 52.01 | 1.325 |  |  |  |
| presented | 3 | C |  |  |  | 0.0005556 | 74.49 | 46.79 | 34.19 |  |  |  |
| presented | 3 | A |  |  |  | 0.001389 | 23.35 | 20.14 |  |  |  |  |
| presented | 3 | A-control |  |  |  | 0.0008333 | 22.84 | 19.8 |  |  |  |  |
| presented | 4 | C |  |  |  | 0.0005556 | 69.86 | 42.96 | 34.13 |  |  |  |
| presented | 4 | A |  |  |  | 0.0002778 | 23 | 19.78 |  |  |  |  |
| presented | 4 | B |  |  |  | 0.0008333 | 56.23 | 52.69 | 1.309 |  |  |  |
| presented | 4 | A-control |  |  |  | 0.0002778 | 23 | 19.96 |  |  |  |  |
| presented | 5 | C |  |  |  | 0.0002778 | 69.5 | 42.78 | 34.14 |  |  |  |
| presented | 5 | B |  |  |  | 0.0005556 | 50.62 | 47.74 | 1.144 |  |  |  |
| presented | 5 | A |  |  |  | 0.0008333 | 21.68 | 18.63 |  |  |  |  |
| presented | 5 | A-control |  |  |  | 0.0002778 | 21.51 | 18.63 |  |  |  |  |
| presented | 6 | C |  |  |  | 0.0002778 | 67.06 | 41.15 | 34.09 |  |  |  |
| presented | 6 | B |  |  |  | 0.0005556 | 51.12 | 48.25 | 1.136 |  |  |  |
| presented | 6 | A |  |  |  | 0.0005556 | 21.67 | 18.63 |  |  |  |  |
| presented | 6 | A-control |  |  |  | 0.0005556 | 21.66 | 18.96 |  |  |  |  |
| presented | 7 | C |  |  |  | 0.0002778 | 66.13 | 40.76 | 34.08 |  |  |  |
| presented | 7 | A |  |  |  | 0.0002778 | 21.68 | 18.97 |  |  |  |  |
| presented | 7 | B |  |  |  | 0.0005556 | 51.66 | 48.61 | 1.159 |  |  |  |
| presented | 7 | A-control |  |  |  | 0.0002778 | 21.5 | 18.62 |  |  |  |  |
| presented | 8 | B |  |  |  | 0.001111 | 50.94 | 47.89 | 1.167 |  |  |  |
| presented | 8 | C |  |  |  | 0.0002778 | 66.34 | 40.96 | 34.08 |  |  |  |
| presented | 8 | A |  |  |  | 0.001111 | 22.17 | 19.29 |  |  |  |  |
| presented | 8 | A-control |  |  |  | 0.001389 | 21.68 | 18.8 |  |  |  |  |
| presented | 9 | B |  |  |  | 0.0002778 | 52.46 | 49.25 | 1.209 |  |  |  |
| presented | 9 | A |  |  |  | 0.001389 | 22.16 | 19.11 |  |  |  |  |
| presented | 9 | C |  |  |  | 0.0008333 | 67 | 41.28 | 34.08 |  |  |  |
| presented | 9 | A-control |  |  |  | 0.0005556 | 21.85 | 18.8 |  |  |  |  |
| presented | 10 | A |  |  |  | 0 | 22.01 | 18.96 |  |  |  |  |
| presented | 10 | C |  |  |  | 0.0002778 | 66.48 | 40.76 | 34.09 |  |  |  |
| presented | 10 | B |  |  |  | 0.0005556 | 51.92 | 48.93 | 1.181 |  |  |  |
| presented | 10 | A-control |  |  |  | 0.0005556 | 21.67 | 18.62 |  |  |  |  |
| presented | 11 | A |  |  |  | 0.0005556 | 21.84 | 18.96 |  |  |  |  |
| presented | 11 | B |  |  |  | 0.0005556 | 51.25 | 48.37 | 1.169 |  |  |  |
| presented | 11 | C |  |  |  | 0.001111 | 67.32 | 41.44 | 34.1 |  |  |  |
| presented | 11 | A-control |  |  |  | 0.0005556 | 21.51 | 18.63 |  |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.58 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.58 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.69 | powersave |  |
| unlimited | 0 | A-control | 1 | True |  | 0.88 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.88 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.97 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.05 | powersave |  |
| unlimited | 1 | A-control | 1 | True |  | 0.97 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.97 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.97 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.97 | powersave |  |
| unlimited | 2 | A-control | 1 | True |  | 0.97 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 0.97 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 0.97 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.06 | powersave |  |
| unlimited | 3 | A-control | 1 | True |  | 1.06 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.05 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.13 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.13 | powersave |  |
| unlimited | 4 | A-control | 1 | True |  | 1.36 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.36 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.33 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.46 | powersave |  |
| unlimited | 5 | A-control | 1 | True |  | 1.46 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.43 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.39 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.39 | powersave |  |
| unlimited | 6 | A-control | 1 | True |  | 1.36 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.36 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.33 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.38 | powersave |  |
| unlimited | 7 | A-control | 1 | True |  | 1.38 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.35 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.49 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.49 | powersave |  |
| unlimited | 8 | A-control | 1 | True |  | 1.45 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.45 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.49 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.53 | powersave |  |
| unlimited | 9 | A-control | 1 | True |  | 1.53 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.49 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.49 | powersave |  |
| unlimited | 10 | B | 1 | False | exit code 124 | 1.53 | powersave |  |
| unlimited | 10 | B | 2 | True |  | 0.36 | powersave |  |
| unlimited | 10 | A-control | 1 | True |  | 0.50 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 0.50 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 0.54 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 0.54 | powersave |  |
| unlimited | 11 | A-control | 1 | True |  | 1.13 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.28 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.29 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.37 | powersave |  |
| presented | 0 | A-control | 1 | True |  | 0.33 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.31 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.40 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.20 | powersave |  |
| presented | 1 | A-control | 1 | True |  | 0.37 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.35 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.23 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.36 | powersave |  |
| presented | 2 | A-control | 1 | True |  | 0.27 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.32 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.50 | powersave |  |
| presented | 3 | A | 1 | True |  | 1.53 | powersave |  |
| presented | 3 | A-control | 1 | True |  | 0.86 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.56 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.42 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.45 | powersave |  |
| presented | 4 | A-control | 1 | True |  | 0.60 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.59 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.34 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.21 | powersave |  |
| presented | 5 | A-control | 1 | True |  | 0.15 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.15 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.20 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 6 | A-control | 1 | True |  | 0.38 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.28 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 7 | A-control | 1 | True |  | 0.38 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.27 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.18 | powersave |  |
| presented | 8 | A-control | 1 | True |  | 0.50 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.31 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.40 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.35 | powersave |  |
| presented | 9 | A-control | 1 | True |  | 0.29 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.26 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.12 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.04 | powersave |  |
| presented | 10 | A-control | 1 | True |  | 0.23 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.30 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.10 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.03 | powersave |  |
| presented | 11 | A-control | 1 | True |  | 0.28 | powersave |  |
