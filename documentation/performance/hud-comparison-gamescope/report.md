# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.245 | -0.0889 | [-0.1107, -0.0618] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.297 | -0.1331 | [-0.135, -0.1288] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.1982 | -0.1104 | [-0.1499, -0.07818] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.03367 | [-0.0421, -0.02664] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.1178 | [-0.1274, -0.1131] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.6264 | [0.5995, 0.67] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 2.51e+07 | [2.477e+07, 2.819e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 25 | [5, 45] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.9005, C 0.8155
- M2 (median frame time (ms)): B 0.723, C 0.6325
- M3 (p99 frame time (ms)): B 1.14, C 1.022
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 57.43, C 55.69
- M6 (main-thread CPU ms per second): B 44.38, C 39.39
- M7 (median input latency (ms)): B 1.161, C 1.788
- M8 (peak RSS (bytes)): B 2.231e+08, C 2.482e+08
- M9 (startup (ms)): B 780, C 805

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.04222610847492218,
      "maxMs": 0.581
    },
    "layout": {
      "p95MeanMs": 0.036768974960876374,
      "maxMs": 0.541
    },
    "mount": {
      "p95MeanMs": 0.03382821243005595,
      "maxMs": 0.146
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
      "estimate": 0.7882172619946705,
      "interval": [
        0.7448615515704301,
        0.8230163473422267
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.7083169884284066,
      "interval": [
        0.7002694005737244,
        0.7169767433929293
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 0.8986028026903212,
      "interval": [
        0.7650641217696625,
        0.9476912683216028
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
      "estimate": 0.455868426695471,
      "interval": [
        0.4464801739850266,
        0.46830600172482645
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.6431651505266139,
      "interval": [
        0.6319641996184218,
        0.6593953860943078
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 54217728.0,
      "interval": [
        50401280.0,
        57276416.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 59.99999999949071,
      "interval": [
        30.000000000655064,
        79.99999999992747
      ],
      "scale": "difference"
    }
  },
  "M12": {
    "A-official": {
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
        "sha256": "7231e13d09dd586746b1b68bc945da4c76d59bd799a619f9e7d9cf92c098e624"
      }
    },
    "B-official": {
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
        "sha256": "a2af19e21be4a2cdf2943017e5b2b98fdb6af17a8deea4b16278fdfb5923b1b1"
      }
    },
    "C-extension": {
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
        "sha256": "ab0c12270a9db1a0a574b3d142f0a9cc5439c2ac1a7793909d851b67a256b521"
      },
      "library": {
        "bytes": 71870832,
        "sha256": "acf8e16cc1d86e9b3f15b8666d0c8cc9a832328aed5f53bc0b376909ac2624c2"
      }
    },
    "A": {
      "arm": "A",
      "editor": {
        "sha256": "9579b6ca68b15324e915a795f177e612ad60b8dc1b8febc810a1df9e58f28955"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "215e0adbff3eac31890707ecd8bdcb4c63c1db54cf78e2d6aca9628be4db7c8a"
      },
      "binary": {
        "bytes": 135585560,
        "sha256": "215e0adbff3eac31890707ecd8bdcb4c63c1db54cf78e2d6aca9628be4db7c8a"
      },
      "pck": {
        "bytes": 35032,
        "sha256": "44f33409049991d6917d30357aeb80f5a99f8546a073ce64fe8b82ed31554196"
      }
    },
    "B": {
      "arm": "B",
      "editor": {
        "sha256": "9579b6ca68b15324e915a795f177e612ad60b8dc1b8febc810a1df9e58f28955"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "215e0adbff3eac31890707ecd8bdcb4c63c1db54cf78e2d6aca9628be4db7c8a"
      },
      "binary": {
        "bytes": 135585560,
        "sha256": "215e0adbff3eac31890707ecd8bdcb4c63c1db54cf78e2d6aca9628be4db7c8a"
      },
      "pck": {
        "bytes": 35032,
        "sha256": "a5b395541dbaea2d160af342c63a1c45910d92ce1a05f92c0a15c2a71a48d6fe"
      }
    },
    "C": {
      "arm": "C",
      "editor": {
        "sha256": "9579b6ca68b15324e915a795f177e612ad60b8dc1b8febc810a1df9e58f28955"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "215e0adbff3eac31890707ecd8bdcb4c63c1db54cf78e2d6aca9628be4db7c8a"
      },
      "binary": {
        "bytes": 135585560,
        "sha256": "215e0adbff3eac31890707ecd8bdcb4c63c1db54cf78e2d6aca9628be4db7c8a"
      },
      "pck": {
        "bytes": 1009448,
        "sha256": "32f827305bcf9ea19aecfbe92e9d78373b57a605d9b8d6206a8f1847e46251c2"
      }
    },
    "check": {
      "arm": "check",
      "editor": {
        "sha256": "cd4cca7f1f1b5876b71141c2f7dbeefb21441111605c36d19ed7c456cf7de856"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "9e10669e89ebf84a5be2e22e8082eeb0a3e7bdc62c51061651f4403e8c252032"
      },
      "binary": {
        "bytes": 135519832,
        "sha256": "9e10669e89ebf84a5be2e22e8082eeb0a3e7bdc62c51061651f4403e8c252032"
      },
      "pck": {
        "bytes": 35032,
        "sha256": "79069f5425cb845c130495dce43edb55388b2065180052b269ebb22f4b2ede31"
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
    "M1": 0.8640274477312464,
    "M4": 0.0,
    "M7": 1.996,
    "M8": 61683712.0,
    "M9": 100.00000000036397,
    "M10.commit": 0.04832989260765301,
    "M10.layout": 0.041889245125638616,
    "M10.mount": 0.040349311854863935,
    "M13": -49.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.388 | 0.312 | 0.477 |  |  |  |  | 1.94e+08 | 750 | 6 |
| unlimited | 0 | B | 0.9 | 0.72 | 1.14 |  |  |  |  | 2.232e+08 | 780 | 159 |
| unlimited | 0 | C | 0.806 | 0.631 | 0.993 |  |  |  |  | 2.483e+08 | 790 | 110 |
| unlimited | 1 | A | 0.377 | 0.32 | 0.416 |  |  |  |  | 1.942e+08 | 720 | 6 |
| unlimited | 1 | C | 0.816 | 0.63 | 1.006 |  |  |  |  | 2.474e+08 | 830 | 110 |
| unlimited | 1 | B | 0.899 | 0.721 | 1.141 |  |  |  |  | 2.254e+08 | 770 | 159 |
| unlimited | 2 | B | 0.888 | 0.724 | 1.133 |  |  |  |  | 2.231e+08 | 800 | 159 |
| unlimited | 2 | A | 0.364 | 0.307 | 0.407 |  |  |  |  | 1.925e+08 | 750 | 6 |
| unlimited | 2 | C | 0.814 | 0.633 | 1.014 |  |  |  |  | 2.481e+08 | 810 | 110 |
| unlimited | 3 | B | 0.901 | 0.724 | 1.135 |  |  |  |  | 2.232e+08 | 780 | 159 |
| unlimited | 3 | C | 0.847 | 0.637 | 1.04 |  |  |  |  | 2.48e+08 | 780 | 110 |
| unlimited | 3 | A | 0.37 | 0.311 | 0.405 |  |  |  |  | 1.949e+08 | 790 | 6 |
| unlimited | 4 | C | 0.813 | 0.633 | 0.995 |  |  |  |  | 2.565e+08 | 830 | 110 |
| unlimited | 4 | A | 0.367 | 0.312 | 0.402 |  |  |  |  | 1.923e+08 | 800 | 6 |
| unlimited | 4 | B | 0.93 | 0.725 | 1.209 |  |  |  |  | 2.234e+08 | 780 | 159 |
| unlimited | 5 | C | 0.903 | 0.639 | 1.138 |  |  |  |  | 2.477e+08 | 820 | 110 |
| unlimited | 5 | B | 0.903 | 0.719 | 1.146 |  |  |  |  | 2.23e+08 | 790 | 159 |
| unlimited | 5 | A | 0.372 | 0.315 | 0.413 |  |  |  |  | 2.02e+08 | 760 | 6 |
| unlimited | 6 | C | 0.836 | 0.636 | 1.045 |  |  |  |  | 2.479e+08 | 810 | 110 |
| unlimited | 6 | B | 0.923 | 0.724 | 1.193 |  |  |  |  | 2.23e+08 | 760 | 159 |
| unlimited | 6 | A | 0.401 | 0.314 | 0.471 |  |  |  |  | 1.975e+08 | 730 | 6 |
| unlimited | 7 | C | 0.876 | 0.635 | 1.088 |  |  |  |  | 2.483e+08 | 840 | 110 |
| unlimited | 7 | A | 0.458 | 0.315 | 0.741 |  |  |  |  | 2.021e+08 | 750 | 6 |
| unlimited | 7 | B | 0.918 | 0.724 | 1.194 |  |  |  |  | 2.233e+08 | 780 | 159 |
| unlimited | 8 | B | 0.893 | 0.722 | 1.124 |  |  |  |  | 2.229e+08 | 800 | 159 |
| unlimited | 8 | C | 0.815 | 0.631 | 1.055 |  |  |  |  | 2.48e+08 | 800 | 110 |
| unlimited | 8 | A | 0.373 | 0.315 | 0.413 |  |  |  |  | 1.927e+08 | 710 | 6 |
| unlimited | 9 | B | 0.888 | 0.723 | 1.125 |  |  |  |  | 2.227e+08 | 770 | 159 |
| unlimited | 9 | A | 0.361 | 0.308 | 0.395 |  |  |  |  | 1.945e+08 | 730 | 6 |
| unlimited | 9 | C | 0.815 | 0.63 | 1.019 |  |  |  |  | 2.537e+08 | 800 | 110 |
| unlimited | 10 | A | 0.366 | 0.309 | 0.414 |  |  |  |  | 1.944e+08 | 760 | 6 |
| unlimited | 10 | C | 0.793 | 0.629 | 0.979 |  |  |  |  | 2.483e+08 | 790 | 110 |
| unlimited | 10 | B | 0.91 | 0.72 | 1.204 |  |  |  |  | 2.229e+08 | 770 | 159 |
| unlimited | 11 | A | 0.354 | 0.304 | 0.383 |  |  |  |  | 1.922e+08 | 740 | 6 |
| unlimited | 11 | B | 0.883 | 0.723 | 1.126 |  |  |  |  | 2.231e+08 | 790 | 159 |
| unlimited | 11 | C | 0.821 | 0.632 | 1.026 |  |  |  |  | 2.502e+08 | 770 | 110 |
| presented | 0 | A |  |  |  | 0 | 35.48 | 20.71 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 57.15 | 44.11 | 1.135 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 55.47 | 39.27 | 1.805 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 35.64 | 20.88 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 55.66 | 39.28 | 1.761 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 57.98 | 44.61 | 1.175 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 57.18 | 44.3 | 1.139 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.49 | 20.71 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 55.69 | 39.39 | 1.74 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 57.19 | 43.98 | 1.115 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 55.69 | 39.39 | 1.771 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 35.09 | 20.72 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 55.69 | 39.22 | 1.782 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.96 | 20.36 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 56.98 | 43.94 | 1.147 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 56.34 | 39.79 | 1.875 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 59.87 | 45.99 | 1.249 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 37.43 | 22.06 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 60.45 | 42.92 | 2.117 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 63.53 | 48.65 | 1.352 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 35.5 | 20.72 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 56.03 | 39.9 | 1.817 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.99 | 20.55 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 58 | 44.46 | 1.2 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 57.53 | 44.65 | 1.212 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 56.2 | 39.9 | 1.794 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 35.42 | 20.72 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 57.3 | 44.27 | 1.136 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 35.29 | 20.87 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 55.63 | 39.42 | 1.806 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 35.34 | 20.73 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 55.47 | 39.27 | 1.747 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 57.33 | 44.12 | 1.192 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 35.48 | 20.88 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 57.81 | 44.61 | 1.137 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 55.49 | 39.28 | 1.756 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.35 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.35 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.40 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.45 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.57 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.61 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.61 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.64 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.67 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 0.78 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 0.79 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 0.81 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 0.81 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 0.83 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 0.84 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 0.93 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 0.93 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 0.94 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 0.94 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 0.95 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 0.95 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 0.95 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.20 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.18 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.33 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.30 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.30 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.28 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.25 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.25 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.23 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.21 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.28 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.34 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.34 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.39 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.32 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.23 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.34 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.15 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.09 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.21 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.13 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.04 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.12 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.20 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.10 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.21 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.28 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.30 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.80 | powersave |  |
| presented | 6 | C | 1 | True |  | 1.01 | powersave |  |
| presented | 6 | B | 1 | True |  | 1.08 | powersave |  |
| presented | 6 | A | 1 | True |  | 1.60 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.66 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.27 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.26 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.26 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.16 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.24 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.08 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.06 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.28 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.17 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.32 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.14 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.13 | powersave |  |
