# HUD comparison report

## Comparisons

| Comparison | Measure | Name | Scale | Estimate | 95% interval | Slots | Medians |
|---|---|---|---|---|---|---|---|
| C − B | M1 | p95 frame time (ms) | log ratio | -0.4353 | [-0.461, -0.3957] | 12 | C 0.5675, B 0.8845 |
| C − B | M2 | median frame time (ms) | log ratio | -0.5776 | [-0.5856, -0.5676] | 12 | C 0.4055, B 0.7255 |
| C − B | M3 | p99 frame time (ms) | log ratio | -0.2784 | [-0.2877, -0.2611] | 12 | C 0.8605, B 1.125 |
| C − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, B 0 |
| C − B | M5 | process CPU ms per second | log ratio | -0.3075 | [-0.3139, -0.2998] | 12 | C 41.51, B 56.35 |
| C − B | M6 | main-thread CPU ms per second | log ratio | -0.5339 | [-0.5435, -0.5251] | 12 | C 25.5, B 43.53 |
| C − B | M7 | median input latency (ms) | difference | 0.3986 | [0.379, 0.417] | 12 | C 1.47, B 1.067 |
| C − B | M8 | peak RSS (bytes) | difference | 4.309e+07 | [4.138e+07, 4.399e+07] | 12 | C 2.744e+08, B 2.311e+08 |
| C − B | M9 | startup (ms) | difference | 30 | [20, 50] | 12 | C 700, B 670 |
| C − B | M13 | median draw calls per frame | difference | -141 | [-141, -141] | 12 | C 18, B 159 |
| C − A | M1 | p95 frame time (ms) | log ratio | 0.4247 | [0.4055, 0.4648] | 12 | C 0.5675, A 0.374 |
| C − A | M2 | median frame time (ms) | log ratio | 0.2452 | [0.2365, 0.2591] | 12 | C 0.4055, A 0.318 |
| C − A | M3 | p99 frame time (ms) | log ratio | 0.7143 | [0.6468, 0.7555] | 12 | C 0.8605, A 0.409 |
| C − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, A 0 |
| C − A | M5 | process CPU ms per second | log ratio | 0.1696 | [0.1651, 0.1788] | 12 | C 41.51, A 35.05 |
| C − A | M6 | main-thread CPU ms per second | log ratio | 0.2097 | [0.2043, 0.2206] | 12 | C 25.5, A 20.71 |
| C − A | M8 | peak RSS (bytes) | difference | 6.604e+07 | [6.459e+07, 6.673e+07] | 12 | C 2.744e+08, A 2.085e+08 |
| C − A | M9 | startup (ms) | difference | 75 | [55, 90] | 12 | C 700, A 625 |
| C − A | M13 | median draw calls per frame | difference | 12 | [12, 12] | 12 | C 18, A 6 |
| B − A | M1 | p95 frame time (ms) | log ratio | 0.864 | [0.8522, 0.8777] | 12 | B 0.8845, A 0.374 |
| B − A | M2 | median frame time (ms) | log ratio | 0.8226 | [0.818, 0.8291] | 12 | B 0.7255, A 0.318 |
| B − A | M3 | p99 frame time (ms) | log ratio | 1.002 | [0.9233, 1.026] | 12 | B 1.125, A 0.409 |
| B − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | B 0, A 0 |
| B − A | M5 | process CPU ms per second | log ratio | 0.4773 | [0.4704, 0.4859] | 12 | B 56.35, A 35.05 |
| B − A | M6 | main-thread CPU ms per second | log ratio | 0.7454 | [0.7392, 0.7539] | 12 | B 43.53, A 20.71 |
| B − A | M8 | peak RSS (bytes) | difference | 2.268e+07 | [2.165e+07, 2.367e+07] | 12 | B 2.311e+08, A 2.085e+08 |
| B − A | M9 | startup (ms) | difference | 35 | [30, 50] | 12 | B 670, A 625 |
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
        "bytes": 42024,
        "sha256": "12aed56bbbb03fb788cd9e1391148fba7f6d1f637ce3230b3acfe54492ac99c8"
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
        "bytes": 42024,
        "sha256": "91c287b367184f1b4858bedba45bcf1e441011179da7feb1ae358052aad51522"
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
        "bytes": 968160,
        "sha256": "ffa295c7940b7c8160854af2a447c5246b1b8cee29ea2cff007e14cab2af52c7"
      },
      "library": {
        "bytes": 43055216,
        "sha256": "fb0655219e30700af45b614ff8b298ea718d31069f5a0f093bf87a6c69e4614e"
      }
    }
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.371 | 0.317 | 0.401 |  |  |  |  | 2.085e+08 | 640 | 6 |
| unlimited | 0 | B | 0.872 | 0.721 | 1.109 |  |  |  |  | 2.313e+08 | 670 | 159 |
| unlimited | 0 | C | 0.574 | 0.407 | 0.87 |  |  |  |  | 2.745e+08 | 690 | 18 |
| unlimited | 1 | A | 0.381 | 0.318 | 0.46 |  |  |  |  | 2.087e+08 | 620 | 6 |
| unlimited | 1 | C | 0.576 | 0.409 | 0.871 |  |  |  |  | 2.75e+08 | 730 | 18 |
| unlimited | 1 | B | 0.893 | 0.722 | 1.141 |  |  |  |  | 2.311e+08 | 650 | 159 |
| unlimited | 2 | B | 0.908 | 0.725 | 1.162 |  |  |  |  | 2.308e+08 | 660 | 159 |
| unlimited | 2 | A | 0.394 | 0.32 | 0.545 |  |  |  |  | 2.086e+08 | 620 | 6 |
| unlimited | 2 | C | 0.659 | 0.408 | 0.882 |  |  |  |  | 2.746e+08 | 700 | 18 |
| unlimited | 3 | B | 0.915 | 0.727 | 1.177 |  |  |  |  | 2.314e+08 | 690 | 159 |
| unlimited | 3 | C | 0.616 | 0.403 | 0.859 |  |  |  |  | 2.744e+08 | 730 | 18 |
| unlimited | 3 | A | 0.377 | 0.32 | 0.441 |  |  |  |  | 2.078e+08 | 620 | 6 |
| unlimited | 4 | C | 0.561 | 0.403 | 0.866 |  |  |  |  | 2.743e+08 | 690 | 18 |
| unlimited | 4 | A | 0.374 | 0.319 | 0.41 |  |  |  |  | 2.08e+08 | 620 | 6 |
| unlimited | 4 | B | 0.889 | 0.733 | 1.138 |  |  |  |  | 2.311e+08 | 660 | 159 |
| unlimited | 5 | C | 0.555 | 0.406 | 0.839 |  |  |  |  | 2.743e+08 | 710 | 18 |
| unlimited | 5 | B | 0.88 | 0.726 | 1.117 |  |  |  |  | 2.357e+08 | 670 | 159 |
| unlimited | 5 | A | 0.364 | 0.313 | 0.402 |  |  |  |  | 2.086e+08 | 610 | 6 |
| unlimited | 6 | C | 0.572 | 0.403 | 0.862 |  |  |  |  | 2.73e+08 | 690 | 18 |
| unlimited | 6 | B | 0.863 | 0.714 | 1.093 |  |  |  |  | 2.31e+08 | 680 | 159 |
| unlimited | 6 | A | 0.37 | 0.317 | 0.403 |  |  |  |  | 2.093e+08 | 640 | 6 |
| unlimited | 7 | C | 0.552 | 0.405 | 0.841 |  |  |  |  | 2.726e+08 | 680 | 18 |
| unlimited | 7 | A | 0.368 | 0.315 | 0.397 |  |  |  |  | 2.106e+08 | 640 | 6 |
| unlimited | 7 | B | 0.878 | 0.722 | 1.118 |  |  |  |  | 2.305e+08 | 670 | 159 |
| unlimited | 8 | B | 0.88 | 0.727 | 1.116 |  |  |  |  | 2.31e+08 | 660 | 159 |
| unlimited | 8 | C | 0.55 | 0.404 | 0.833 |  |  |  |  | 2.792e+08 | 700 | 18 |
| unlimited | 8 | A | 0.374 | 0.321 | 0.408 |  |  |  |  | 2.105e+08 | 630 | 6 |
| unlimited | 9 | B | 0.907 | 0.726 | 1.132 |  |  |  |  | 2.317e+08 | 680 | 159 |
| unlimited | 9 | A | 0.381 | 0.321 | 0.443 |  |  |  |  | 2.078e+08 | 640 | 6 |
| unlimited | 9 | C | 0.563 | 0.404 | 0.853 |  |  |  |  | 2.75e+08 | 690 | 18 |
| unlimited | 10 | A | 0.38 | 0.318 | 0.437 |  |  |  |  | 2.084e+08 | 660 | 6 |
| unlimited | 10 | C | 0.639 | 0.432 | 0.961 |  |  |  |  | 2.748e+08 | 720 | 18 |
| unlimited | 10 | B | 0.938 | 0.7265 | 1.268 |  |  |  |  | 2.306e+08 | 700 | 159 |
| unlimited | 11 | A | 0.371 | 0.316 | 0.399 |  |  |  |  | 2.084e+08 | 620 | 6 |
| unlimited | 11 | B | 0.878 | 0.721 | 1.113 |  |  |  |  | 2.318e+08 | 650 | 159 |
| unlimited | 11 | C | 0.559 | 0.409 | 0.841 |  |  |  |  | 2.722e+08 | 710 | 18 |
| presented | 0 | A |  |  |  | 0 | 35.64 | 20.71 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 56.57 | 43.66 | 1.069 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 41.58 | 25.72 | 1.458 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.96 | 20.7 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 41.4 | 25.54 | 1.466 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 55.89 | 43.32 | 1.063 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 56.21 | 43.32 | 1.079 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.12 | 20.7 |  |  |  |  |
| presented | 2 | C |  |  |  | 0 | 41.62 | 25.4 | 1.472 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 58.18 | 44.97 | 1.124 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 41.96 | 25.75 | 1.473 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 35.31 | 20.88 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 41.4 | 25.71 | 1.462 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.97 | 20.54 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 56.33 | 43.29 | 1.067 |  |  |  |
| presented | 5 | C |  |  |  | 0 | 41.59 | 25.46 | 1.484 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 56.84 | 43.8 | 1.065 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 35.12 | 20.87 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 41.58 | 25.55 | 1.471 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 56.28 | 43.42 | 1.066 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 35.12 | 20.87 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 41.44 | 25.4 | 1.444 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.45 | 20.53 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 56.69 | 43.81 | 1.081 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 56.37 | 43.63 | 1.063 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 41.09 | 25.3 | 1.468 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.98 | 20.71 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 56.87 | 43.99 | 1.069 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 35.12 | 20.53 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 44.25 | 26.89 | 1.595 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 34.98 | 20.71 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 41.43 | 25.39 | 1.474 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 55.89 | 43.32 | 1.059 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.47 | 20.54 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 56.03 | 43.3 | 1.058 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 40.91 | 25.38 | 1.442 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 1.00 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 1.00 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 1.08 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.08 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.15 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.22 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.28 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.28 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 2.86 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 2.79 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 2.65 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 2.65 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 2.68 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 2.68 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 2.62 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 2.49 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 2.37 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 2.37 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 2.26 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 2.16 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 2.16 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 2.07 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 2.22 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 2.22 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 2.12 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 2.03 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 2.11 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 2.11 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 2.02 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 2.10 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 2.10 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 2.17 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 3.44 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 3.44 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 3.32 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 3.14 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.39 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.11 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.26 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.72 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.28 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.29 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.30 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.38 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.33 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.30 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.36 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.27 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.24 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.18 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.50 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.38 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.37 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.30 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.09 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.17 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.22 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.07 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.24 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.19 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.12 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.09 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.42 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.35 | powersave |  |
| presented | 10 | A | 1 | True |  | 1.01 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.70 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.41 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.35 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.12 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.04 | powersave |  |
