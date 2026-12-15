# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2499 | -0.05552 | [-0.08079, -0.0327] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2986 | -0.1409 | [-0.1492, -0.1347] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.2029 | -0.05672 | [-0.09078, -0.0151] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.02134 | [-0.02489, -0.006232] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.1079 | [-0.1144, -0.09013] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.7051 | [0.6635, 0.8322] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 4.282e+07 | [4.251e+07, 4.382e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 40 | [25, 50] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.8805, C 0.8295
- M2 (median frame time (ms)): B 0.7185, C 0.6235
- M3 (p99 frame time (ms)): B 1.111, C 1.046
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 56.19, C 55.01
- M6 (main-thread CPU ms per second): B 43.26, C 38.91
- M7 (median input latency (ms)): B 1.069, C 1.755
- M8 (peak RSS (bytes)): B 2.099e+08, C 2.527e+08
- M9 (startup (ms)): B 680, C 720

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.03788888888888889,
      "maxMs": 0.34
    },
    "layout": {
      "p95MeanMs": 0.03343402777777778,
      "maxMs": 0.319
    },
    "mount": {
      "p95MeanMs": 0.04091780821917808,
      "maxMs": 0.128
    }
  },
  "M11": {},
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
      "estimate": 0.8645017913836606,
      "interval": [
        0.8499396381911095,
        0.8864552342954675
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.7341156393760084,
      "interval": [
        0.7291576180829783,
        0.7405767374707677
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 1.0073117776508431,
      "interval": [
        0.9805103246084487,
        1.0478141816066489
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
      "estimate": 0.4750168575604912,
      "interval": [
        0.4693658779540147,
        0.48427043104430273
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.6721120456954482,
      "interval": [
        0.663875792438523,
        0.6860824541114425
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 71835648.0,
      "interval": [
        70868992.0,
        72781824.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 74.99999998253776,
      "interval": [
        44.999999983701514,
        99.99999997671694
      ],
      "scale": "difference"
    }
  },
  "M12": {
    "A": {
      "export": "A-official",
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
        "bytes": 35032,
        "sha256": "a0b66e6079f4a895c8850a3bbaad605524cfb02906bd4f763e6ceb4d3f3f529a"
      }
    },
    "B": {
      "export": "B-official",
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
        "bytes": 35032,
        "sha256": "dc0ac4d4258296980fa6ee0ad66c73efbdd4bf4415791141e6b95c13f950af81"
      }
    },
    "C": {
      "export": "C-extension",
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
        "bytes": 1010224,
        "sha256": "214dbc53a847632654054f4285e86e1ca26c29205a36a1cb4719e677b606ea3c"
      },
      "library": {
        "bytes": 67373296,
        "sha256": "fffb5f3e97b599bdae6da25c6bd72f73ea0e593f181ae887f282767bf09d271b"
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
    "M1": 0.9146001049402168,
    "M4": 0.0,
    "M7": 2.1769999999999996,
    "M8": 73762816.0,
    "M9": 130.0000000046565,
    "M10.commit": 0.04961845238095239,
    "M10.layout": 0.042782936507936506,
    "M10.mount": 0.05513869047619048,
    "M13": -49.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.365 | 0.301 | 0.413 |  |  |  |  | 1.809e+08 | 630 | 6 |
| unlimited | 0 | B | 0.916 | 0.75 | 1.173 |  |  |  |  | 2.1e+08 | 740 | 159 |
| unlimited | 0 | C | 0.823 | 0.62 | 1.04 |  |  |  |  | 2.548e+08 | 750 | 110 |
| unlimited | 1 | A | 0.354 | 0.302 | 0.383 |  |  |  |  | 1.83e+08 | 740 | 6 |
| unlimited | 1 | C | 0.871 | 0.625 | 1.137 |  |  |  |  | 2.549e+08 | 720 | 110 |
| unlimited | 1 | B | 0.873 | 0.713 | 1.104 |  |  |  |  | 2.1e+08 | 660 | 159 |
| unlimited | 2 | B | 0.867 | 0.715 | 1.093 |  |  |  |  | 2.099e+08 | 690 | 159 |
| unlimited | 2 | A | 0.35 | 0.301 | 0.379 |  |  |  |  | 1.827e+08 | 640 | 6 |
| unlimited | 2 | C | 0.821 | 0.6255 | 1.038 |  |  |  |  | 2.527e+08 | 720 | 110 |
| unlimited | 3 | B | 0.878 | 0.715 | 1.104 |  |  |  |  | 2.098e+08 | 660 | 159 |
| unlimited | 3 | C | 0.824 | 0.623 | 1.042 |  |  |  |  | 2.527e+08 | 720 | 110 |
| unlimited | 3 | A | 0.348 | 0.299 | 0.381 |  |  |  |  | 1.83e+08 | 620 | 6 |
| unlimited | 4 | C | 0.824 | 0.622 | 1.046 |  |  |  |  | 2.526e+08 | 690 | 110 |
| unlimited | 4 | A | 0.356 | 0.301 | 0.401 |  |  |  |  | 1.809e+08 | 640 | 6 |
| unlimited | 4 | B | 0.891 | 0.723 | 1.13 |  |  |  |  | 2.099e+08 | 660 | 159 |
| unlimited | 5 | C | 0.834 | 0.62 | 1.066 |  |  |  |  | 2.527e+08 | 720 | 110 |
| unlimited | 5 | B | 0.881 | 0.718 | 1.117 |  |  |  |  | 2.099e+08 | 680 | 159 |
| unlimited | 5 | A | 0.348 | 0.298 | 0.392 |  |  |  |  | 1.829e+08 | 640 | 6 |
| unlimited | 6 | C | 0.83 | 0.621 | 1.046 |  |  |  |  | 2.548e+08 | 730 | 110 |
| unlimited | 6 | B | 0.874 | 0.72 | 1.107 |  |  |  |  | 2.1e+08 | 690 | 159 |
| unlimited | 6 | A | 0.351 | 0.297 | 0.386 |  |  |  |  | 1.811e+08 | 620 | 6 |
| unlimited | 7 | C | 0.842 | 0.624 | 1.088 |  |  |  |  | 2.527e+08 | 720 | 110 |
| unlimited | 7 | A | 0.347 | 0.297 | 0.382 |  |  |  |  | 1.81e+08 | 680 | 6 |
| unlimited | 7 | B | 0.87 | 0.7135 | 1.106 |  |  |  |  | 2.12e+08 | 700 | 159 |
| unlimited | 8 | B | 0.925 | 0.721 | 1.235 |  |  |  |  | 2.099e+08 | 680 | 159 |
| unlimited | 8 | C | 0.827 | 0.628 | 1.047 |  |  |  |  | 2.526e+08 | 690 | 110 |
| unlimited | 8 | A | 0.35 | 0.299 | 0.381 |  |  |  |  | 1.803e+08 | 650 | 6 |
| unlimited | 9 | B | 0.88 | 0.719 | 1.106 |  |  |  |  | 2.105e+08 | 670 | 159 |
| unlimited | 9 | A | 0.353 | 0.3 | 0.392 |  |  |  |  | 1.803e+08 | 640 | 6 |
| unlimited | 9 | C | 0.839 | 0.622 | 1.045 |  |  |  |  | 2.527e+08 | 710 | 110 |
| unlimited | 10 | A | 0.349 | 0.298 | 0.38 |  |  |  |  | 1.806e+08 | 650 | 6 |
| unlimited | 10 | C | 0.829 | 0.624 | 1.051 |  |  |  |  | 2.527e+08 | 700 | 110 |
| unlimited | 10 | B | 0.883 | 0.714 | 1.165 |  |  |  |  | 2.098e+08 | 650 | 159 |
| unlimited | 11 | A | 0.348 | 0.296 | 0.379 |  |  |  |  | 1.809e+08 | 620 | 6 |
| unlimited | 11 | B | 0.886 | 0.719 | 1.116 |  |  |  |  | 2.099e+08 | 690 | 159 |
| unlimited | 11 | C | 0.881 | 0.628 | 1.146 |  |  |  |  | 2.527e+08 | 760 | 110 |
| presented | 0 | A |  |  |  | 0 | 34.11 | 19.85 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 56.31 | 43.61 | 1.071 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 54.84 | 38.88 | 1.728 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.11 | 19.68 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 54.67 | 38.71 | 1.72 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 56.63 | 43.6 | 1.073 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 55.96 | 43.43 | 1.059 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 34.48 | 19.87 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 55.19 | 39.13 | 1.853 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 56.14 | 43.11 | 1.069 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 54.67 | 38.62 | 1.71 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.44 | 20.02 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 54.84 | 38.71 | 1.728 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 33.94 | 19.85 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 56.13 | 43.26 | 1.069 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 55.03 | 38.72 | 1.75 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 56.29 | 43.1 | 1.07 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.61 | 20.06 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 58.11 | 40.75 | 2.103 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 59.37 | 46.16 | 1.232 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 36.34 | 21.06 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 60.62 | 42.54 | 2.177 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.47 | 19.86 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 56.23 | 43.15 | 1.067 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 55.89 | 42.98 | 1.077 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 54.99 | 38.94 | 1.748 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.13 | 19.86 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 56.46 | 43.6 | 1.077 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.13 | 19.7 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 55.19 | 39.13 | 1.775 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 34.46 | 20.03 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 56.13 | 39.76 | 1.808 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 56.05 | 43.14 | 1.056 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.13 | 20.03 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 56.13 | 43.26 | 1.066 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 54.84 | 38.71 | 1.761 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.56 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.56 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.67 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.70 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.70 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.73 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.75 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.77 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.79 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 0.79 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 0.96 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.05 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.04 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.20 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.20 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.26 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.30 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.30 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.28 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.26 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.32 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.32 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.29 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.27 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.33 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.33 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.38 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.43 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.43 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.48 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.44 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.40 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.45 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.45 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.41 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.15 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.17 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.11 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.07 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.16 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.14 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.08 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.16 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.09 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.36 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.39 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.40 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.27 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.46 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.41 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.54 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.78 | powersave |  |
| presented | 6 | B | 1 | True |  | 1.19 | powersave |  |
| presented | 6 | A | 1 | True |  | 1.64 | powersave |  |
| presented | 7 | C | 1 | True |  | 1.42 | powersave |  |
| presented | 7 | A | 1 | True |  | 2.14 | powersave |  |
| presented | 7 | B | 1 | True |  | 1.08 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.46 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.19 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.23 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.08 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.33 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.14 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.34 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.34 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.39 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.37 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.57 | powersave |  |
