# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2473 | -0.1052 | [-0.135, -0.05693] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2988 | -0.1441 | [-0.1487, -0.1401] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.1962 | -0.06849 | [-0.1094, -0.05006] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.02953 | [-0.03552, -0.02548] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.1153 | [-0.1224, -0.1097] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.6591 | [0.6375, 0.6797] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 4.279e+07 | [4.273e+07, 4.284e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 30 | [10, 35] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.891, C 0.816
- M2 (median frame time (ms)): B 0.718, C 0.622
- M3 (p99 frame time (ms)): B 1.153, C 1.097
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 55.66, C 54.11
- M6 (main-thread CPU ms per second): B 42.88, C 38.16
- M7 (median input latency (ms)): B 1.033, C 1.685
- M8 (peak RSS (bytes)): B 2.1e+08, C 2.529e+08
- M9 (startup (ms)): B 680, C 710

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.049357614607614606,
      "maxMs": 3.951
    },
    "layout": {
      "p95MeanMs": 0.043606060606060607,
      "maxMs": 3.899
    },
    "mount": {
      "p95MeanMs": 0.02080769230769231,
      "maxMs": 0.092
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
      "estimate": 0.8270385607625069,
      "interval": [
        0.7966793091572097,
        0.885310628278556
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.7334840816235133,
      "interval": [
        0.7267002919535511,
        0.7398605888470828
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 0.9940774201248448,
      "interval": [
        0.9498217822868544,
        1.0305335780138227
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
      "estimate": 0.46547397453596145,
      "interval": [
        0.4621014392082005,
        0.46990933730704365
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.6682461595394963,
      "interval": [
        0.659416809921348,
        0.6725008499356948
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 71953408.0,
      "interval": [
        71753728.0,
        72173568.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 67.49999997555278,
      "interval": [
        35.00000003259652,
        94.99999997206004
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
        "bytes": 39912,
        "sha256": "7cffdd9e9d838edadb5a1d3350bf925c7529909fddb3dfde015347f0de225dfb"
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
        "bytes": 39912,
        "sha256": "2d9d93d5e7f11ed1b3595ac89fbaa5062390414338dd505eb197097f7ceba5d2"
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
        "bytes": 1014976,
        "sha256": "b16ab704b18855348cdbbc510d986b5b0cc5e3f1c736d96771f97ee13526603c"
      },
      "library": {
        "bytes": 67307696,
        "sha256": "eb6ddb464ced50e23faac0532ae67f0755a7072093553b092802529464ec2bf5"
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
    "M1": 0.9606396644682107,
    "M4": 0.0,
    "M7": 1.736,
    "M8": 72411136.0,
    "M9": 139.99999995576206,
    "M10.commit": 0.06657141429285357,
    "M10.layout": 0.059426861569215395,
    "M10.mount": 0.02746483976321698,
    "M13": 110.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.354 | 0.299 | 0.408 |  |  |  |  | 1.806e+08 | 640 | 6 |
| unlimited | 0 | B | 0.879 | 0.714 | 1.12 |  |  |  |  | 2.1e+08 | 740 | 159 |
| unlimited | 0 | C | 0.802 | 0.621 | 1.052 |  |  |  |  | 2.529e+08 | 730 | 110 |
| unlimited | 1 | A | 0.357 | 0.299 | 0.404 |  |  |  |  | 1.808e+08 | 690 | 6 |
| unlimited | 1 | C | 0.957 | 0.626 | 1.122 |  |  |  |  | 2.528e+08 | 690 | 110 |
| unlimited | 1 | B | 0.959 | 0.725 | 1.21 |  |  |  |  | 2.101e+08 | 660 | 159 |
| unlimited | 2 | B | 1.021 | 0.72 | 1.338 |  |  |  |  | 2.099e+08 | 730 | 159 |
| unlimited | 2 | A | 0.358 | 0.299 | 0.41 |  |  |  |  | 1.81e+08 | 630 | 6 |
| unlimited | 2 | C | 0.855 | 0.622 | 1.156 |  |  |  |  | 2.529e+08 | 710 | 110 |
| unlimited | 3 | B | 0.896 | 0.719 | 1.158 |  |  |  |  | 2.1e+08 | 680 | 159 |
| unlimited | 3 | C | 0.822 | 0.618 | 1.086 |  |  |  |  | 2.529e+08 | 710 | 110 |
| unlimited | 3 | A | 0.349 | 0.295 | 0.384 |  |  |  |  | 1.804e+08 | 630 | 6 |
| unlimited | 4 | C | 0.907 | 0.623 | 1.23 |  |  |  |  | 2.528e+08 | 700 | 110 |
| unlimited | 4 | A | 0.356 | 0.297 | 0.427 |  |  |  |  | 1.81e+08 | 630 | 6 |
| unlimited | 4 | B | 0.894 | 0.718 | 1.191 |  |  |  |  | 2.099e+08 | 670 | 159 |
| unlimited | 5 | C | 0.823 | 0.623 | 1.131 |  |  |  |  | 2.529e+08 | 710 | 110 |
| unlimited | 5 | B | 0.942 | 0.718 | 1.235 |  |  |  |  | 2.101e+08 | 680 | 159 |
| unlimited | 5 | A | 0.357 | 0.3 | 0.406 |  |  |  |  | 1.814e+08 | 650 | 6 |
| unlimited | 6 | C | 0.815 | 0.621 | 1.116 |  |  |  |  | 2.529e+08 | 800 | 110 |
| unlimited | 6 | B | 0.971 | 0.723 | 1.326 |  |  |  |  | 2.101e+08 | 780 | 159 |
| unlimited | 6 | A | 0.366 | 0.302 | 0.436 |  |  |  |  | 1.807e+08 | 630 | 6 |
| unlimited | 7 | C | 0.817 | 0.627 | 1.107 |  |  |  |  | 2.528e+08 | 710 | 110 |
| unlimited | 7 | A | 0.371 | 0.303 | 0.467 |  |  |  |  | 1.807e+08 | 690 | 6 |
| unlimited | 7 | B | 0.888 | 0.715 | 1.148 |  |  |  |  | 2.1e+08 | 690 | 159 |
| unlimited | 8 | B | 0.863 | 0.714 | 1.086 |  |  |  |  | 2.101e+08 | 660 | 159 |
| unlimited | 8 | C | 0.763 | 0.617 | 1.014 |  |  |  |  | 2.528e+08 | 690 | 110 |
| unlimited | 8 | A | 0.353 | 0.302 | 0.391 |  |  |  |  | 1.81e+08 | 640 | 6 |
| unlimited | 9 | B | 0.872 | 0.72 | 1.1 |  |  |  |  | 2.1e+08 | 680 | 159 |
| unlimited | 9 | A | 0.35 | 0.298 | 0.381 |  |  |  |  | 1.806e+08 | 640 | 6 |
| unlimited | 9 | C | 0.767 | 0.619 | 1.023 |  |  |  |  | 2.529e+08 | 750 | 110 |
| unlimited | 10 | A | 0.35 | 0.297 | 0.381 |  |  |  |  | 1.811e+08 | 660 | 6 |
| unlimited | 10 | C | 0.782 | 0.622 | 1.033 |  |  |  |  | 2.528e+08 | 730 | 110 |
| unlimited | 10 | B | 0.861 | 0.715 | 1.101 |  |  |  |  | 2.1e+08 | 690 | 159 |
| unlimited | 11 | A | 0.345 | 0.293 | 0.372 |  |  |  |  | 1.811e+08 | 720 | 6 |
| unlimited | 11 | B | 0.87 | 0.716 | 1.101 |  |  |  |  | 2.101e+08 | 680 | 159 |
| unlimited | 11 | C | 0.777 | 0.622 | 1.037 |  |  |  |  | 2.528e+08 | 720 | 110 |
| presented | 0 | A |  |  |  | 0 | 33.96 | 19.86 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 56.68 | 43.64 | 1.035 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 54.11 | 38.08 | 1.717 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 33.95 | 19.69 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 53.84 | 37.7 | 1.644 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 55.64 | 42.78 | 1.03 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 55.47 | 42.94 | 1.038 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 33.62 | 19.53 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 53.97 | 38.1 | 1.7 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 55.72 | 42.81 | 1.022 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 54.11 | 38.41 | 1.677 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.13 | 19.7 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 54.14 | 38.43 | 1.683 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 33.96 | 19.7 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 55.88 | 42.97 | 1.05 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 53.96 | 38.09 | 1.683 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 55.72 | 42.81 | 1.035 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 33.96 | 19.86 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 53.77 | 38.08 | 1.679 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 56.05 | 43.14 | 1.066 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.12 | 19.52 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 54.26 | 38.23 | 1.712 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 33.6 | 19.34 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 55.64 | 42.94 | 1.031 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 55.46 | 42.6 | 1.018 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 54.29 | 38.42 | 1.706 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.14 | 19.53 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 55.67 | 42.97 | 1.045 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 33.8 | 19.7 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 54.05 | 38.48 | 1.686 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 33.96 | 19.53 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 54.14 | 38.1 | 1.68 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 55.32 | 42.62 | 1.01 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.1 | 19.68 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 55.66 | 42.79 | 1.025 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 54.32 | 38.44 | 1.736 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.73 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.92 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 1.00 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.00 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.00 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.08 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.30 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 1.30 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.35 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.41 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.53 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.81 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.81 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.91 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 2.00 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 2.16 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 2.14 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 2.14 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 2.13 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 2.36 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 2.36 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 2.33 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 2.47 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 2.43 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 2.39 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 2.39 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 2.28 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 2.18 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 2.18 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 2.16 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.99 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.99 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.99 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.91 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 2.08 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.53 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.57 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.51 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.31 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.07 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.23 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.32 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.20 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.11 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.46 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.31 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.51 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.24 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.20 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.07 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.10 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.24 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.08 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.34 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.31 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.40 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.41 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.07 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.16 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.05 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.12 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.25 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.52 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.34 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.11 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.07 | powersave |  |
