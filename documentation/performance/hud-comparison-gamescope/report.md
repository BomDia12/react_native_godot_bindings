# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2483 | -0.0957 | [-0.1161, -0.0779] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2982 | -0.1409 | [-0.1448, -0.1372] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.1993 | -0.1198 | [-0.1529, -0.09283] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.03548 | [-0.04499, -0.02821] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.124 | [-0.1327, -0.1181] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.6181 | [0.5885, 0.6525] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 2.255e+07 | [2.214e+07, 2.305e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 30 | [20, 45] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.887, C 0.803
- M2 (median frame time (ms)): B 0.7195, C 0.6245
- M3 (p99 frame time (ms)): B 1.133, C 1.002
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 56.67, C 54.72
- M6 (main-thread CPU ms per second): B 43.94, C 38.77
- M7 (median input latency (ms)): B 1.089, C 1.698
- M8 (peak RSS (bytes)): B 2.238e+08, C 2.461e+08
- M9 (startup (ms)): B 685, C 710

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.04080528691166989,
      "maxMs": 0.378
    },
    "layout": {
      "p95MeanMs": 0.035720031741308333,
      "maxMs": 0.355
    },
    "mount": {
      "p95MeanMs": 0.03230944055944056,
      "maxMs": 0.105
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
      "estimate": 0.7943160134077129,
      "interval": [
        0.7747113366644272,
        0.8102142096525236
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.7012117561572568,
      "interval": [
        0.693971072044367,
        0.7084539422587028
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 0.8987685037668148,
      "interval": [
        0.858202876000614,
        0.9329129132945497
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
      "estimate": 0.4521313517738019,
      "interval": [
        0.44068704224968824,
        0.45803126579313946
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.6342631625922659,
      "interval": [
        0.6257437415101059,
        0.6431239627767158
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 52796416.0,
      "interval": [
        51535872.0,
        54028288.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 79.99999997264203,
      "interval": [
        54.999999993015024,
        89.99999999650754
      ],
      "scale": "difference"
    }
  },
  "M12": {
    "A": {
      "export": "A",
      "arm": "A",
      "editor": {
        "sha256": "52fc1ed16a12eb87a59533e48eb7e60c73e05ce08a9b3b2fc9f8a7fa3884a0d3"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "9aeb42dfe69cec1d35d8b3a7d6ae6dc62b7df9c6c53526e853f2dfc33be40401"
      },
      "binary": {
        "bytes": 135585560,
        "sha256": "9aeb42dfe69cec1d35d8b3a7d6ae6dc62b7df9c6c53526e853f2dfc33be40401"
      },
      "pck": {
        "bytes": 35032,
        "sha256": "fdd4de1336b1c9f26fda5f18e14438f2f31bcc96f5d8cc8dfa7af7969c90aa00"
      }
    },
    "B": {
      "export": "B",
      "arm": "B",
      "editor": {
        "sha256": "52fc1ed16a12eb87a59533e48eb7e60c73e05ce08a9b3b2fc9f8a7fa3884a0d3"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "9aeb42dfe69cec1d35d8b3a7d6ae6dc62b7df9c6c53526e853f2dfc33be40401"
      },
      "binary": {
        "bytes": 135585560,
        "sha256": "9aeb42dfe69cec1d35d8b3a7d6ae6dc62b7df9c6c53526e853f2dfc33be40401"
      },
      "pck": {
        "bytes": 35032,
        "sha256": "a58d2fed9c11c92819a28bb9ce72a5c847f66fa7486ad25fbfc8788e6ff608f5"
      }
    },
    "C": {
      "export": "C",
      "arm": "C",
      "editor": {
        "sha256": "52fc1ed16a12eb87a59533e48eb7e60c73e05ce08a9b3b2fc9f8a7fa3884a0d3"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "9aeb42dfe69cec1d35d8b3a7d6ae6dc62b7df9c6c53526e853f2dfc33be40401"
      },
      "binary": {
        "bytes": 135585560,
        "sha256": "9aeb42dfe69cec1d35d8b3a7d6ae6dc62b7df9c6c53526e853f2dfc33be40401"
      },
      "pck": {
        "bytes": 1009448,
        "sha256": "4c0f02d0ea39764964dae00d40c1f9a5b8868b700983db1a6778200c0dd1118d"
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
    "M1": 0.8291990728717944,
    "M4": 0.0,
    "M7": 1.7825,
    "M8": 55283712.0,
    "M9": 114.99999999068655,
    "M10.commit": 0.047270068027210885,
    "M10.layout": 0.041187567440769415,
    "M10.mount": 0.03639974196575182,
    "M13": -49.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.367 | 0.313 | 0.415 |  |  |  |  | 1.943e+08 | 660 | 6 |
| unlimited | 0 | B | 0.902 | 0.72 | 1.154 |  |  |  |  | 2.233e+08 | 670 | 159 |
| unlimited | 0 | C | 0.805 | 0.626 | 1.002 |  |  |  |  | 2.46e+08 | 710 | 110 |
| unlimited | 1 | A | 0.368 | 0.307 | 0.433 |  |  |  |  | 1.925e+08 | 630 | 6 |
| unlimited | 1 | C | 0.827 | 0.626 | 1.033 |  |  |  |  | 2.467e+08 | 710 | 110 |
| unlimited | 1 | B | 0.894 | 0.716 | 1.137 |  |  |  |  | 2.239e+08 | 710 | 159 |
| unlimited | 2 | B | 0.904 | 0.723 | 1.158 |  |  |  |  | 2.236e+08 | 690 | 159 |
| unlimited | 2 | A | 0.376 | 0.315 | 0.428 |  |  |  |  | 1.969e+08 | 660 | 6 |
| unlimited | 2 | C | 0.843 | 0.627 | 1.082 |  |  |  |  | 2.467e+08 | 750 | 110 |
| unlimited | 3 | B | 0.898 | 0.721 | 1.152 |  |  |  |  | 2.242e+08 | 710 | 159 |
| unlimited | 3 | C | 0.827 | 0.631 | 1.024 |  |  |  |  | 2.461e+08 | 770 | 110 |
| unlimited | 3 | A | 0.38 | 0.31 | 0.464 |  |  |  |  | 1.945e+08 | 640 | 6 |
| unlimited | 4 | C | 0.822 | 0.627 | 1.034 |  |  |  |  | 2.482e+08 | 700 | 110 |
| unlimited | 4 | A | 0.358 | 0.307 | 0.401 |  |  |  |  | 1.924e+08 | 650 | 6 |
| unlimited | 4 | B | 0.874 | 0.717 | 1.122 |  |  |  |  | 2.24e+08 | 680 | 159 |
| unlimited | 5 | C | 0.792 | 0.623 | 0.983 |  |  |  |  | 2.462e+08 | 720 | 110 |
| unlimited | 5 | B | 0.882 | 0.72 | 1.117 |  |  |  |  | 2.236e+08 | 670 | 159 |
| unlimited | 5 | A | 0.362 | 0.309 | 0.401 |  |  |  |  | 1.941e+08 | 640 | 6 |
| unlimited | 6 | C | 0.787 | 0.622 | 0.969 |  |  |  |  | 2.459e+08 | 740 | 110 |
| unlimited | 6 | B | 0.888 | 0.719 | 1.12 |  |  |  |  | 2.238e+08 | 710 | 159 |
| unlimited | 6 | A | 0.375 | 0.313 | 0.429 |  |  |  |  | 1.946e+08 | 640 | 6 |
| unlimited | 7 | C | 0.796 | 0.624 | 1.001 |  |  |  |  | 2.46e+08 | 730 | 110 |
| unlimited | 7 | A | 0.361 | 0.309 | 0.397 |  |  |  |  | 1.922e+08 | 640 | 6 |
| unlimited | 7 | B | 0.878 | 0.719 | 1.118 |  |  |  |  | 2.241e+08 | 720 | 159 |
| unlimited | 8 | B | 0.912 | 0.716 | 1.244 |  |  |  |  | 2.233e+08 | 700 | 159 |
| unlimited | 8 | C | 0.801 | 0.623 | 0.984 |  |  |  |  | 2.463e+08 | 710 | 110 |
| unlimited | 8 | A | 0.354 | 0.304 | 0.385 |  |  |  |  | 1.92e+08 | 700 | 6 |
| unlimited | 9 | B | 0.885 | 0.718 | 1.122 |  |  |  |  | 2.239e+08 | 660 | 159 |
| unlimited | 9 | A | 0.369 | 0.314 | 0.409 |  |  |  |  | 1.95e+08 | 630 | 6 |
| unlimited | 9 | C | 0.788 | 0.624 | 0.975 |  |  |  |  | 2.46e+08 | 710 | 110 |
| unlimited | 10 | A | 0.357 | 0.308 | 0.395 |  |  |  |  | 1.926e+08 | 640 | 6 |
| unlimited | 10 | C | 0.786 | 0.621 | 0.973 |  |  |  |  | 2.459e+08 | 710 | 110 |
| unlimited | 10 | B | 0.886 | 0.728 | 1.148 |  |  |  |  | 2.239e+08 | 680 | 159 |
| unlimited | 11 | A | 0.366 | 0.311 | 0.402 |  |  |  |  | 1.919e+08 | 630 | 6 |
| unlimited | 11 | B | 0.883 | 0.722 | 1.13 |  |  |  |  | 2.236e+08 | 680 | 159 |
| unlimited | 11 | C | 0.837 | 0.625 | 1.077 |  |  |  |  | 2.467e+08 | 710 | 110 |
| presented | 0 | A |  |  |  | 0 | 35.26 | 20.72 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 56.14 | 43.44 | 1.082 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 54.64 | 38.77 | 1.69 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.45 | 20.19 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 54.67 | 38.71 | 1.653 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 56.52 | 43.65 | 1.066 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 57.15 | 43.94 | 1.094 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 34.99 | 20.72 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 54.5 | 38.71 | 1.76 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 56.64 | 43.94 | 1.107 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 55.01 | 39.05 | 1.746 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 36.29 | 21.57 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 55.66 | 39.44 | 1.805 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.98 | 20.54 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 56.49 | 43.79 | 1.092 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 54.82 | 38.78 | 1.69 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 56.64 | 44.11 | 1.083 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.9 | 20.54 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 55.01 | 39.05 | 1.706 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 57.01 | 44.14 | 1.084 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.8 | 20.37 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 55.01 | 38.88 | 1.757 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.75 | 20.71 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 56.48 | 43.78 | 1.089 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 57.3 | 44.43 | 1.091 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 54.78 | 38.91 | 1.7 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.83 | 20.56 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 56.98 | 44.28 | 1.09 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.63 | 20.54 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 54.67 | 38.71 | 1.659 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 34.65 | 20.21 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 54.29 | 38.25 | 1.632 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 58.13 | 44.93 | 1.107 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.82 | 20.55 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 56.69 | 43.65 | 1.073 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 54.67 | 38.54 | 1.696 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 1.57 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 1.57 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 1.69 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.71 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.73 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.73 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.76 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.78 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 1.79 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.97 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.97 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.97 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.98 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.98 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.98 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.98 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.90 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.83 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.84 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.84 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.78 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.71 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.66 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.66 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.60 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.72 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.82 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.82 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.83 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.85 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.86 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.86 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.79 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.81 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.74 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.74 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.46 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.25 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.29 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.21 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.13 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.54 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.60 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.39 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.44 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.29 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.32 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.73 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.36 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.11 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.19 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.19 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.24 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.29 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.21 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.24 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.43 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.29 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.31 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.13 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.09 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.26 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.39 | powersave |  |
| presented | 11 | A | 1 | True |  | 2.00 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.96 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.64 | powersave |  |
