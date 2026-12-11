# HUD comparison report

## Verdicts (C against B)

| Measure | Name | Margin | Estimate | 95% interval | p | Holm p | Verdict |
|---|---|---|---|---|---|---|---|
| M1 | p95 frame time (ms) | 0.2484 | -0.02001 | [-0.03798, -0.002212] | 0.0002441 | nan | non-inferior |
| M2 | median frame time (ms) | 0.2991 | -0.122 | [-0.1298, -0.115] | 0.0002441 | 0.001953 | non-inferior |
| M3 | p99 frame time (ms) | 0.2025 | -0.01716 | [-0.05146, 0.01601] | 0.0002441 | 0.001953 | non-inferior |
| M4 | share of long frames | 0.01 | 0 | [0, 0] | 0.0002441 | 0.001953 | non-inferior |
| M5 | process CPU ms per second | 0.09531 | -0.002552 | [-0.00583, 0.003985] | 0.0002441 | 0.001953 | non-inferior |
| M6 | main-thread CPU ms per second | 0.09531 | -0.0877 | [-0.09459, -0.07949] | 0.0002441 | 0.001953 | non-inferior |
| M7 | median input latency (ms) | 16.67 | 0.8639 | [0.828, 0.9055] | 0.0002441 | 0.001953 | non-inferior |
| M8 | peak RSS (bytes) | 6.711e+07 | 4.769e+07 | [4.471e+07, 4.896e+07] | 0.0002441 | 0.001953 | non-inferior |
| M9 | startup (ms) | 250 | 35 | [20, 50] | 0.0002441 | 0.001953 | non-inferior |

Ratio measures are compared as log ratios; the margin column is on the same scale.

## Medians by arm

- M1 (p95 frame time (ms)): B 0.8865, C 0.8675
- M2 (median frame time (ms)): B 0.717, C 0.6355
- M3 (p99 frame time (ms)): B 1.114, C 1.087
- M4 (share of long frames): B 0, C 0
- M5 (process CPU ms per second): B 56.99, C 56.92
- M6 (main-thread CPU ms per second): B 43.88, C 40.28
- M7 (median input latency (ms)): B 1.136, C 1.985
- M8 (peak RSS (bytes)): B 2.102e+08, C 2.59e+08
- M9 (startup (ms)): B 780, C 810

## Descriptive measures

```json
{
  "M10": {
    "commit": {
      "p95MeanMs": 0.04632348768872226,
      "maxMs": 0.352
    },
    "layout": {
      "p95MeanMs": 0.03989573411693181,
      "maxMs": 0.327
    },
    "mount": {
      "p95MeanMs": 0.04796071228123884,
      "maxMs": 0.208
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
      "estimate": 0.8960375068982516,
      "interval": [
        0.8747780895194652,
        0.9129355723740683
      ],
      "scale": "log ratio"
    },
    "M2": {
      "estimate": 0.747487164559395,
      "interval": [
        0.7383161489278569,
        0.7587080735120708
      ],
      "scale": "log ratio"
    },
    "M3": {
      "estimate": 1.0281512391550542,
      "interval": [
        0.9926024297723621,
        1.0628979864676524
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
      "estimate": 0.49161183623112736,
      "interval": [
        0.4864428004577994,
        0.5002708026743713
      ],
      "scale": "log ratio"
    },
    "M6": {
      "estimate": 0.6896767387286216,
      "interval": [
        0.6820457361607994,
        0.6962476332958687
      ],
      "scale": "log ratio"
    },
    "M8": {
      "estimate": 77100032.0,
      "interval": [
        75032576.0,
        78534656.0
      ],
      "scale": "difference"
    },
    "M9": {
      "estimate": 84.99999999958197,
      "interval": [
        69.99999999970896,
        99.99999999945447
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
    "M1": 0.937260864661039,
    "M4": 0.0,
    "M7": 2.1079999999999997,
    "M8": 81659904.0,
    "M9": 114.999999999782,
    "M10.commit": 0.053104539641943733,
    "M10.layout": 0.045298806479113385,
    "M10.mount": 0.05307550085251492,
    "M13": -49.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.353 | 0.3 | 0.388 |  |  |  |  | 1.83e+08 | 710 | 6 |
| unlimited | 0 | B | 0.888 | 0.716 | 1.139 |  |  |  |  | 2.101e+08 | 780 | 159 |
| unlimited | 0 | C | 0.85 | 0.629 | 1.063 |  |  |  |  | 2.569e+08 | 810 | 110 |
| unlimited | 1 | A | 0.354 | 0.303 | 0.394 |  |  |  |  | 1.81e+08 | 730 | 6 |
| unlimited | 1 | C | 0.872 | 0.635 | 1.097 |  |  |  |  | 2.569e+08 | 820 | 110 |
| unlimited | 1 | B | 0.889 | 0.731 | 1.119 |  |  |  |  | 2.1e+08 | 790 | 159 |
| unlimited | 2 | B | 0.867 | 0.711 | 1.091 |  |  |  |  | 2.101e+08 | 780 | 159 |
| unlimited | 2 | A | 0.356 | 0.304 | 0.396 |  |  |  |  | 1.806e+08 | 730 | 6 |
| unlimited | 2 | C | 0.88 | 0.638 | 1.13 |  |  |  |  | 2.569e+08 | 810 | 110 |
| unlimited | 3 | B | 0.883 | 0.722 | 1.111 |  |  |  |  | 2.102e+08 | 810 | 159 |
| unlimited | 3 | C | 0.855 | 0.646 | 1.074 |  |  |  |  | 2.59e+08 | 800 | 110 |
| unlimited | 3 | A | 0.351 | 0.297 | 0.385 |  |  |  |  | 1.804e+08 | 760 | 6 |
| unlimited | 4 | C | 0.86 | 0.631 | 1.077 |  |  |  |  | 2.59e+08 | 810 | 110 |
| unlimited | 4 | A | 0.349 | 0.297 | 0.384 |  |  |  |  | 1.81e+08 | 750 | 6 |
| unlimited | 4 | B | 0.895 | 0.718 | 1.133 |  |  |  |  | 2.166e+08 | 790 | 159 |
| unlimited | 5 | C | 0.896 | 0.64 | 1.151 |  |  |  |  | 2.59e+08 | 820 | 110 |
| unlimited | 5 | B | 0.876 | 0.716 | 1.111 |  |  |  |  | 2.101e+08 | 770 | 159 |
| unlimited | 5 | A | 0.348 | 0.296 | 0.379 |  |  |  |  | 1.83e+08 | 720 | 6 |
| unlimited | 6 | C | 0.886 | 0.641 | 1.141 |  |  |  |  | 2.569e+08 | 840 | 110 |
| unlimited | 6 | B | 0.881 | 0.718 | 1.111 |  |  |  |  | 2.163e+08 | 750 | 159 |
| unlimited | 6 | A | 0.35 | 0.297 | 0.38 |  |  |  |  | 1.851e+08 | 750 | 6 |
| unlimited | 7 | C | 0.875 | 0.634 | 1.123 |  |  |  |  | 2.654e+08 | 810 | 110 |
| unlimited | 7 | A | 0.367 | 0.303 | 0.407 |  |  |  |  | 1.808e+08 | 730 | 6 |
| unlimited | 7 | B | 0.889 | 0.716 | 1.112 |  |  |  |  | 2.103e+08 | 780 | 159 |
| unlimited | 8 | B | 0.885 | 0.722 | 1.121 |  |  |  |  | 2.101e+08 | 760 | 159 |
| unlimited | 8 | C | 0.851 | 0.632 | 1.059 |  |  |  |  | 2.592e+08 | 800 | 110 |
| unlimited | 8 | A | 0.347 | 0.297 | 0.38 |  |  |  |  | 1.807e+08 | 720 | 6 |
| unlimited | 9 | B | 0.885 | 0.716 | 1.112 |  |  |  |  | 2.106e+08 | 770 | 159 |
| unlimited | 9 | A | 0.362 | 0.304 | 0.413 |  |  |  |  | 1.806e+08 | 690 | 6 |
| unlimited | 9 | C | 0.863 | 0.637 | 1.065 |  |  |  |  | 2.59e+08 | 810 | 110 |
| unlimited | 10 | A | 0.358 | 0.305 | 0.392 |  |  |  |  | 1.808e+08 | 750 | 6 |
| unlimited | 10 | C | 0.882 | 0.636 | 1.14 |  |  |  |  | 2.59e+08 | 810 | 110 |
| unlimited | 10 | B | 0.888 | 0.719 | 1.115 |  |  |  |  | 2.163e+08 | 790 | 159 |
| unlimited | 11 | A | 0.359 | 0.302 | 0.405 |  |  |  |  | 1.85e+08 | 720 | 6 |
| unlimited | 11 | B | 0.889 | 0.7155 | 1.156 |  |  |  |  | 2.101e+08 | 780 | 159 |
| unlimited | 11 | C | 0.838 | 0.628 | 1.057 |  |  |  |  | 2.591e+08 | 830 | 110 |
| presented | 0 | A |  |  |  | 0 | 34.78 | 20.36 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 56.89 | 43.82 | 1.082 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 56.16 | 39.61 | 1.888 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 35.16 | 20.21 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 56.99 | 40.45 | 2.067 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 57.15 | 43.94 | 1.143 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 57.15 | 44.11 | 1.102 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.07 | 20.37 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 56.84 | 40.12 | 1.925 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 56.64 | 43.61 | 1.136 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 56.83 | 40.28 | 1.983 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.82 | 20.21 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 56.86 | 40.06 | 1.902 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.78 | 20.19 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 57.15 | 43.78 | 1.088 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 56.61 | 39.91 | 1.927 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 56.99 | 43.96 | 1.14 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.65 | 20.04 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 57.16 | 40.28 | 1.996 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 57.5 | 44.63 | 1.115 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.64 | 20.03 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 57.08 | 40.39 | 2.025 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.64 | 20.37 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 56.98 | 43.78 | 1.147 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 56.98 | 43.94 | 1.098 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 56.71 | 40.24 | 1.971 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.78 | 20.19 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 57.3 | 44.1 | 1.137 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.8 | 20.2 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 56.98 | 40.44 | 1.986 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 34.96 | 20.36 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 59.35 | 42.13 | 2.139 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 56.64 | 43.61 | 1.15 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.79 | 20.19 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 56.95 | 43.75 | 1.144 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 57.22 | 40.41 | 2.077 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.24 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.30 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.30 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.44 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.48 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.52 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.80 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.82 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.82 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 0.83 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 0.85 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 0.86 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 0.86 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 0.87 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 0.88 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 0.89 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 0.98 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 0.98 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 0.98 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.14 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.53 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.53 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.57 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.52 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.48 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.36 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.36 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.33 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.31 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.31 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.36 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.33 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.47 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.43 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.43 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.47 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.18 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.22 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.19 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.24 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.15 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.13 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.51 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.42 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.37 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.22 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.33 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.50 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.31 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.18 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.11 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.07 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.06 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.28 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.13 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.08 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.27 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.23 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.26 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.19 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.25 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.12 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.37 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.28 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.19 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.47 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.31 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.25 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.21 | powersave |  |
