# HUD comparison report

## Comparisons

| Comparison | Measure | Name | Scale | Estimate | 95% interval | Slots | Medians |
|---|---|---|---|---|---|---|---|
| D − B | M1 | p95 frame time (ms) | log ratio | 0.2873 | [0.2767, 0.3037] | 12 | D 1.183, B-js 0.8905 |
| D − B | M2 | median frame time (ms) | log ratio | 0.001386 | [-0.001034, 0.004124] | 12 | D 0.7245, B-js 0.724 |
| D − B | M3 | p99 frame time (ms) | log ratio | 0.8509 | [0.8429, 0.8613] | 12 | D 2.63, B-js 1.128 |
| D − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | D 0, B-js 0 |
| D − B | M5 | process CPU ms per second | log ratio | 0.06799 | [0.0006716, 0.07745] | 12 | D 61.47, B-js 57.31 |
| D − B | M6 | main-thread CPU ms per second | log ratio | 0.06584 | [-0.009838, 0.07694] | 12 | D 47.27, B-js 44.03 |
| D − B | M7 | median input latency (ms) | difference | 1.373 | [1.315, 1.478] | 12 | D 2.485, B-js 1.121 |
| D − B | M8 | peak RSS (bytes) | difference | 3.487e+07 | [3.423e+07, 3.548e+07] | 12 | D 2.662e+08, B-js 2.316e+08 |
| D − B | M9 | startup (ms) | difference | 30 | [10, 45] | 12 | D 750, B-js 720 |
| D − B | M13 | median draw calls per frame | difference | -5 | [-5, -5] | 12 | D 154, B-js 159 |
| C − B | M1 | p95 frame time (ms) | log ratio | 0.2789 | [0.2697, 0.3035] | 12 | C 1.167, B 0.8875 |
| C − B | M2 | median frame time (ms) | log ratio | 0.2513 | [0.2479, 0.2556] | 12 | C 0.929, B 0.7225 |
| C − B | M3 | p99 frame time (ms) | log ratio | 0.7409 | [0.7337, 0.7482] | 12 | C 2.352, B 1.121 |
| C − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, B 0 |
| C − B | M5 | process CPU ms per second | log ratio | 0.4069 | [0.3926, 0.4377] | 12 | C 85.78, B 57.29 |
| C − B | M6 | main-thread CPU ms per second | log ratio | 0.1355 | [0.1227, 0.1632] | 12 | C 50.3, B 44.2 |
| C − B | M7 | median input latency (ms) | difference | 16.28 | [16.27, 16.32] | 12 | C 17.38, B 1.099 |
| C − B | M8 | peak RSS (bytes) | difference | 4.365e+07 | [4.318e+07, 4.421e+07] | 12 | C 2.67e+08, B 2.232e+08 |
| C − B | M9 | startup (ms) | difference | -10 | [-30, 15] | 12 | C 695, B 705 |
| C − B | M13 | median draw calls per frame | difference | -49 | [-49, -49] | 12 | C 110, B 159 |
| D − C, each over its own B | M1 | p95 frame time (ms) | log ratio | 0.01102 | [-0.009651, 0.03162] | 12 | D 1.183, B-js 0.8905, C 1.167, B 0.8875 |
| D − C, each over its own B | M2 | median frame time (ms) | log ratio | -0.2496 | [-0.2553, -0.2446] | 12 | D 0.7245, B-js 0.724, C 0.929, B 0.7225 |
| D − C, each over its own B | M3 | p99 frame time (ms) | log ratio | 0.1088 | [0.1022, 0.1171] | 12 | D 2.63, B-js 1.128, C 2.352, B 1.121 |
| D − C, each over its own B | M4 | share of long frames | difference | 0 | [-0.002639, 0] | 12 | D 0, B-js 0, C 0, B 0 |
| D − C, each over its own B | M5 | process CPU ms per second | log ratio | -0.3337 | [-0.7066, -0.3116] | 12 | D 61.47, B-js 57.31, C 85.78, B 57.29 |
| D − C, each over its own B | M6 | main-thread CPU ms per second | log ratio | -0.06492 | [-0.3597, -0.04077] | 12 | D 47.27, B-js 44.03, C 50.3, B 44.2 |
| D − C, each over its own B | M7 | median input latency (ms) | difference | -14.91 | [-17.55, -14.88] | 12 | D 2.485, B-js 1.121, C 17.38, B 1.099 |
| D − C, each over its own B | M8 | peak RSS (bytes) | difference | -8.959e+06 | [-9.464e+06, -8.268e+06] | 12 | D 2.662e+08, B-js 2.316e+08, C 2.67e+08, B 2.232e+08 |
| D − C, each over its own B | M9 | startup (ms) | difference | 30 | [5, 65] | 12 | D 750, B-js 720, C 695, B 705 |
| D − C, each over its own B | M13 | median draw calls per frame | difference | 44 | [44, 44] | 12 | D 154, B-js 159, C 110, B 159 |
| D − A | M1 | p95 frame time (ms) | log ratio | 1.186 | [1.175, 1.197] | 12 | D 1.183, A-js 0.361 |
| D − A | M2 | median frame time (ms) | log ratio | 0.8563 | [0.846, 0.861] | 12 | D 0.7245, A-js 0.3075 |
| D − A | M3 | p99 frame time (ms) | log ratio | 1.902 | [1.885, 1.923] | 12 | D 2.63, A-js 0.392 |
| D − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | D 0, A-js 0 |
| D − A | M5 | process CPU ms per second | log ratio | 0.5504 | [0.5391, 0.5932] | 12 | D 61.47, A-js 35.47 |
| D − A | M6 | main-thread CPU ms per second | log ratio | 0.8254 | [0.8112, 0.8694] | 12 | D 47.27, A-js 20.79 |
| D − A | M8 | peak RSS (bytes) | difference | 6.486e+07 | [6.378e+07, 6.546e+07] | 12 | D 2.662e+08, A-js 2.014e+08 |
| D − A | M9 | startup (ms) | difference | 75 | [55, 100] | 12 | D 750, A-js 670 |
| D − A | M13 | median draw calls per frame | difference | 148 | [148, 148] | 12 | D 154, A-js 6 |
| C − A | M1 | p95 frame time (ms) | log ratio | 1.172 | [1.152, 1.194] | 12 | C 1.167, A 0.366 |
| C − A | M2 | median frame time (ms) | log ratio | 1.092 | [1.084, 1.1] | 12 | C 0.929, A 0.3125 |
| C − A | M3 | p99 frame time (ms) | log ratio | 1.763 | [1.73, 1.781] | 12 | C 2.352, A 0.4025 |
| C − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, A 0 |
| C − A | M5 | process CPU ms per second | log ratio | 0.8798 | [0.869, 0.8985] | 12 | C 85.78, A 35.65 |
| C − A | M6 | main-thread CPU ms per second | log ratio | 0.8794 | [0.8723, 0.8954] | 12 | C 50.3, A 20.88 |
| C − A | M8 | peak RSS (bytes) | difference | 7.463e+07 | [7.381e+07, 7.543e+07] | 12 | C 2.67e+08, A 1.922e+08 |
| C − A | M9 | startup (ms) | difference | 40 | [15, 70] | 12 | C 695, A 660 |
| C − A | M13 | median draw calls per frame | difference | 104 | [104, 104] | 12 | C 110, A 6 |
| GodotJS template against the module template, A | M1 | p95 frame time (ms) | log ratio | -0.01515 | [-0.03302, 0.002789] | 12 | A-js 0.361, A 0.366 |
| GodotJS template against the module template, A | M2 | median frame time (ms) | log ratio | -0.01372 | [-0.02422, 0.001626] | 12 | A-js 0.3075, A 0.3125 |
| GodotJS template against the module template, A | M3 | p99 frame time (ms) | log ratio | -0.0233 | [-0.04657, -0.002415] | 12 | A-js 0.392, A 0.4025 |
| GodotJS template against the module template, A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | A-js 0, A 0 |
| GodotJS template against the module template, A | M5 | process CPU ms per second | log ratio | -0.003016 | [-0.01396, 0.004643] | 12 | A-js 35.47, A 35.65 |
| GodotJS template against the module template, A | M6 | main-thread CPU ms per second | log ratio | -0.007159 | [-0.02344, -0.0001415] | 12 | A-js 20.79, A 20.88 |
| GodotJS template against the module template, A | M8 | peak RSS (bytes) | difference | 9.231e+06 | [8.782e+06, 1.018e+07] | 12 | A-js 2.014e+08, A 1.922e+08 |
| GodotJS template against the module template, A | M9 | startup (ms) | difference | 20 | [-5, 45] | 12 | A-js 670, A 660 |
| GodotJS template against the module template, A | M13 | median draw calls per frame | difference | 0 | [0, 0] | 12 | A-js 6, A 6 |

A minus comparison subtracts the second pair's value from the first's in each slot.

## Descriptive measures

```json
{
  "M12": {
    "D": {
      "arm": "D",
      "editor": {
        "sha256": "1dda6b8e4bf84a3cac3dc502dccdfe72bea7df1f0e346e45fd0504cc07d05770"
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
        "bytes": 798568,
        "sha256": "63a3efdc718d9d68a5f39dca3a9f217fc27f640e323376253cc7f81e7e490b3d"
      },
      "library": {
        "bytes": 15830584,
        "sha256": "a14ab31c2fcb3e025f849859e1cbbd5027c9295f2eecc9112a7c52cf6cfcc25f"
      }
    },
    "C": {
      "arm": "C",
      "editor": {
        "sha256": "514051d91493dcc62f2e6bd96cfb31475d635428dcef4dc4f720cb9d52837204"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "2b98a06641db2073e3509f896f01d7c550fb86e3f3a43d881b57fb8d35f8d7cb"
      },
      "binary": {
        "bytes": 135573080,
        "sha256": "2b98a06641db2073e3509f896f01d7c550fb86e3f3a43d881b57fb8d35f8d7cb"
      },
      "pck": {
        "bytes": 1005784,
        "sha256": "d17ec59757e06bd44bccfa5a5265f9c39e9f4dac6adbfa9a3e4cbfc8e22da30e"
      }
    },
    "check": {
      "arm": "check",
      "editor": {
        "sha256": "514051d91493dcc62f2e6bd96cfb31475d635428dcef4dc4f720cb9d52837204"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "2b98a06641db2073e3509f896f01d7c550fb86e3f3a43d881b57fb8d35f8d7cb"
      },
      "binary": {
        "bytes": 135573080,
        "sha256": "2b98a06641db2073e3509f896f01d7c550fb86e3f3a43d881b57fb8d35f8d7cb"
      },
      "pck": {
        "bytes": 34456,
        "sha256": "628b3b152a05e68752f7ab4999599092113b148f9ba4dbfb102d713c8cb34d35"
      }
    },
    "A-js": {
      "arm": "A",
      "editor": {
        "sha256": "1dda6b8e4bf84a3cac3dc502dccdfe72bea7df1f0e346e45fd0504cc07d05770"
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
        "bytes": 34456,
        "sha256": "fcac81671efa9c7816699b3edae1c6347085aaf70b58ca6e35615a12f132b633"
      }
    },
    "B-js": {
      "arm": "B",
      "editor": {
        "sha256": "1dda6b8e4bf84a3cac3dc502dccdfe72bea7df1f0e346e45fd0504cc07d05770"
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
        "bytes": 34704,
        "sha256": "8b2a778133b710885dcf2745f76b7e8936809298f56863820b75687c5544501d"
      }
    },
    "check-js": {
      "arm": "check",
      "editor": {
        "sha256": "1dda6b8e4bf84a3cac3dc502dccdfe72bea7df1f0e346e45fd0504cc07d05770"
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
        "bytes": 34704,
        "sha256": "7ab84a7ad9b56d9b62eda207dd632702ac4d4991c69c386a43f13c021f57ecc4"
      }
    }
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.356 | 0.306 | 0.389 |  |  |  |  | 1.921e+08 | 670 | 6 |
| unlimited | 0 | B | 0.887 | 0.722 | 1.11 |  |  |  |  | 2.232e+08 | 690 | 159 |
| unlimited | 0 | D | 1.168 | 0.721 | 2.628 |  |  |  |  | 2.662e+08 | 760 | 154 |
| unlimited | 0 | C | 1.173 | 0.925 | 2.352 |  |  |  |  | 2.675e+08 | 690 | 110 |
| unlimited | 0 | B-js | 0.888 | 0.72 | 1.122 |  |  |  |  | 2.315e+08 | 700 | 159 |
| unlimited | 0 | A-js | 0.368 | 0.314 | 0.404 |  |  |  |  | 2.009e+08 | 660 | 6 |
| unlimited | 1 | B | 0.883 | 0.722 | 1.112 |  |  |  |  | 2.233e+08 | 720 | 159 |
| unlimited | 1 | C | 1.163 | 0.928 | 2.318 |  |  |  |  | 2.668e+08 | 710 | 110 |
| unlimited | 1 | A | 0.367 | 0.315 | 0.41 |  |  |  |  | 1.921e+08 | 660 | 6 |
| unlimited | 1 | A-js | 0.358 | 0.306 | 0.391 |  |  |  |  | 2.011e+08 | 650 | 6 |
| unlimited | 1 | D | 1.162 | 0.722 | 2.617 |  |  |  |  | 2.661e+08 | 730 | 154 |
| unlimited | 1 | B-js | 0.891 | 0.721 | 1.129 |  |  |  |  | 2.316e+08 | 780 | 159 |
| unlimited | 2 | C | 1.241 | 0.924 | 2.363 |  |  |  |  | 2.67e+08 | 740 | 110 |
| unlimited | 2 | A-js | 0.36 | 0.308 | 0.392 |  |  |  |  | 2.013e+08 | 650 | 6 |
| unlimited | 2 | B | 0.888 | 0.723 | 1.121 |  |  |  |  | 2.238e+08 | 710 | 159 |
| unlimited | 2 | B-js | 0.889 | 0.724 | 1.128 |  |  |  |  | 2.317e+08 | 720 | 159 |
| unlimited | 2 | A | 0.375 | 0.313 | 0.42 |  |  |  |  | 1.923e+08 | 660 | 6 |
| unlimited | 2 | D | 1.186 | 0.724 | 2.669 |  |  |  |  | 2.659e+08 | 750 | 154 |
| unlimited | 3 | A-js | 0.353 | 0.304 | 0.385 |  |  |  |  | 2.015e+08 | 660 | 6 |
| unlimited | 3 | B-js | 0.902 | 0.722 | 1.143 |  |  |  |  | 2.312e+08 | 730 | 159 |
| unlimited | 3 | C | 1.244 | 0.929 | 2.334 |  |  |  |  | 2.655e+08 | 660 | 110 |
| unlimited | 3 | D | 1.346 | 0.728 | 2.75 |  |  |  |  | 2.661e+08 | 760 | 154 |
| unlimited | 3 | B | 0.893 | 0.725 | 1.129 |  |  |  |  | 2.233e+08 | 730 | 159 |
| unlimited | 3 | A | 0.367 | 0.315 | 0.403 |  |  |  |  | 1.924e+08 | 670 | 6 |
| unlimited | 4 | B-js | 0.893 | 0.725 | 1.139 |  |  |  |  | 2.318e+08 | 720 | 159 |
| unlimited | 4 | D | 1.184 | 0.727 | 2.631 |  |  |  |  | 2.652e+08 | 730 | 154 |
| unlimited | 4 | A-js | 0.357 | 0.307 | 0.392 |  |  |  |  | 2.015e+08 | 700 | 6 |
| unlimited | 4 | A | 0.369 | 0.316 | 0.402 |  |  |  |  | 1.928e+08 | 670 | 6 |
| unlimited | 4 | C | 1.169 | 0.936 | 2.328 |  |  |  |  | 2.665e+08 | 680 | 110 |
| unlimited | 4 | B | 0.894 | 0.723 | 1.131 |  |  |  |  | 2.232e+08 | 700 | 159 |
| unlimited | 5 | D | 1.192 | 0.728 | 2.69 |  |  |  |  | 2.67e+08 | 760 | 154 |
| unlimited | 5 | A | 0.365 | 0.313 | 0.396 |  |  |  |  | 1.928e+08 | 660 | 6 |
| unlimited | 5 | B-js | 0.892 | 0.724 | 1.146 |  |  |  |  | 2.319e+08 | 690 | 159 |
| unlimited | 5 | B | 0.88 | 0.721 | 1.109 |  |  |  |  | 2.227e+08 | 700 | 159 |
| unlimited | 5 | A-js | 0.362 | 0.308 | 0.391 |  |  |  |  | 2.014e+08 | 660 | 6 |
| unlimited | 5 | C | 1.138 | 0.925 | 2.344 |  |  |  |  | 2.663e+08 | 790 | 110 |
| unlimited | 6 | A-js | 0.358 | 0.306 | 0.389 |  |  |  |  | 2.033e+08 | 700 | 6 |
| unlimited | 6 | B-js | 0.876 | 0.724 | 1.126 |  |  |  |  | 2.318e+08 | 700 | 159 |
| unlimited | 6 | C | 1.145 | 0.932 | 2.358 |  |  |  |  | 2.675e+08 | 700 | 110 |
| unlimited | 6 | D | 1.183 | 0.723 | 2.667 |  |  |  |  | 2.652e+08 | 730 | 154 |
| unlimited | 6 | B | 0.878 | 0.718 | 1.102 |  |  |  |  | 2.241e+08 | 690 | 159 |
| unlimited | 6 | A | 0.37 | 0.315 | 0.406 |  |  |  |  | 1.935e+08 | 650 | 6 |
| unlimited | 7 | B-js | 0.871 | 0.725 | 1.123 |  |  |  |  | 2.315e+08 | 780 | 159 |
| unlimited | 7 | D | 1.184 | 0.726 | 2.623 |  |  |  |  | 2.678e+08 | 800 | 154 |
| unlimited | 7 | A-js | 0.363 | 0.307 | 0.441 |  |  |  |  | 2.028e+08 | 680 | 6 |
| unlimited | 7 | A | 0.377 | 0.312 | 0.464 |  |  |  |  | 1.919e+08 | 650 | 6 |
| unlimited | 7 | C | 1.159 | 0.934 | 2.362 |  |  |  |  | 2.683e+08 | 660 | 110 |
| unlimited | 7 | B | 0.88 | 0.72 | 1.12 |  |  |  |  | 2.228e+08 | 680 | 159 |
| unlimited | 8 | D | 1.192 | 0.723 | 2.658 |  |  |  |  | 2.677e+08 | 750 | 154 |
| unlimited | 8 | A | 0.357 | 0.307 | 0.39 |  |  |  |  | 1.92e+08 | 630 | 6 |
| unlimited | 8 | B-js | 0.885 | 0.7285 | 1.12 |  |  |  |  | 2.316e+08 | 730 | 159 |
| unlimited | 8 | B | 0.888 | 0.725 | 1.124 |  |  |  |  | 2.236e+08 | 710 | 159 |
| unlimited | 8 | A-js | 0.366 | 0.313 | 0.398 |  |  |  |  | 2.013e+08 | 730 | 6 |
| unlimited | 8 | C | 1.164 | 0.934 | 2.369 |  |  |  |  | 2.675e+08 | 700 | 110 |
| unlimited | 9 | A | 0.365 | 0.31 | 0.407 |  |  |  |  | 1.918e+08 | 660 | 6 |
| unlimited | 9 | B | 0.904 | 0.726 | 1.138 |  |  |  |  | 2.228e+08 | 710 | 159 |
| unlimited | 9 | D | 1.179 | 0.725 | 2.614 |  |  |  |  | 2.666e+08 | 730 | 154 |
| unlimited | 9 | C | 1.219 | 0.927 | 2.362 |  |  |  |  | 2.67e+08 | 670 | 110 |
| unlimited | 9 | B-js | 0.894 | 0.723 | 1.122 |  |  |  |  | 2.316e+08 | 700 | 159 |
| unlimited | 9 | A-js | 0.358 | 0.307 | 0.39 |  |  |  |  | 2.036e+08 | 670 | 6 |
| unlimited | 10 | B | 0.895 | 0.728 | 1.123 |  |  |  |  | 2.236e+08 | 700 | 159 |
| unlimited | 10 | C | 1.187 | 0.933 | 2.352 |  |  |  |  | 2.666e+08 | 700 | 110 |
| unlimited | 10 | A | 0.362 | 0.312 | 0.391 |  |  |  |  | 1.929e+08 | 630 | 6 |
| unlimited | 10 | A-js | 0.362 | 0.308 | 0.393 |  |  |  |  | 2.012e+08 | 680 | 6 |
| unlimited | 10 | D | 1.172 | 0.721 | 2.625 |  |  |  |  | 2.669e+08 | 740 | 154 |
| unlimited | 10 | B-js | 0.891 | 0.722 | 1.136 |  |  |  |  | 2.315e+08 | 730 | 159 |
| unlimited | 11 | C | 1.165 | 0.929 | 2.333 |  |  |  |  | 2.671e+08 | 670 | 110 |
| unlimited | 11 | A-js | 0.364 | 0.311 | 0.394 |  |  |  |  | 2.01e+08 | 670 | 6 |
| unlimited | 11 | B | 0.88 | 0.721 | 1.115 |  |  |  |  | 2.23e+08 | 710 | 159 |
| unlimited | 11 | B-js | 0.89 | 0.726 | 1.133 |  |  |  |  | 2.311e+08 | 700 | 159 |
| unlimited | 11 | A | 0.359 | 0.308 | 0.394 |  |  |  |  | 1.911e+08 | 640 | 6 |
| unlimited | 11 | D | 1.175 | 0.729 | 2.63 |  |  |  |  | 2.662e+08 | 760 | 154 |
| presented | 0 | A |  |  |  | 0 | 35.32 | 20.71 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 57.15 | 44.11 | 1.097 |  |  |  |
| presented | 0 | D |  |  |  | 0 | 61.6 | 47.34 | 2.431 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 84.21 | 49.56 | 17.36 |  |  |  |
| presented | 0 | B-js |  |  |  | 0 | 56.64 | 43.61 | 1.08 |  |  |  |
| presented | 0 | A-js |  |  |  | 0 | 35.08 | 20.38 |  |  |  |  |
| presented | 1 | B |  |  |  | 0 | 57.13 | 43.93 | 1.094 |  |  |  |
| presented | 1 | C |  |  |  | 0 | 85.24 | 49.74 | 17.36 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 35.13 | 20.7 |  |  |  |  |
| presented | 1 | A-js |  |  |  | 0 | 35.29 | 20.53 |  |  |  |  |
| presented | 1 | D |  |  |  | 0 | 61.12 | 46.86 | 2.477 |  |  |  |
| presented | 1 | B-js |  |  |  | 0 | 56.98 | 43.78 | 1.099 |  |  |  |
| presented | 2 | C |  |  |  | 0 | 84.83 | 49.86 | 17.36 |  |  |  |
| presented | 2 | A-js |  |  |  | 0 | 34.91 | 20.55 |  |  |  |  |
| presented | 2 | B |  |  |  | 0 | 56.91 | 43.66 | 1.065 |  |  |  |
| presented | 2 | B-js |  |  |  | 0 | 56.72 | 43.48 | 1.091 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.3 | 20.7 |  |  |  |  |
| presented | 2 | D |  |  |  | 0 | 61.14 | 46.87 | 2.47 |  |  |  |
| presented | 3 | A-js |  |  |  | 0 | 35.46 | 20.87 |  |  |  |  |
| presented | 3 | B-js |  |  |  | 0 | 56.66 | 43.62 | 1.11 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 84.91 | 49.97 | 17.37 |  |  |  |
| presented | 3 | D |  |  |  | 0 | 60.79 | 46.76 | 2.423 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 57.06 | 43.65 | 1.085 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 35.67 | 20.89 |  |  |  |  |
| presented | 4 | B-js |  |  |  | 0 | 56.95 | 43.75 | 1.058 |  |  |  |
| presented | 4 | D |  |  |  | 0 | 61.14 | 47.04 | 2.429 |  |  |  |
| presented | 4 | A-js |  |  |  | 0 | 35.3 | 20.53 |  |  |  |  |
| presented | 4 | A |  |  |  | 0 | 35.32 | 20.54 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 84.45 | 49.67 | 17.37 |  |  |  |
| presented | 4 | B |  |  |  | 0 | 57.4 | 44.33 | 1.102 |  |  |  |
| presented | 5 | D |  |  |  | 0 | 67.13 | 52.4 | 2.798 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 37.78 | 22.24 |  |  |  |  |
| presented | 5 | B-js |  |  |  | 0 | 58.05 | 44.83 | 1.219 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 57.46 | 44.43 | 1.111 |  |  |  |
| presented | 5 | A-js |  |  |  | 0 | 35.99 | 21.22 |  |  |  |  |
| presented | 5 | C |  |  |  | 0 | 86.32 | 50.68 | 17.39 |  |  |  |
| presented | 6 | A-js |  |  |  | 0 | 35.8 | 20.87 |  |  |  |  |
| presented | 6 | B-js |  |  |  | 0 | 57.3 | 43.93 | 1.093 |  |  |  |
| presented | 6 | C |  |  |  | 0 | 86.53 | 50.55 | 17.38 |  |  |  |
| presented | 6 | D |  |  |  | 0 | 61.8 | 47.2 | 2.5 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 57.16 | 43.96 | 1.107 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 35.63 | 20.87 |  |  |  |  |
| presented | 7 | B-js |  |  |  | 0 | 57.68 | 44.81 | 1.133 |  |  |  |
| presented | 7 | D |  |  |  | 0 | 61.5 | 47.4 | 2.492 |  |  |  |
| presented | 7 | A-js |  |  |  | 0 | 36 | 21.06 |  |  |  |  |
| presented | 7 | A |  |  |  | 0 | 35.97 | 21.21 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 86.72 | 51.06 | 17.38 |  |  |  |
| presented | 7 | B |  |  |  | 0 | 57.46 | 44.27 | 1.105 |  |  |  |
| presented | 8 | D |  |  |  | 0 | 61.45 | 47.36 | 2.545 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 36.08 | 21.38 |  |  |  |  |
| presented | 8 | B-js |  |  |  | 0 | 57.83 | 44.63 | 1.135 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 57.18 | 44.14 | 1.09 |  |  |  |
| presented | 8 | A-js |  |  |  | 0 | 35.33 | 20.55 |  |  |  |  |
| presented | 8 | C |  |  |  | 0 | 87.89 | 51.4 | 17.39 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 35.33 | 20.72 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 58.59 | 45.18 | 1.175 |  |  |  |
| presented | 9 | D |  |  |  | 0 | 61.14 | 46.94 | 2.471 |  |  |  |
| presented | 9 | C |  |  |  | 0 | 85.05 | 50.06 | 17.37 |  |  |  |
| presented | 9 | B-js |  |  |  | 0 | 57.33 | 44.12 | 1.155 |  |  |  |
| presented | 9 | A-js |  |  |  | 0 | 35.49 | 20.71 |  |  |  |  |
| presented | 10 | B |  |  |  | 0 | 57.48 | 44.45 | 1.069 |  |  |  |
| presented | 10 | C |  |  |  | 0 | 89.74 | 52.9 | 17.41 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 36.24 | 21.38 |  |  |  |  |
| presented | 10 | A-js |  |  |  | 0 | 35.99 | 21.22 |  |  |  |  |
| presented | 10 | D |  |  |  | 0.01778 | 143 | 87.15 | 3.617 |  |  |  |
| presented | 10 | B-js |  |  |  | 0.02306 | 260.1 | 137 | 7.787 |  |  |  |
| presented | 11 | C |  |  |  | 0.05333 | 304 | 146.7 | 23.24 |  |  |  |
| presented | 11 | A-js |  |  |  | 0.004722 | 67.86 | 38.54 |  |  |  |  |
| presented | 11 | B |  |  |  | 0.0002778 | 75.53 | 60.42 | 1.51 |  |  |  |
| presented | 11 | B-js |  |  |  | 0 | 67.8 | 53.24 | 1.369 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 40.18 | 24.11 |  |  |  |  |
| presented | 11 | D |  |  |  | 0 | 63.9 | 49.35 | 2.974 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 0.83 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 0.92 | powersave |  |
| unlimited | 0 | D | 1 | True |  | 0.93 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 1.17 | powersave |  |
| unlimited | 0 | B-js | 1 | True |  | 1.24 | powersave |  |
| unlimited | 0 | A-js | 1 | True |  | 1.22 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.22 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.20 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.19 | powersave |  |
| unlimited | 1 | A-js | 1 | True |  | 1.25 | powersave |  |
| unlimited | 1 | D | 1 | True |  | 1.39 | powersave |  |
| unlimited | 1 | B-js | 1 | True |  | 1.36 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 1.36 | powersave |  |
| unlimited | 2 | A-js | 1 | True |  | 1.38 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.38 | powersave |  |
| unlimited | 2 | B-js | 1 | True |  | 1.35 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.32 | powersave |  |
| unlimited | 2 | D | 1 | True |  | 1.32 | powersave |  |
| unlimited | 3 | A-js | 1 | True |  | 1.45 | powersave |  |
| unlimited | 3 | B-js | 1 | True |  | 1.42 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.38 | powersave |  |
| unlimited | 3 | D | 1 | True |  | 1.51 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.47 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.67 | powersave |  |
| unlimited | 4 | B-js | 1 | True |  | 1.67 | powersave |  |
| unlimited | 4 | D | 1 | True |  | 1.70 | powersave |  |
| unlimited | 4 | A-js | 1 | True |  | 1.81 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.74 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.74 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.63 | powersave |  |
| unlimited | 5 | D | 1 | True |  | 1.63 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.58 | powersave |  |
| unlimited | 5 | B-js | 1 | True |  | 1.53 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.49 | powersave |  |
| unlimited | 5 | A-js | 1 | True |  | 1.53 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.53 | powersave |  |
| unlimited | 6 | A-js | 1 | True |  | 1.49 | powersave |  |
| unlimited | 6 | B-js | 1 | True |  | 1.45 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.41 | powersave |  |
| unlimited | 6 | D | 1 | True |  | 1.46 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.42 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.39 | powersave |  |
| unlimited | 7 | B-js | 1 | True |  | 1.39 | powersave |  |
| unlimited | 7 | D | 1 | True |  | 1.36 | powersave |  |
| unlimited | 7 | A-js | 1 | True |  | 1.41 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.37 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.37 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.40 | powersave |  |
| unlimited | 8 | D | 1 | True |  | 1.40 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.37 | powersave |  |
| unlimited | 8 | B-js | 1 | True |  | 1.34 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.31 | powersave |  |
| unlimited | 8 | A-js | 1 | True |  | 1.28 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.28 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.26 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 9 | D | 1 | True |  | 1.30 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.28 | powersave |  |
| unlimited | 9 | B-js | 1 | True |  | 1.33 | powersave |  |
| unlimited | 9 | A-js | 1 | True |  | 1.31 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.31 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.36 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.33 | powersave |  |
| unlimited | 10 | A-js | 1 | True |  | 1.31 | powersave |  |
| unlimited | 10 | D | 1 | True |  | 1.20 | powersave |  |
| unlimited | 10 | B-js | 1 | True |  | 1.19 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.19 | powersave |  |
| unlimited | 11 | A-js | 1 | True |  | 1.24 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.24 | powersave |  |
| unlimited | 11 | B-js | 1 | True |  | 1.22 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.20 | powersave |  |
| unlimited | 11 | D | 1 | True |  | 1.18 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.27 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.23 | powersave |  |
| presented | 0 | D | 1 | True |  | 0.17 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.17 | powersave |  |
| presented | 0 | B-js | 1 | True |  | 0.26 | powersave |  |
| presented | 0 | A-js | 1 | True |  | 0.27 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.21 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.24 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 1 | A-js | 1 | True |  | 0.06 | powersave |  |
| presented | 1 | D | 1 | True |  | 0.44 | powersave |  |
| presented | 1 | B-js | 1 | True |  | 0.50 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.17 | powersave |  |
| presented | 2 | A-js | 1 | True |  | 0.42 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.14 | powersave |  |
| presented | 2 | B-js | 1 | True |  | 0.28 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.25 | powersave |  |
| presented | 2 | D | 1 | True |  | 0.08 | powersave |  |
| presented | 3 | A-js | 1 | True |  | 0.12 | powersave |  |
| presented | 3 | B-js | 1 | True |  | 0.28 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.19 | powersave |  |
| presented | 3 | D | 1 | True |  | 0.06 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.53 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.39 | powersave |  |
| presented | 4 | B-js | 1 | True |  | 0.37 | powersave |  |
| presented | 4 | D | 1 | True |  | 0.36 | powersave |  |
| presented | 4 | A-js | 1 | True |  | 0.24 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.19 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.24 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.30 | powersave |  |
| presented | 5 | D | 1 | True |  | 0.26 | powersave |  |
| presented | 5 | A | 1 | True |  | 1.32 | powersave |  |
| presented | 5 | B-js | 1 | True |  | 1.05 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.79 | powersave |  |
| presented | 5 | A-js | 1 | True |  | 0.52 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.40 | powersave |  |
| presented | 6 | A-js | 1 | True |  | 0.27 | powersave |  |
| presented | 6 | B-js | 1 | True |  | 0.43 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.41 | powersave |  |
| presented | 6 | D | 1 | True |  | 0.26 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.40 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.46 | powersave |  |
| presented | 7 | B-js | 1 | True |  | 0.15 | powersave |  |
| presented | 7 | D | 1 | True |  | 0.46 | powersave |  |
| presented | 7 | A-js | 1 | True |  | 0.41 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.27 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.40 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.45 | powersave |  |
| presented | 8 | D | 1 | True |  | 0.34 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.33 | powersave |  |
| presented | 8 | B-js | 1 | True |  | 0.19 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.35 | powersave |  |
| presented | 8 | A-js | 1 | True |  | 0.25 | powersave |  |
| presented | 8 | C | 1 | True |  | 0.29 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.38 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.45 | powersave |  |
| presented | 9 | D | 1 | True |  | 0.37 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.12 | powersave |  |
| presented | 9 | B-js | 1 | True |  | 0.33 | powersave |  |
| presented | 9 | A-js | 1 | True |  | 0.25 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.64 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.54 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.47 | powersave |  |
| presented | 10 | A-js | 1 | True |  | 0.83 | powersave |  |
| presented | 10 | D | 1 | True |  | 0.38 | powersave |  |
| presented | 10 | B-js | 1 | True |  | 6.50 | powersave |  |
| presented | 11 | C | 1 | True |  | 17.32 | powersave |  |
| presented | 11 | A-js | 1 | True |  | 18.76 | powersave |  |
| presented | 11 | B | 1 | True |  | 13.21 | powersave |  |
| presented | 11 | B-js | 1 | True |  | 6.48 | powersave |  |
| presented | 11 | A | 1 | True |  | 5.04 | powersave |  |
| presented | 11 | D | 1 | True |  | 3.34 | powersave |  |
