# HUD comparison report

## Comparisons

| Comparison | Measure | Name | Scale | Estimate | 95% interval | Slots | Medians |
|---|---|---|---|---|---|---|---|
| C − B | M1 | p95 frame time (ms) | log ratio | 0.04152 | [0.02979, 0.06442] | 12 | C 1.373, B 1.324 |
| C − B | M2 | median frame time (ms) | log ratio | -0.202 | [-0.2039, -0.2001] | 12 | C 0.9025, B 1.103 |
| C − B | M3 | p99 frame time (ms) | log ratio | 0.1502 | [0.1352, 0.201] | 12 | C 3.648, B 3.164 |
| C − B | M4 | share of long frames | difference | 0 | [0, 0.0001389] | 12 | C 0, B 0 |
| C − B | M5 | process CPU ms per second | log ratio | 0.01431 | [0.01073, 0.02001] | 12 | C 84.3, B 83.13 |
| C − B | M6 | main-thread CPU ms per second | log ratio | -0.158 | [-0.1619, -0.1522] | 12 | C 60.17, B 70.6 |
| C − B | M7 | median input latency (ms) | difference | 0.8545 | [0.8262, 1.006] | 12 | C 3.276, B 2.415 |
| C − B | M8 | peak RSS (bytes) | difference | 7.888e+07 | [7.85e+07, 7.904e+07] | 12 | C 3.68e+08, B 2.891e+08 |
| C − B | M9 | startup (ms) | difference | 85 | [75, 105] | 12 | C 1010, B 930 |
| C − B | M13 | median draw calls per frame | difference | -49 | [-49, -49] | 12 | C 110, B 159 |
| C − A | M1 | p95 frame time (ms) | log ratio | 1.369 | [1.363, 1.398] | 12 | C 1.373, A 0.3495 |
| C − A | M2 | median frame time (ms) | log ratio | 1.107 | [1.101, 1.113] | 12 | C 0.9025, A 0.2975 |
| C − A | M3 | p99 frame time (ms) | log ratio | 1.497 | [1.491, 1.549] | 12 | C 3.648, A 0.821 |
| C − A | M4 | share of long frames | difference | 0 | [0, 0.0001389] | 12 | C 0, A 0 |
| C − A | M5 | process CPU ms per second | log ratio | 0.8908 | [0.8862, 0.9003] | 12 | C 84.3, A 34.61 |
| C − A | M6 | main-thread CPU ms per second | log ratio | 1.095 | [1.088, 1.106] | 12 | C 60.17, A 20.19 |
| C − A | M8 | peak RSS (bytes) | difference | 1.865e+08 | [1.859e+08, 1.867e+08] | 12 | C 3.68e+08, A 1.815e+08 |
| C − A | M9 | startup (ms) | difference | 377.5 | [360, 400] | 12 | C 1010, A 640 |
| C − A | M13 | median draw calls per frame | difference | 104 | [104, 104] | 12 | C 110, A 6 |
| B − A | M1 | p95 frame time (ms) | log ratio | 1.332 | [1.32, 1.343] | 12 | B 1.324, A 0.3495 |
| B − A | M2 | median frame time (ms) | log ratio | 1.309 | [1.304, 1.314] | 12 | B 1.103, A 0.2975 |
| B − A | M3 | p99 frame time (ms) | log ratio | 1.35 | [1.342, 1.358] | 12 | B 3.164, A 0.821 |
| B − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | B 0, A 0 |
| B − A | M5 | process CPU ms per second | log ratio | 0.8774 | [0.8717, 0.8876] | 12 | B 83.13, A 34.61 |
| B − A | M6 | main-thread CPU ms per second | log ratio | 1.254 | [1.246, 1.263] | 12 | B 70.6, A 20.19 |
| B − A | M8 | peak RSS (bytes) | difference | 1.076e+08 | [1.073e+08, 1.078e+08] | 12 | B 2.891e+08, A 1.815e+08 |
| B − A | M9 | startup (ms) | difference | 290 | [270, 310] | 12 | B 930, A 640 |
| B − A | M13 | median draw calls per frame | difference | 153 | [153, 153] | 12 | B 159, A 6 |

A minus comparison subtracts the second pair's value from the first's in each slot.

## Descriptive measures

```json
{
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

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.345 | 0.296 | 0.812 |  |  |  |  | 1.814e+08 | 620 | 6 |
| unlimited | 0 | B | 1.343 | 1.102 | 3.167 |  |  |  |  | 2.891e+08 | 940 | 159 |
| unlimited | 0 | C | 1.366 | 0.901 | 3.783 |  |  |  |  | 3.68e+08 | 1010 | 110 |
| unlimited | 1 | A | 0.355 | 0.302 | 0.832 |  |  |  |  | 1.816e+08 | 650 | 6 |
| unlimited | 1 | C | 1.4 | 0.903 | 3.642 |  |  |  |  | 3.68e+08 | 1010 | 110 |
| unlimited | 1 | B | 1.375 | 1.106 | 3.23 |  |  |  |  | 2.889e+08 | 900 | 159 |
| unlimited | 2 | B | 1.321 | 1.101 | 3.163 |  |  |  |  | 2.891e+08 | 920 | 159 |
| unlimited | 2 | A | 0.347 | 0.296 | 0.832 |  |  |  |  | 1.815e+08 | 640 | 6 |
| unlimited | 2 | C | 1.44 | 0.904 | 3.958 |  |  |  |  | 3.678e+08 | 1070 | 110 |
| unlimited | 3 | B | 1.326 | 1.103 | 3.166 |  |  |  |  | 2.891e+08 | 920 | 159 |
| unlimited | 3 | C | 1.371 | 0.902 | 3.631 |  |  |  |  | 3.681e+08 | 1010 | 110 |
| unlimited | 3 | A | 0.359 | 0.302 | 0.822 |  |  |  |  | 1.826e+08 | 640 | 6 |
| unlimited | 4 | C | 1.365 | 0.903 | 3.647 |  |  |  |  | 3.669e+08 | 1020 | 110 |
| unlimited | 4 | A | 0.349 | 0.297 | 0.82 |  |  |  |  | 1.817e+08 | 660 | 6 |
| unlimited | 4 | B | 1.311 | 1.103 | 3.138 |  |  |  |  | 2.892e+08 | 950 | 159 |
| unlimited | 5 | C | 1.473 | 0.906 | 4.231 |  |  |  |  | 3.693e+08 | 1000 | 110 |
| unlimited | 5 | B | 1.336 | 1.104 | 3.15 |  |  |  |  | 2.891e+08 | 920 | 159 |
| unlimited | 5 | A | 0.347 | 0.296 | 0.828 |  |  |  |  | 1.814e+08 | 660 | 6 |
| unlimited | 6 | C | 1.373 | 0.903 | 3.632 |  |  |  |  | 3.68e+08 | 1000 | 110 |
| unlimited | 6 | B | 1.306 | 1.103 | 3.162 |  |  |  |  | 2.891e+08 | 930 | 159 |
| unlimited | 6 | A | 0.351 | 0.299 | 0.814 |  |  |  |  | 1.817e+08 | 630 | 6 |
| unlimited | 7 | C | 1.369 | 0.901 | 3.642 |  |  |  |  | 3.681e+08 | 1060 | 110 |
| unlimited | 7 | A | 0.351 | 0.3 | 0.816 |  |  |  |  | 1.813e+08 | 630 | 6 |
| unlimited | 7 | B | 1.31 | 1.105 | 3.224 |  |  |  |  | 2.898e+08 | 990 | 159 |
| unlimited | 8 | B | 1.344 | 1.111 | 3.14 |  |  |  |  | 2.89e+08 | 930 | 159 |
| unlimited | 8 | C | 1.372 | 0.904 | 3.649 |  |  |  |  | 3.679e+08 | 1010 | 110 |
| unlimited | 8 | A | 0.349 | 0.297 | 0.813 |  |  |  |  | 1.815e+08 | 670 | 6 |
| unlimited | 9 | B | 1.314 | 1.106 | 3.149 |  |  |  |  | 2.891e+08 | 920 | 159 |
| unlimited | 9 | A | 0.35 | 0.3 | 0.823 |  |  |  |  | 1.813e+08 | 640 | 6 |
| unlimited | 9 | C | 1.373 | 0.902 | 3.659 |  |  |  |  | 3.678e+08 | 1020 | 110 |
| unlimited | 10 | A | 0.349 | 0.297 | 0.816 |  |  |  |  | 1.812e+08 | 620 | 6 |
| unlimited | 10 | C | 1.367 | 0.9 | 3.629 |  |  |  |  | 3.679e+08 | 1020 | 110 |
| unlimited | 10 | B | 1.31 | 1.103 | 3.17 |  |  |  |  | 2.89e+08 | 930 | 159 |
| unlimited | 11 | A | 0.352 | 0.298 | 0.824 |  |  |  |  | 1.817e+08 | 630 | 6 |
| unlimited | 11 | B | 1.331 | 1.106 | 3.17 |  |  |  |  | 2.89e+08 | 930 | 159 |
| unlimited | 11 | C | 1.384 | 0.901 | 3.684 |  |  |  |  | 3.68e+08 | 1010 | 110 |
| presented | 0 | A |  |  |  | 0 | 34.62 | 20.36 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 83.24 | 70.84 | 2.464 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 84.57 | 60.17 | 3.309 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 34.81 | 20.37 |  |  |  |  |
| presented | 1 | C |  |  |  | 0 | 84.33 | 60.62 | 3.289 |  |  |  |
| presented | 1 | B |  |  |  | 0 | 83.39 | 70.99 | 2.452 |  |  |  |
| presented | 2 | B |  |  |  | 0 | 83.22 | 70.65 | 2.405 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 33.93 | 19.85 |  |  |  |  |
| presented | 2 | C |  |  |  | 0.0002778 | 84.07 | 60.17 | 3.263 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 83.04 | 70.51 | 2.425 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 84.26 | 60.35 | 3.134 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 34.61 | 20.36 |  |  |  |  |
| presented | 4 | C |  |  |  | 0.0002778 | 84.38 | 60.32 | 3.335 |  |  |  |
| presented | 4 | A |  |  |  | 0 | 34.64 | 20.03 |  |  |  |  |
| presented | 4 | B |  |  |  | 0 | 83.56 | 70.82 | 2.519 |  |  |  |
| presented | 5 | C |  |  |  | 0.0002778 | 92.84 | 66.74 | 4.011 |  |  |  |
| presented | 5 | B |  |  |  | 0.0002778 | 85.24 | 72.37 | 2.593 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 34.41 | 20.21 |  |  |  |  |
| presented | 6 | C |  |  |  | 0 | 84.36 | 60.14 | 3.334 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 82.71 | 70.31 | 2.443 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 34.98 | 20.54 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 84.05 | 60.49 | 3.201 |  |  |  |
| presented | 7 | A |  |  |  | 0 | 34.46 | 20.2 |  |  |  |  |
| presented | 7 | B |  |  |  | 0 | 82.83 | 70.31 | 2.333 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 82.69 | 70.16 | 2.354 |  |  |  |
| presented | 8 | C |  |  |  | 0 | 84.38 | 60.15 | 3.199 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 34.61 | 20.19 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 83.47 | 71.09 | 2.377 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 34.47 | 20.03 |  |  |  |  |
| presented | 9 | C |  |  |  | 0 | 84.19 | 60.14 | 3.497 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 34.48 | 20.04 |  |  |  |  |
| presented | 10 | C |  |  |  | 0 | 83.74 | 59.84 | 3.2 |  |  |  |
| presented | 10 | B |  |  |  | 0 | 82.92 | 70.55 | 2.337 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 34.66 | 20.05 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 82.57 | 70.2 | 2.394 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 83.71 | 59.99 | 3.214 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.43 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.43 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 0.52 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 0.56 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 0.56 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 0.63 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 0.66 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 0.69 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 0.79 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 0.89 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.06 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.13 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.13 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.12 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.11 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.10 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.17 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.14 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.14 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.12 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.11 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.11 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.17 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.17 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.14 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.13 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.12 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.03 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.11 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.11 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.16 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.16 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.23 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.20 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.20 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.16 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.16 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.20 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.13 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.22 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.19 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.39 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.12 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.04 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.21 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.21 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.14 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.31 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.39 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.51 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.38 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.98 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.71 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.30 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.16 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.37 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.67 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.34 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.11 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.04 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.20 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.10 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.11 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.11 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.21 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.36 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.19 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.15 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.17 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.18 | powersave |  |
