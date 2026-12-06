# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.249 | -0.06642 | [-0.07679, -0.05435] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2963 | -0.1351 | [-0.1397, -0.1301] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.2017 | 0.1043 | [0.09563, 0.1127] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | 0.03502 | [0.02148, 0.04143] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.1072 | [-0.1211, -0.09891] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.4689 | [0.434, 0.4965] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 3.436e+07 | [3.343e+07, 3.578e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | -30 | [-50, -10] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.884, C 0.8275
- M2 (median frame time (ms)): B 0.725, C 0.635
- M3 (p99 frame time (ms)): B 1.119, C 1.24
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 57.05, C 59.15
- M6 (main-thread CPU ms per second): B 43.89, C 39.55
- M7 (median input latency (ms)): B 1.116, C 1.577
- M8 (peak RSS (bytes)): B 2.236e+08, C 2.581e+08
- M9 (startup (ms)): B 700, C 680

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.03754659863945578,
      "maxMs": 0.311
    },
    "layout": {
      "p95MeanMs": 0.03314173101673101,
      "maxMs": 0.294
    },
    "mount": {
      "p95MeanMs": 0.04162033462033462,
      "maxMs": 0.337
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
      "estimate": 0.82520215572441,
      "interval": [
        0.8162850572714483,
        0.8385092296488403
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.7171781594622486,
      "interval": [
        0.7098243855856887,
        0.7235252159191172
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 1.1330428384431959,
      "interval": [
        1.1080601297299966,
        1.142335139953083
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
      "estimate": 0.5139885007300466,
      "interval": [
        0.5060966933973317,
        0.5308855633557923
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.6473841176604458,
      "interval": [
        0.6407729672022737,
        0.6657306533654124
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 63725568.0,
      "interval": [
        62644224.0,
        64800768.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 20.000000018626793,
      "interval": [
        4.999999990104982,
        40.000000008149016
      ],
      "scale": "difference"
    }
  },
  "M12": {
    "A": {
      "arm": "A",
      "editor": {
        "sha256": "900a6f9e28faa81e89dd5ef25d54438ca9ddffb5efa5a96d4f6e0eaf31fbc78d"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "3e61c090bde35b3aba7f1ac25d0908b924dc01029b36e51275b8e2dffffdf84e"
      },
      "binary": {
        "bytes": 135659064,
        "sha256": "3e61c090bde35b3aba7f1ac25d0908b924dc01029b36e51275b8e2dffffdf84e"
      },
      "pck": {
        "bytes": 34952,
        "sha256": "c66de001f14c71a7ce959d9a88e947feafb995be69dc872865ea1dca20fe7817"
      }
    },
    "B": {
      "arm": "B",
      "editor": {
        "sha256": "900a6f9e28faa81e89dd5ef25d54438ca9ddffb5efa5a96d4f6e0eaf31fbc78d"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "3e61c090bde35b3aba7f1ac25d0908b924dc01029b36e51275b8e2dffffdf84e"
      },
      "binary": {
        "bytes": 135659064,
        "sha256": "3e61c090bde35b3aba7f1ac25d0908b924dc01029b36e51275b8e2dffffdf84e"
      },
      "pck": {
        "bytes": 34952,
        "sha256": "3711c2dec8ac91e27a56dceb5c0e964c456cf80b0ad6f701eb60784b16bb98e0"
      }
    },
    "C": {
      "arm": "C",
      "editor": {
        "sha256": "900a6f9e28faa81e89dd5ef25d54438ca9ddffb5efa5a96d4f6e0eaf31fbc78d"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "3e61c090bde35b3aba7f1ac25d0908b924dc01029b36e51275b8e2dffffdf84e"
      },
      "binary": {
        "bytes": 135659064,
        "sha256": "3e61c090bde35b3aba7f1ac25d0908b924dc01029b36e51275b8e2dffffdf84e"
      },
      "pck": {
        "bytes": 1009112,
        "sha256": "317cdf02f550a727c6f9b0207b8ca91c23c69ad5b68dc1797455f197adf2697a"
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
        "sha256": "900a6f9e28faa81e89dd5ef25d54438ca9ddffb5efa5a96d4f6e0eaf31fbc78d"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "3e61c090bde35b3aba7f1ac25d0908b924dc01029b36e51275b8e2dffffdf84e"
      },
      "binary": {
        "bytes": 135659064,
        "sha256": "3e61c090bde35b3aba7f1ac25d0908b924dc01029b36e51275b8e2dffffdf84e"
      },
      "pck": {
        "bytes": 34952,
        "sha256": "2c0a7ecec8e577afb91c5e28d03b95c62a307161bdea50ba9a8ece807a6fbd5f"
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
    "M1": 0.8575782550201743,
    "M4": 0.0,
    "M7": 1.653,
    "M8": 66844672.0,
    "M9": 60.00000001222355,
    "M10.commit": 0.03957234342012667,
    "M10.layout": 0.035164578935022284,
    "M10.mount": 0.04268233638282899,
    "M13": -49.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.361 | 0.311 | 0.398 |  |  |  |  | 1.939e+08 | 660 | 6 |
| unlimited | 0 | B | 0.884 | 0.726 | 1.128 |  |  |  |  | 2.225e+08 | 710 | 159 |
| unlimited | 0 | C | 0.814 | 0.636 | 1.242 |  |  |  |  | 2.582e+08 | 670 | 110 |
| unlimited | 1 | A | 0.359 | 0.31 | 0.398 |  |  |  |  | 1.948e+08 | 630 | 6 |
| unlimited | 1 | C | 0.828 | 0.637 | 1.251 |  |  |  |  | 2.58e+08 | 680 | 110 |
| unlimited | 1 | B | 0.889 | 0.728 | 1.121 |  |  |  |  | 2.262e+08 | 830 | 159 |
| unlimited | 2 | B | 0.868 | 0.721 | 1.107 |  |  |  |  | 2.242e+08 | 690 | 159 |
| unlimited | 2 | A | 0.362 | 0.31 | 0.4 |  |  |  |  | 1.936e+08 | 670 | 6 |
| unlimited | 2 | C | 0.832 | 0.638 | 1.25 |  |  |  |  | 2.576e+08 | 680 | 110 |
| unlimited | 3 | B | 0.896 | 0.725 | 1.139 |  |  |  |  | 2.238e+08 | 730 | 159 |
| unlimited | 3 | C | 0.827 | 0.63 | 1.23 |  |  |  |  | 2.582e+08 | 670 | 110 |
| unlimited | 3 | A | 0.362 | 0.312 | 0.402 |  |  |  |  | 1.944e+08 | 660 | 6 |
| unlimited | 4 | C | 0.835 | 0.635 | 1.235 |  |  |  |  | 2.583e+08 | 700 | 110 |
| unlimited | 4 | A | 0.371 | 0.316 | 0.412 |  |  |  |  | 1.93e+08 | 670 | 6 |
| unlimited | 4 | B | 0.881 | 0.728 | 1.113 |  |  |  |  | 2.226e+08 | 700 | 159 |
| unlimited | 5 | C | 0.826 | 0.635 | 1.246 |  |  |  |  | 2.566e+08 | 700 | 110 |
| unlimited | 5 | B | 0.893 | 0.728 | 1.123 |  |  |  |  | 2.227e+08 | 690 | 159 |
| unlimited | 5 | A | 0.36 | 0.308 | 0.403 |  |  |  |  | 1.94e+08 | 630 | 6 |
| unlimited | 6 | C | 0.853 | 0.637 | 1.239 |  |  |  |  | 2.582e+08 | 720 | 110 |
| unlimited | 6 | B | 0.884 | 0.723 | 1.116 |  |  |  |  | 2.224e+08 | 760 | 159 |
| unlimited | 6 | A | 0.356 | 0.305 | 0.39 |  |  |  |  | 1.956e+08 | 690 | 6 |
| unlimited | 7 | C | 0.83 | 0.634 | 1.235 |  |  |  |  | 2.567e+08 | 700 | 110 |
| unlimited | 7 | A | 0.361 | 0.308 | 0.4 |  |  |  |  | 1.92e+08 | 660 | 6 |
| unlimited | 7 | B | 0.877 | 0.72 | 1.1 |  |  |  |  | 2.227e+08 | 710 | 159 |
| unlimited | 8 | B | 0.884 | 0.725 | 1.123 |  |  |  |  | 2.237e+08 | 690 | 159 |
| unlimited | 8 | C | 0.815 | 0.627 | 1.23 |  |  |  |  | 2.644e+08 | 670 | 110 |
| unlimited | 8 | A | 0.36 | 0.308 | 0.392 |  |  |  |  | 1.96e+08 | 650 | 6 |
| unlimited | 9 | B | 0.881 | 0.722 | 1.112 |  |  |  |  | 2.234e+08 | 700 | 159 |
| unlimited | 9 | A | 0.365 | 0.311 | 0.399 |  |  |  |  | 1.936e+08 | 660 | 6 |
| unlimited | 9 | C | 0.825 | 0.631 | 1.25 |  |  |  |  | 2.579e+08 | 660 | 110 |
| unlimited | 10 | A | 0.36 | 0.308 | 0.399 |  |  |  |  | 1.94e+08 | 750 | 6 |
| unlimited | 10 | C | 0.835 | 0.631 | 1.236 |  |  |  |  | 2.568e+08 | 660 | 110 |
| unlimited | 10 | B | 0.888 | 0.725 | 1.124 |  |  |  |  | 2.242e+08 | 700 | 159 |
| unlimited | 11 | A | 0.367 | 0.307 | 0.452 |  |  |  |  | 2.004e+08 | 650 | 6 |
| unlimited | 11 | B | 0.886 | 0.733 | 1.112 |  |  |  |  | 2.241e+08 | 700 | 159 |
| unlimited | 11 | C | 0.823 | 0.635 | 1.244 |  |  |  |  | 2.582e+08 | 680 | 110 |
| presented | 0 | A |  |  |  | 0 | 35.8 | 20.87 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 57.05 | 44.14 | 1.128 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 59.07 | 39.55 | 1.578 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 35.25 | 20.55 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 58.92 | 39.56 | 1.537 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 56.74 | 43.49 | 1.087 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 56.68 | 43.47 | 1.125 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.29 | 20.53 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 58.9 | 39.21 | 1.547 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 56.57 | 43.66 | 1.079 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 58.9 | 39.38 | 1.57 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 35.83 | 20.89 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 61.09 | 40.72 | 1.65 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.98 | 20.54 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 57.05 | 43.8 | 1.115 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 59.07 | 39.55 | 1.61 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 57.31 | 43.94 | 1.08 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 35.29 | 20.7 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 61.62 | 41.42 | 1.656 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 61.66 | 47.92 | 1.318 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 35.62 | 20.87 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 59.3 | 39.59 | 1.613 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 35.48 | 20.71 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 56.89 | 43.82 | 1.116 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 57.31 | 44.28 | 1.126 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 59.24 | 39.38 | 1.559 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 35.63 | 20.87 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 58.51 | 44.97 | 1.119 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.97 | 20.54 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 59.27 | 39.4 | 1.571 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 35.49 | 20.71 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 59.41 | 39.55 | 1.576 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 56.91 | 43.83 | 1.109 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 35.49 | 20.71 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 57.05 | 44.14 | 1.087 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 58.56 | 39.21 | 1.586 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 1.22 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 1.22 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 1.28 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.26 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.48 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.44 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.44 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.56 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 1.52 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.48 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.52 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.56 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.56 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.59 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.54 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.54 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.50 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.46 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.42 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.47 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.47 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.51 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.47 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.47 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.43 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.40 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.37 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.34 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.31 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.31 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.44 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.44 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.41 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.38 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.35 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.40 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.26 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.20 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.33 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.24 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.11 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.08 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.25 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.14 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.17 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.44 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.14 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.26 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.43 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.65 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.27 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.38 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.29 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.39 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.41 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.70 | powersave |  |
| presented | 6 | A | 1 | True |  | 1.42 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.92 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.38 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.16 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.26 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.22 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.09 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.40 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.33 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.11 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.07 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.24 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.26 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.14 | powersave |  |
