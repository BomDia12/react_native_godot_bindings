# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2499 | -0.0944 | [-0.09896, -0.08909] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2975 | -0.1336 | [-0.1385, -0.129] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.203 | -0.1121 | [-0.1195, -0.1053] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.03053 | [-0.03824, -0.005504] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.1178 | [-0.1266, -0.09975] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.4584 | [0.431, 0.4978] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 2.426e+07 | [2.26e+07, 2.525e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 15 | [5, 35] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.8805, C 0.8
- M2 (median frame time (ms)): B 0.7215, C 0.6325
- M3 (p99 frame time (ms)): B 1.111, C 0.9905
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 57.15, C 55.24
- M6 (main-thread CPU ms per second): B 43.95, C 38.88
- M7 (median input latency (ms)): B 1.117, C 1.566
- M8 (peak RSS (bytes)): B 2.237e+08, C 2.487e+08
- M9 (startup (ms)): B 700, C 720

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.0362112676056338,
      "maxMs": 0.313
    },
    "layout": {
      "p95MeanMs": 0.03225801282051283,
      "maxMs": 0.298
    },
    "mount": {
      "p95MeanMs": 0.03018549491392801,
      "maxMs": 0.082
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
      "estimate": 0.7900571572718049,
      "interval": [
        0.7759278096823892,
        0.8034767311412419
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.7104184337729561,
      "interval": [
        0.6987914347669207,
        0.7203706391706017
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 0.9066652012135463,
      "interval": [
        0.8860402658235318,
        0.9249613625589314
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
      "estimate": 0.4471158914986449,
      "interval": [
        0.4409063961210722,
        0.45999831306209593
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.6327442371166507,
      "interval": [
        0.6223942489396965,
        0.6453700646520337
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 53891072.0,
      "interval": [
        51892224.0,
        55789568.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 55.00000000756751,
      "interval": [
        30.00000001338799,
        75.00000001164153
      ],
      "scale": "difference"
    }
  },
  "M12": {
    "A": {
      "arm": "A",
      "editor": {
        "sha256": "a1aed766394908c11bcdcc631bd86ddec97b9074c2079e1349f2e8829882400e"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "8af39ef5c12c73c8aa0270a2190d4928c05ada76d58152ac5d2d97e7374adf1d"
      },
      "binary": {
        "bytes": 135659064,
        "sha256": "8af39ef5c12c73c8aa0270a2190d4928c05ada76d58152ac5d2d97e7374adf1d"
      },
      "pck": {
        "bytes": 35032,
        "sha256": "b24a7cd8664bdaca3c8f8cc3f986fcffba8d8e29e0fbdc143af8361d04769512"
      }
    },
    "B": {
      "arm": "B",
      "editor": {
        "sha256": "a1aed766394908c11bcdcc631bd86ddec97b9074c2079e1349f2e8829882400e"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "8af39ef5c12c73c8aa0270a2190d4928c05ada76d58152ac5d2d97e7374adf1d"
      },
      "binary": {
        "bytes": 135659064,
        "sha256": "8af39ef5c12c73c8aa0270a2190d4928c05ada76d58152ac5d2d97e7374adf1d"
      },
      "pck": {
        "bytes": 35032,
        "sha256": "8c8c5bd3631ae9a8799d4ff6c2edc70d0de69e930517f10a62536cc4442c3ada"
      }
    },
    "C": {
      "arm": "C",
      "editor": {
        "sha256": "a1aed766394908c11bcdcc631bd86ddec97b9074c2079e1349f2e8829882400e"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "8af39ef5c12c73c8aa0270a2190d4928c05ada76d58152ac5d2d97e7374adf1d"
      },
      "binary": {
        "bytes": 135659064,
        "sha256": "8af39ef5c12c73c8aa0270a2190d4928c05ada76d58152ac5d2d97e7374adf1d"
      },
      "pck": {
        "bytes": 1009448,
        "sha256": "228086561166038aca234d52831fef07c99e08fe5a6a3f94ead54c3bdc0b6f5d"
      }
    },
    "A-control": {
      "arm": "A",
      "editor": {
        "sha256": "900a6f9e28faa81e89dd5ef25d54438ca9ddffb5efa5a96d4f6e0eaf31fbc78d"
      },
      "template": {
        "file": "control_template_release.x86_64",
        "sha256": "dd4eebcd46bc684bcd655cc9c57f021e7c25d8b6d379b7350dfe85e24f7f4bac"
      },
      "binary": {
        "bytes": 86201688,
        "sha256": "dd4eebcd46bc684bcd655cc9c57f021e7c25d8b6d379b7350dfe85e24f7f4bac"
      },
      "pck": {
        "bytes": 34952,
        "sha256": "05a0ad4bb4a65575464ddec700c27e882c4b77476a6fa69a5f8aea33c838a899"
      }
    },
    "check": {
      "arm": "check",
      "editor": {
        "sha256": "a1aed766394908c11bcdcc631bd86ddec97b9074c2079e1349f2e8829882400e"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "8af39ef5c12c73c8aa0270a2190d4928c05ada76d58152ac5d2d97e7374adf1d"
      },
      "binary": {
        "bytes": 135659064,
        "sha256": "8af39ef5c12c73c8aa0270a2190d4928c05ada76d58152ac5d2d97e7374adf1d"
      },
      "pck": {
        "bytes": 35032,
        "sha256": "ffbc4f568b6a49573830aa03d7303af8a99e564338015c0a170fff0bdfb0321a"
      }
    },
    "A-js": {
      "arm": "A",
      "editor": {
        "sha256": "826f79e00869a86dfa54c15da6b7ff57df1ab7dba411cb87ca8970bf7ba77542"
      },
      "template": {
        "file": "godotjs_template_release.x86_64",
        "sha256": "6c6241fcdd2330df351b7a021637106f92ba982fab58d589ea1c18a356103656"
      },
      "binary": {
        "bytes": 106572104,
        "sha256": "6c6241fcdd2330df351b7a021637106f92ba982fab58d589ea1c18a356103656"
      },
      "pck": {
        "bytes": 34952,
        "sha256": "27dc11ec2d20cd7fd3c50dde0c5ca5276a3f0adaeef649db150da5250a41bc83"
      }
    },
    "B-js": {
      "arm": "B",
      "editor": {
        "sha256": "826f79e00869a86dfa54c15da6b7ff57df1ab7dba411cb87ca8970bf7ba77542"
      },
      "template": {
        "file": "godotjs_template_release.x86_64",
        "sha256": "6c6241fcdd2330df351b7a021637106f92ba982fab58d589ea1c18a356103656"
      },
      "binary": {
        "bytes": 106572104,
        "sha256": "6c6241fcdd2330df351b7a021637106f92ba982fab58d589ea1c18a356103656"
      },
      "pck": {
        "bytes": 35200,
        "sha256": "1d6f15d51ff2af905eea362399f9397f860b193d4be4fba1934bf75178427dcd"
      }
    },
    "D": {
      "arm": "D",
      "editor": {
        "sha256": "826f79e00869a86dfa54c15da6b7ff57df1ab7dba411cb87ca8970bf7ba77542"
      },
      "template": {
        "file": "godotjs_template_release.x86_64",
        "sha256": "6c6241fcdd2330df351b7a021637106f92ba982fab58d589ea1c18a356103656"
      },
      "binary": {
        "bytes": 106572104,
        "sha256": "6c6241fcdd2330df351b7a021637106f92ba982fab58d589ea1c18a356103656"
      },
      "pck": {
        "bytes": 799632,
        "sha256": "7205cc025abeffb6a08aeaa3a39d95b186b4b6142359f57795cb1d978988d334"
      },
      "library": {
        "bytes": 15830584,
        "sha256": "a14ab31c2fcb3e025f849859e1cbbd5027c9295f2eecc9112a7c52cf6cfcc25f"
      }
    },
    "check-js": {
      "arm": "check",
      "editor": {
        "sha256": "826f79e00869a86dfa54c15da6b7ff57df1ab7dba411cb87ca8970bf7ba77542"
      },
      "template": {
        "file": "godotjs_template_release.x86_64",
        "sha256": "6c6241fcdd2330df351b7a021637106f92ba982fab58d589ea1c18a356103656"
      },
      "binary": {
        "bytes": 106572104,
        "sha256": "6c6241fcdd2330df351b7a021637106f92ba982fab58d589ea1c18a356103656"
      },
      "pck": {
        "bytes": 35200,
        "sha256": "37fe0d3dce7abbdb6e6b84fba5d2d1f7f1a85a446a78a2650aea813f0dd3ab88"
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
    "M1": 0.8198971927750891,
    "M4": 0.0,
    "M7": 1.7715,
    "M8": 58044416.0,
    "M9": 95.0000000011645,
    "M10.commit": 0.03800347222222222,
    "M10.layout": 0.03389930555555555,
    "M10.mount": 0.030297046165884196,
    "M13": -49.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.369 | 0.315 | 0.408 |  |  |  |  | 1.939e+08 | 680 | 6 |
| unlimited | 0 | B | 0.876 | 0.721 | 1.104 |  |  |  |  | 2.238e+08 | 690 | 159 |
| unlimited | 0 | C | 0.809 | 0.635 | 1.001 |  |  |  |  | 2.475e+08 | 710 | 110 |
| unlimited | 1 | A | 0.368 | 0.316 | 0.406 |  |  |  |  | 1.915e+08 | 670 | 6 |
| unlimited | 1 | C | 0.801 | 0.632 | 0.994 |  |  |  |  | 2.507e+08 | 730 | 110 |
| unlimited | 1 | B | 0.88 | 0.719 | 1.114 |  |  |  |  | 2.291e+08 | 690 | 159 |
| unlimited | 2 | B | 0.882 | 0.727 | 1.113 |  |  |  |  | 2.225e+08 | 690 | 159 |
| unlimited | 2 | A | 0.375 | 0.316 | 0.417 |  |  |  |  | 1.933e+08 | 620 | 6 |
| unlimited | 2 | C | 0.795 | 0.627 | 0.995 |  |  |  |  | 2.475e+08 | 720 | 110 |
| unlimited | 3 | B | 0.876 | 0.719 | 1.096 |  |  |  |  | 2.223e+08 | 760 | 159 |
| unlimited | 3 | C | 0.799 | 0.631 | 0.984 |  |  |  |  | 2.472e+08 | 770 | 110 |
| unlimited | 3 | A | 0.361 | 0.31 | 0.399 |  |  |  |  | 1.951e+08 | 800 | 6 |
| unlimited | 4 | C | 0.802 | 0.634 | 0.994 |  |  |  |  | 2.501e+08 | 720 | 110 |
| unlimited | 4 | A | 0.35 | 0.304 | 0.387 |  |  |  |  | 2.019e+08 | 670 | 6 |
| unlimited | 4 | B | 0.881 | 0.726 | 1.118 |  |  |  |  | 2.32e+08 | 720 | 159 |
| unlimited | 5 | C | 0.806 | 0.631 | 1.005 |  |  |  |  | 2.488e+08 | 710 | 110 |
| unlimited | 5 | B | 0.877 | 0.72 | 1.115 |  |  |  |  | 2.229e+08 | 710 | 159 |
| unlimited | 5 | A | 0.362 | 0.309 | 0.391 |  |  |  |  | 1.929e+08 | 660 | 6 |
| unlimited | 6 | C | 0.798 | 0.63 | 0.978 |  |  |  |  | 2.479e+08 | 740 | 110 |
| unlimited | 6 | B | 0.879 | 0.727 | 1.108 |  |  |  |  | 2.233e+08 | 730 | 159 |
| unlimited | 6 | A | 0.363 | 0.309 | 0.407 |  |  |  |  | 1.923e+08 | 650 | 6 |
| unlimited | 7 | C | 0.803 | 0.637 | 0.993 |  |  |  |  | 2.487e+08 | 710 | 110 |
| unlimited | 7 | A | 0.357 | 0.307 | 0.389 |  |  |  |  | 1.938e+08 | 690 | 6 |
| unlimited | 7 | B | 0.883 | 0.721 | 1.101 |  |  |  |  | 2.236e+08 | 700 | 159 |
| unlimited | 8 | B | 0.885 | 0.722 | 1.098 |  |  |  |  | 2.227e+08 | 700 | 159 |
| unlimited | 8 | C | 0.798 | 0.629 | 0.984 |  |  |  |  | 2.495e+08 | 720 | 110 |
| unlimited | 8 | A | 0.373 | 0.317 | 0.417 |  |  |  |  | 1.986e+08 | 650 | 6 |
| unlimited | 9 | B | 0.872 | 0.72 | 1.095 |  |  |  |  | 2.238e+08 | 690 | 159 |
| unlimited | 9 | A | 0.367 | 0.312 | 0.401 |  |  |  |  | 1.948e+08 | 690 | 6 |
| unlimited | 9 | C | 0.8 | 0.634 | 0.988 |  |  |  |  | 2.486e+08 | 780 | 110 |
| unlimited | 10 | A | 0.36 | 0.309 | 0.393 |  |  |  |  | 1.921e+08 | 670 | 6 |
| unlimited | 10 | C | 0.8 | 0.633 | 0.985 |  |  |  |  | 2.49e+08 | 730 | 110 |
| unlimited | 10 | B | 0.882 | 0.726 | 1.123 |  |  |  |  | 2.254e+08 | 700 | 159 |
| unlimited | 11 | A | 0.359 | 0.308 | 0.389 |  |  |  |  | 1.961e+08 | 660 | 6 |
| unlimited | 11 | B | 0.885 | 0.726 | 1.12 |  |  |  |  | 2.239e+08 | 720 | 159 |
| unlimited | 11 | C | 0.8 | 0.633 | 0.987 |  |  |  |  | 2.474e+08 | 710 | 110 |
| presented | 0 | A |  |  |  | 0 | 35.46 | 20.7 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 57.3 | 43.77 | 1.075 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 55.44 | 39.08 | 1.561 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 35.63 | 20.7 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 56.2 | 39.39 | 1.602 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 57.5 | 44.29 | 1.145 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 57.15 | 43.78 | 1.123 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.47 | 20.87 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 55.11 | 38.74 | 1.567 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 57.16 | 43.96 | 1.134 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 58.95 | 41.2 | 1.93 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 38.05 | 22.42 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 56.41 | 39.72 | 1.564 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 35.46 | 20.7 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 56.72 | 43.82 | 1.094 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 55.18 | 38.88 | 1.574 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 57.53 | 44.48 | 1.115 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 35.29 | 20.53 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 54.84 | 38.88 | 1.527 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 56.98 | 43.78 | 1.14 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 35.29 | 20.53 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 54.96 | 38.75 | 1.586 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.97 | 20.54 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 56.98 | 43.78 | 1.087 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 57.13 | 44.1 | 1.117 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 57.34 | 40.29 | 1.613 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 35.13 | 20.53 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 57.15 | 43.94 | 1.09 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 35.47 | 20.7 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 54.78 | 38.41 | 1.515 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 35.48 | 20.88 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 55.14 | 38.77 | 1.552 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 57.01 | 43.97 | 1.117 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 35.32 | 20.71 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 57.46 | 44.1 | 1.145 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 55.31 | 38.77 | 1.551 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.78 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.79 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.81 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.75 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.75 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.77 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.87 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.88 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.88 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 0.89 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 0.90 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 0.90 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 0.99 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 0.99 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 0.99 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.23 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.30 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.19 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.19 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.18 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.16 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.16 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.23 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.29 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.27 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.25 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.23 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.23 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.21 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.19 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.19 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.18 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.22 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.22 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.20 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.30 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.15 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.13 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.29 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.57 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.46 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.24 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.14 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.05 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.01 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.91 | powersave |  |
| presented | 4 | C | 1 | True |  | 1.04 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.61 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.21 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.20 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.21 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.44 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.20 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.10 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.34 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.14 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.14 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.25 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.36 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.26 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.24 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.17 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.34 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.11 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.26 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.46 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.23 | powersave |  |
