# HUD comparison report

## Comparisons

| Comparison | Measure | Name | Scale | Estimate | 95% interval | Slots | Medians |
|---|---|---|---|---|---|---|---|
| C − B | M1 | p95 frame time (ms) | log ratio | -0.4173 | [-0.4544, -0.4054] | 12 | C 0.8845, B 1.337 |
| C − B | M2 | median frame time (ms) | log ratio | -1.003 | [-1.009, -0.9993] | 12 | C 0.409, B 1.113 |
| C − B | M3 | p99 frame time (ms) | log ratio | -0.07092 | [-0.09211, -0.02458] | 12 | C 3.058, B 3.272 |
| C − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, B 0 |
| C − B | M5 | process CPU ms per second | log ratio | -0.431 | [-0.4423, -0.4176] | 12 | C 54.3, B 83.57 |
| C − B | M6 | main-thread CPU ms per second | log ratio | -0.832 | [-0.8426, -0.8085] | 12 | C 31.07, B 71.25 |
| C − B | M7 | median input latency (ms) | difference | 0.1235 | [0.04425, 0.212] | 12 | C 2.644, B 2.534 |
| C − B | M8 | peak RSS (bytes) | difference | 6.919e+07 | [6.844e+07, 6.969e+07] | 12 | C 3.791e+08, B 3.103e+08 |
| C − B | M9 | startup (ms) | difference | 100 | [70, 130] | 12 | C 1030, B 920 |
| C − B | M13 | median draw calls per frame | difference | -141 | [-141, -141] | 12 | C 18, B 159 |
| C − A | M1 | p95 frame time (ms) | log ratio | 0.8742 | [0.87, 0.8811] | 12 | C 0.8845, A 0.3695 |
| C − A | M2 | median frame time (ms) | log ratio | 0.2552 | [0.2501, 0.2587] | 12 | C 0.409, A 0.3165 |
| C − A | M3 | p99 frame time (ms) | log ratio | 1.366 | [1.337, 1.4] | 12 | C 3.058, A 0.7935 |
| C − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, A 0 |
| C − A | M5 | process CPU ms per second | log ratio | 0.4281 | [0.4192, 0.4421] | 12 | C 54.3, A 35.63 |
| C − A | M6 | main-thread CPU ms per second | log ratio | 0.3882 | [0.3718, 0.4058] | 12 | C 31.07, A 21.23 |
| C − A | M8 | peak RSS (bytes) | difference | 1.723e+08 | [1.713e+08, 1.731e+08] | 12 | C 3.791e+08, A 2.066e+08 |
| C − A | M9 | startup (ms) | difference | 405 | [370, 440] | 12 | C 1030, A 630 |
| C − A | M13 | median draw calls per frame | difference | 12 | [12, 12] | 12 | C 18, A 6 |
| B − A | M1 | p95 frame time (ms) | log ratio | 1.29 | [1.28, 1.335] | 12 | B 1.337, A 0.3695 |
| B − A | M2 | median frame time (ms) | log ratio | 1.258 | [1.253, 1.264] | 12 | B 1.113, A 0.3165 |
| B − A | M3 | p99 frame time (ms) | log ratio | 1.42 | [1.409, 1.432] | 12 | B 3.272, A 0.7935 |
| B − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | B 0, A 0 |
| B − A | M5 | process CPU ms per second | log ratio | 0.8557 | [0.8498, 0.8732] | 12 | B 83.57, A 35.63 |
| B − A | M6 | main-thread CPU ms per second | log ratio | 1.211 | [1.204, 1.227] | 12 | B 71.25, A 21.23 |
| B − A | M8 | peak RSS (bytes) | difference | 1.033e+08 | [1.028e+08, 1.038e+08] | 12 | B 3.103e+08, A 2.066e+08 |
| B − A | M9 | startup (ms) | difference | 305 | [280, 335] | 12 | B 920, A 630 |
| B − A | M13 | median draw calls per frame | difference | 153 | [153, 153] | 12 | B 159, A 6 |

A minus comparison subtracts the second pair's value from the first's in each slot.

## Descriptive measures

```json
{
  "M12": {
    "A": {
      "arm": "A",
      "editor": {
        "sha256": "282e94c68452b889e85f8ce42bc08ddc3bab8fce0633c567ddd4856c02e1942a"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "binary": {
        "bytes": 75827976,
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "pck": {
        "bytes": 40280,
        "sha256": "2a5e158e0ffe83fff4d2c028edfe849df448962dc96076414daf69cd51270e5e"
      }
    },
    "B": {
      "arm": "B",
      "editor": {
        "sha256": "282e94c68452b889e85f8ce42bc08ddc3bab8fce0633c567ddd4856c02e1942a"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "binary": {
        "bytes": 75827976,
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "pck": {
        "bytes": 40280,
        "sha256": "792d0739a32d146d83e15958bdbb5d025ade09b18162fc8e255e641b4e994de1"
      }
    },
    "C": {
      "arm": "C",
      "editor": {
        "sha256": "282e94c68452b889e85f8ce42bc08ddc3bab8fce0633c567ddd4856c02e1942a"
      },
      "template": {
        "file": "official_template_release.x86_64",
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "binary": {
        "bytes": 75827976,
        "sha256": "b82e14a8372e07ac58abf333459175bbe2c156e2c66258390dcc7adb4900a535"
      },
      "pck": {
        "bytes": 965536,
        "sha256": "03fe7fb1b7615b1b34c2e06b096213195df21f59829923e5cb49065b8c089e8d"
      },
      "library": {
        "bytes": 64915536,
        "sha256": "e9c6d42744495889989a0c7e7086f787a32ba530b21724160d3b1aa3219660d8"
      }
    }
  }
}
```

## Budgets

```json
{
  "level": 0.9875,
  "slotsPerCheck": 4,
  "budgets": {
    "M3": 1.435700780516976,
    "M8": 173758464.0
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.37 | 0.317 | 0.794 |  |  |  |  | 2.068e+08 | 620 | 6 |
| unlimited | 0 | B | 1.331 | 1.109 | 3.263 |  |  |  |  | 3.102e+08 | 970 | 159 |
| unlimited | 0 | C | 0.885 | 0.409 | 3 |  |  |  |  | 3.794e+08 | 1090 | 18 |
| unlimited | 1 | B | 1.321 | 1.11 | 3.274 |  |  |  |  | 3.096e+08 | 920 | 159 |
| unlimited | 1 | A | 0.365 | 0.315 | 0.786 |  |  |  |  | 2.07e+08 | 640 | 6 |
| unlimited | 1 | C | 0.88 | 0.409 | 3.016 |  |  |  |  | 3.792e+08 | 1060 | 18 |
| unlimited | 2 | C | 0.877 | 0.408 | 3.022 |  |  |  |  | 3.791e+08 | 1010 | 18 |
| unlimited | 2 | B | 1.36 | 1.112 | 3.261 |  |  |  |  | 3.104e+08 | 940 | 159 |
| unlimited | 2 | A | 0.363 | 0.313 | 0.785 |  |  |  |  | 2.082e+08 | 620 | 6 |
| unlimited | 3 | C | 0.911 | 0.409 | 3.334 |  |  |  |  | 3.799e+08 | 1050 | 18 |
| unlimited | 3 | A | 0.368 | 0.315 | 0.776 |  |  |  |  | 2.081e+08 | 620 | 6 |
| unlimited | 3 | B | 1.338 | 1.113 | 3.226 |  |  |  |  | 3.103e+08 | 1000 | 159 |
| unlimited | 4 | A | 0.37 | 0.319 | 0.794 |  |  |  |  | 2.075e+08 | 650 | 6 |
| unlimited | 4 | B | 1.331 | 1.113 | 3.286 |  |  |  |  | 3.105e+08 | 970 | 159 |
| unlimited | 4 | C | 0.887 | 0.412 | 3.305 |  |  |  |  | 3.807e+08 | 1000 | 18 |
| unlimited | 5 | B | 1.336 | 1.115 | 3.264 |  |  |  |  | 3.106e+08 | 920 | 159 |
| unlimited | 5 | A | 0.373 | 0.318 | 0.792 |  |  |  |  | 2.065e+08 | 650 | 6 |
| unlimited | 5 | C | 0.889 | 0.407 | 3.129 |  |  |  |  | 3.787e+08 | 1010 | 18 |
| unlimited | 6 | C | 0.884 | 0.409 | 3.316 |  |  |  |  | 3.785e+08 | 1000 | 18 |
| unlimited | 6 | B | 1.315 | 1.113 | 3.303 |  |  |  |  | 3.098e+08 | 910 | 159 |
| unlimited | 6 | A | 0.371 | 0.32 | 0.828 |  |  |  |  | 2.065e+08 | 620 | 6 |
| unlimited | 7 | C | 0.876 | 0.403 | 3.019 |  |  |  |  | 3.678e+08 | 990 | 18 |
| unlimited | 7 | A | 0.37 | 0.316 | 0.792 |  |  |  |  | 2.063e+08 | 640 | 6 |
| unlimited | 7 | B | 1.343 | 1.115 | 3.24 |  |  |  |  | 3.105e+08 | 920 | 159 |
| unlimited | 8 | A | 0.369 | 0.318 | 0.804 |  |  |  |  | 2.062e+08 | 630 | 6 |
| unlimited | 8 | B | 1.421 | 1.115 | 3.27 |  |  |  |  | 3.099e+08 | 920 | 159 |
| unlimited | 8 | C | 0.888 | 0.41 | 3.02 |  |  |  |  | 3.799e+08 | 1070 | 18 |
| unlimited | 9 | B | 1.351 | 1.111 | 3.323 |  |  |  |  | 3.1e+08 | 900 | 159 |
| unlimited | 9 | A | 0.369 | 0.315 | 0.796 |  |  |  |  | 2.066e+08 | 630 | 6 |
| unlimited | 9 | C | 0.882 | 0.407 | 3.093 |  |  |  |  | 3.79e+08 | 1060 | 18 |
| unlimited | 10 | C | 0.883 | 0.409 | 2.987 |  |  |  |  | 3.791e+08 | 990 | 18 |
| unlimited | 10 | B | 1.331 | 1.122 | 3.328 |  |  |  |  | 3.097e+08 | 910 | 159 |
| unlimited | 10 | A | 0.368 | 0.317 | 0.793 |  |  |  |  | 2.065e+08 | 630 | 6 |
| unlimited | 11 | C | 0.886 | 0.407 | 3.301 |  |  |  |  | 3.803e+08 | 1120 | 18 |
| unlimited | 11 | A | 0.37 | 0.315 | 0.803 |  |  |  |  | 2.06e+08 | 620 | 6 |
| unlimited | 11 | B | 1.532 | 1.121 | 3.852 |  |  |  |  | 3.104e+08 | 970 | 159 |
| presented | 0 | A |  |  |  | 0 | 34.97 | 20.88 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 84.62 | 72.08 | 2.65 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 54.12 | 30.9 | 2.599 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 83.41 | 71.18 | 2.434 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 35.46 | 21.37 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 55.29 | 32.07 | 2.756 |  |  |  |
| presented | 2 | C |  |  |  | 0 | 53.96 | 30.74 | 2.561 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 83.71 | 71.35 | 2.571 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.31 | 21.22 |  |  |  |  |
| presented | 3 | C |  |  |  | 0 | 55 | 31.93 | 2.644 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 35.63 | 21.04 |  |  |  |  |
| presented | 3 | B |  |  |  | 0 | 83.07 | 70.84 | 2.375 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 35.33 | 21.23 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 83.55 | 71.18 | 2.523 |  |  |  |
| presented | 4 | C |  |  |  | 0 | 56.37 | 32.95 | 2.744 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 83.36 | 71.33 | 2.531 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 35.97 | 21.55 |  |  |  |  |
| presented | 5 | C |  |  |  | 0 | 54.81 | 31.25 | 2.643 |  |  |  |
| presented | 6 | C |  |  |  | 0 | 53.96 | 30.74 | 2.661 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 83.58 | 71.18 | 2.537 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 35.65 | 21.22 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 53.67 | 30.59 | 2.681 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 35.79 | 21.37 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 83.56 | 71.16 | 2.427 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 35.63 | 21.04 |  |  |  |  |
| presented | 8 | B |  |  |  | 0 | 84.19 | 71.66 | 2.438 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 54.12 | 30.9 | 2.593 |  |  |  |
| presented | 9 | B |  |  |  | 0 | 83.71 | 71.35 | 2.697 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 35.66 | 21.39 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 54.29 | 31.07 | 2.758 |  |  |  |
| presented | 10 | C |  |  |  | 0 | 55.51 | 31.93 | 2.644 |  |  |  |
| presented | 10 | B |  |  |  | 0.0025 | 87.82 | 74.61 | 2.543 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 35.49 | 21.22 |  |  |  |  |
| presented | 11 | C |  |  |  | 0 | 54.3 | 31.08 | 2.522 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 35.64 | 21.39 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 83.38 | 71.18 | 2.545 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.43 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.43 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.59 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.95 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.04 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.12 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 1.10 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.09 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.08 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.08 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.07 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.14 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.20 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.20 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.25 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.37 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.31 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.29 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.24 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.30 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.28 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.26 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.23 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.22 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.18 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.18 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.15 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.13 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.11 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.42 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.36 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.33 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.30 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.28 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.28 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.39 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.11 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.11 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.09 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.59 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.33 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.28 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.23 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.33 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.26 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.15 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.13 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.14 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.10 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.14 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.37 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.29 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.56 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.36 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.09 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.11 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.35 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.25 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.22 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.20 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.26 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.16 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.10 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.46 | powersave |  |
| presented | 10 | A | 1 | True |  | 1.06 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.46 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.20 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.10 | powersave |  |
