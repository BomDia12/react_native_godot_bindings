# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2521 | -0.5263 | [-0.5388, -0.4868] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2993 | -0.6496 | [-0.6564, -0.6424] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.2045 | -0.3473 | [-0.3547, -0.3395] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.3435 | [-0.349, -0.3396] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.5931 | [-0.5986, -0.5863] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.3298 | [0.3117, 0.347] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 4.229e+07 | [4.215e+07, 4.24e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 37.5 | [10, 55] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.872, C 0.515
- M2 (median frame time (ms)): B 0.7165, C 0.3745
- M3 (p99 frame time (ms)): B 1.102, C 0.78
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 55.98, C 39.72
- M6 (main-thread CPU ms per second): B 43.03, C 23.77
- M7 (median input latency (ms)): B 1.039, C 1.37
- M8 (peak RSS (bytes)): B 2.101e+08, C 2.524e+08
- M9 (startup (ms)): B 685, C 730

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.10191666666666667,
      "maxMs": 0.483
    },
    "layout": {
      "p95MeanMs": 0.0925,
      "maxMs": 0.455
    },
    "mount": {
      "p95MeanMs": 0.0256,
      "maxMs": 0.081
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
      "estimate": 0.3833065948879484,
      "interval": [
        0.3668838470975089,
        0.4134198751876299
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.226147872529034,
      "interval": [
        0.2174635704192403,
        0.2334962559899506
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 0.7012059767113304,
      "interval": [
        0.6791400047128422,
        0.726005071665226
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
      "estimate": 0.15286496905885474,
      "interval": [
        0.14737234299578042,
        0.1586272550497536
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.18516388520141042,
      "interval": [
        0.18102652017176396,
        0.19266595276137286
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 71385088.0,
      "interval": [
        71229440.0,
        71483392.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 85.00000019557828,
      "interval": [
        50.00000016298151,
        119.99999976251297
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
  "level": 0.996875,
  "slotsPerCheck": 4,
  "budgets": {
    "M1": 0.46423481456338667,
    "M4": 0.0,
    "M7": 1.39425,
    "M8": 71643136.0,
    "M9": 139.99999989755452,
    "M10.commit": 0.11341666666666667,
    "M10.layout": 0.10432142857142856,
    "M10.mount": 0.027083333333333334,
    "M13": 18.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.362 | 0.305 | 0.4 |  |  |  |  | 1.809e+08 | 640 | 6 |
| unlimited | 0 | B | 0.89 | 0.725 | 1.115 |  |  |  |  | 2.102e+08 | 670 | 159 |
| unlimited | 0 | C | 0.518 | 0.379 | 0.773 |  |  |  |  | 2.523e+08 | 740 | 18 |
| unlimited | 1 | B | 0.87 | 0.717 | 1.102 |  |  |  |  | 2.101e+08 | 680 | 159 |
| unlimited | 1 | A | 0.361 | 0.301 | 0.391 |  |  |  |  | 1.815e+08 | 630 | 6 |
| unlimited | 1 | C | 0.52 | 0.375 | 0.778 |  |  |  |  | 2.524e+08 | 730 | 18 |
| unlimited | 2 | C | 0.599 | 0.379 | 0.834 |  |  |  |  | 2.524e+08 | 780 | 18 |
| unlimited | 2 | B | 0.907 | 0.725 | 1.196 |  |  |  |  | 2.1e+08 | 680 | 159 |
| unlimited | 2 | A | 0.358 | 0.301 | 0.393 |  |  |  |  | 1.812e+08 | 640 | 6 |
| unlimited | 3 | C | 0.546 | 0.381 | 0.835 |  |  |  |  | 2.525e+08 | 750 | 18 |
| unlimited | 3 | A | 0.361 | 0.305 | 0.397 |  |  |  |  | 1.807e+08 | 630 | 6 |
| unlimited | 3 | B | 0.87 | 0.713 | 1.096 |  |  |  |  | 2.101e+08 | 690 | 159 |
| unlimited | 4 | A | 0.348 | 0.297 | 0.378 |  |  |  |  | 1.809e+08 | 640 | 6 |
| unlimited | 4 | B | 0.874 | 0.716 | 1.104 |  |  |  |  | 2.101e+08 | 710 | 159 |
| unlimited | 4 | C | 0.526 | 0.379 | 0.787 |  |  |  |  | 2.524e+08 | 750 | 18 |
| unlimited | 5 | B | 0.867 | 0.716 | 1.088 |  |  |  |  | 2.1e+08 | 710 | 159 |
| unlimited | 5 | A | 0.354 | 0.3 | 0.399 |  |  |  |  | 1.812e+08 | 690 | 6 |
| unlimited | 5 | C | 0.502 | 0.3685 | 0.769 |  |  |  |  | 2.524e+08 | 720 | 18 |
| unlimited | 6 | C | 0.509 | 0.375 | 0.779 |  |  |  |  | 2.525e+08 | 690 | 18 |
| unlimited | 6 | B | 0.872 | 0.713 | 1.095 |  |  |  |  | 2.108e+08 | 770 | 159 |
| unlimited | 6 | A | 0.352 | 0.296 | 0.387 |  |  |  |  | 1.81e+08 | 710 | 6 |
| unlimited | 7 | C | 0.512 | 0.374 | 0.782 |  |  |  |  | 2.526e+08 | 700 | 18 |
| unlimited | 7 | A | 0.353 | 0.3 | 0.393 |  |  |  |  | 1.811e+08 | 630 | 6 |
| unlimited | 7 | B | 0.869 | 0.719 | 1.102 |  |  |  |  | 2.102e+08 | 670 | 159 |
| unlimited | 8 | A | 0.351 | 0.3 | 0.396 |  |  |  |  | 1.809e+08 | 640 | 6 |
| unlimited | 8 | B | 0.874 | 0.721 | 1.11 |  |  |  |  | 2.101e+08 | 770 | 159 |
| unlimited | 8 | C | 0.507 | 0.372 | 0.773 |  |  |  |  | 2.523e+08 | 780 | 18 |
| unlimited | 9 | B | 0.872 | 0.716 | 1.104 |  |  |  |  | 2.102e+08 | 690 | 159 |
| unlimited | 9 | A | 0.348 | 0.298 | 0.38 |  |  |  |  | 1.81e+08 | 630 | 6 |
| unlimited | 9 | C | 0.518 | 0.37 | 0.774 |  |  |  |  | 2.524e+08 | 730 | 18 |
| unlimited | 10 | C | 0.51 | 0.374 | 0.781 |  |  |  |  | 2.527e+08 | 710 | 18 |
| unlimited | 10 | B | 0.867 | 0.715 | 1.098 |  |  |  |  | 2.101e+08 | 670 | 159 |
| unlimited | 10 | A | 0.346 | 0.294 | 0.387 |  |  |  |  | 1.813e+08 | 640 | 6 |
| unlimited | 11 | C | 0.512 | 0.374 | 0.781 |  |  |  |  | 2.523e+08 | 700 | 18 |
| unlimited | 11 | A | 0.345 | 0.294 | 0.375 |  |  |  |  | 1.811e+08 | 650 | 6 |
| unlimited | 11 | B | 0.878 | 0.7195 | 1.099 |  |  |  |  | 2.102e+08 | 680 | 159 |
| presented | 0 | A |  |  |  | 0 | 34.47 | 19.86 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 55.81 | 43.11 | 1.035 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 39.57 | 23.87 | 1.402 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 55.84 | 42.8 | 1.037 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.28 | 19.85 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 39.39 | 23.6 | 1.349 |  |  |  |
| presented | 2 | C |  |  |  | 0 | 39.76 | 23.89 | 1.353 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 56.64 | 43.78 | 1.059 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 33.97 | 19.87 |  |  |  |  |
| presented | 3 | C |  |  |  | 0 | 39.76 | 23.72 | 1.368 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.27 | 19.85 |  |  |  |  |
| presented | 3 | B |  |  |  | 0 | 56.05 | 42.97 | 1.047 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.12 | 20.03 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 55.99 | 43.12 | 1.04 |  |  |  |
| presented | 4 | C |  |  |  | 0 | 40.06 | 24.1 | 1.386 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 55.71 | 42.8 | 1.03 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 33.96 | 19.86 |  |  |  |  |
| presented | 5 | C |  |  |  | 0 | 39.61 | 23.9 | 1.363 |  |  |  |
| presented | 6 | C |  |  |  | 0 | 39.91 | 23.78 | 1.385 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 56.13 | 42.93 | 1.031 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 33.76 | 19.68 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 39.38 | 23.76 | 1.385 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 33.97 | 19.53 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 56.29 | 43.43 | 1.038 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.1 | 19.68 |  |  |  |  |
| presented | 8 | B |  |  |  | 0 | 55.49 | 42.95 | 1.043 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 39.57 | 23.71 | 1.373 |  |  |  |
| presented | 9 | B |  |  |  | 0 | 55.63 | 42.76 | 1.024 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 33.79 | 19.36 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 39.73 | 24.11 | 1.372 |  |  |  |
| presented | 10 | C |  |  |  | 0 | 39.72 | 23.76 | 1.348 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 55.96 | 43.1 | 1.058 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 33.96 | 19.7 |  |  |  |  |
| presented | 11 | C |  |  |  | 0 | 39.72 | 23.76 | 1.368 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.1 | 19.89 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 56.17 | 43.3 | 1.06 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.66 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.85 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 1.10 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.34 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.82 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.82 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 2.00 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 2.88 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 2.81 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 2.81 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 2.83 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 2.76 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 2.62 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 2.49 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 2.37 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 2.34 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 2.21 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 2.21 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 2.10 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 2.10 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 2.09 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 2.08 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 2.00 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.92 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.92 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.92 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.85 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.79 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.81 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.75 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.77 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.70 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.73 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.73 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.67 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.54 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.76 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.25 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.31 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.51 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.14 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.08 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.27 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.05 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.53 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.27 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.05 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.18 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.47 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.22 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.14 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.63 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.50 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.32 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.28 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.35 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.29 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.18 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.31 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.26 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.72 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.38 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.21 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.04 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.21 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.07 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.76 | powersave |  |
