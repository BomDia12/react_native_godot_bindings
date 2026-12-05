# HUD comparison report

## Comparisons

| Comparison | Measure | Name | Scale | Estimate | 95% interval | Slots | Medians |
|---|---|---|---|---|---|---|---|
| D − B | M1 | p95 frame time (ms) | log ratio | 0.2961 | [0.281, 0.3033] | 12 | D 1.189, B-js 0.8855 |
| D − B | M2 | median frame time (ms) | log ratio | 0.0006916 | [-0.004829, 0.00691] | 12 | D 0.728, B-js 0.726 |
| D − B | M3 | p99 frame time (ms) | log ratio | 0.8697 | [0.8541, 0.8826] | 12 | D 2.683, B-js 1.118 |
| D − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | D 0, B-js 0 |
| D − B | M5 | process CPU ms per second | log ratio | 0.07073 | [0.06666, 0.07584] | 12 | D 61.8, B-js 57.47 |
| D − B | M6 | main-thread CPU ms per second | log ratio | 0.0697 | [0.06337, 0.07623] | 12 | D 47.62, B-js 44.28 |
| D − B | M7 | median input latency (ms) | difference | 1.438 | [1.399, 1.472] | 12 | D 2.567, B-js 1.129 |
| D − B | M8 | peak RSS (bytes) | difference | 3.528e+07 | [3.345e+07, 3.635e+07] | 12 | D 2.651e+08, B-js 2.296e+08 |
| D − B | M9 | startup (ms) | difference | 20 | [0, 50] | 12 | D 745, B-js 710 |
| D − B | M13 | median draw calls per frame | difference | -5 | [-5, -5] | 12 | D 154, B-js 159 |
| C − B | M1 | p95 frame time (ms) | log ratio | 0.2796 | [0.2676, 0.3289] | 12 | C 1.168, B 0.885 |
| C − B | M2 | median frame time (ms) | log ratio | 0.2514 | [0.2482, 0.2555] | 12 | C 0.933, B 0.724 |
| C − B | M3 | p99 frame time (ms) | log ratio | 0.7372 | [0.7271, 0.7453] | 12 | C 2.343, B 1.123 |
| C − B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, B 0 |
| C − B | M5 | process CPU ms per second | log ratio | 0.4072 | [0.3989, 0.4163] | 12 | C 86.34, B 57.46 |
| C − B | M6 | main-thread CPU ms per second | log ratio | 0.138 | [0.1289, 0.1476] | 12 | C 50.86, B 44.22 |
| C − B | M7 | median input latency (ms) | difference | 0.6018 | [0.5755, 0.6255] | 12 | C 1.73, B 1.139 |
| C − B | M8 | peak RSS (bytes) | difference | 4.562e+07 | [4.465e+07, 4.653e+07] | 12 | C 2.684e+08, B 2.227e+08 |
| C − B | M9 | startup (ms) | difference | 17.5 | [-5, 45] | 12 | C 705, B 695 |
| C − B | M13 | median draw calls per frame | difference | -49 | [-49, -49] | 12 | C 110, B 159 |
| D − C, each over its own B | M1 | p95 frame time (ms) | log ratio | 0.008657 | [-0.04156, 0.03182] | 12 | D 1.189, B-js 0.8855, C 1.168, B 0.885 |
| D − C, each over its own B | M2 | median frame time (ms) | log ratio | -0.2514 | [-0.263, -0.2427] | 12 | D 0.728, B-js 0.726, C 0.933, B 0.724 |
| D − C, each over its own B | M3 | p99 frame time (ms) | log ratio | 0.1314 | [0.1127, 0.1542] | 12 | D 2.683, B-js 1.118, C 2.343, B 1.123 |
| D − C, each over its own B | M4 | share of long frames | difference | 0 | [0, 0] | 12 | D 0, B-js 0, C 0, B 0 |
| D − C, each over its own B | M5 | process CPU ms per second | log ratio | -0.3353 | [-0.342, -0.3272] | 12 | D 61.8, B-js 57.47, C 86.34, B 57.46 |
| D − C, each over its own B | M6 | main-thread CPU ms per second | log ratio | -0.06748 | [-0.07336, -0.06084] | 12 | D 47.62, B-js 44.28, C 50.86, B 44.22 |
| D − C, each over its own B | M7 | median input latency (ms) | difference | 0.8396 | [0.7483, 0.8893] | 12 | D 2.567, B-js 1.129, C 1.73, B 1.139 |
| D − C, each over its own B | M8 | peak RSS (bytes) | difference | -1.014e+07 | [-1.233e+07, -8.466e+06] | 12 | D 2.651e+08, B-js 2.296e+08, C 2.684e+08, B 2.227e+08 |
| D − C, each over its own B | M9 | startup (ms) | difference | 7.5 | [-35, 30] | 12 | D 745, B-js 710, C 705, B 695 |
| D − C, each over its own B | M13 | median draw calls per frame | difference | 44 | [44, 44] | 12 | D 154, B-js 159, C 110, B 159 |
| D − A | M1 | p95 frame time (ms) | log ratio | 1.184 | [1.17, 1.198] | 12 | D 1.189, A-js 0.365 |
| D − A | M2 | median frame time (ms) | log ratio | 0.8502 | [0.8441, 0.857] | 12 | D 0.728, A-js 0.3095 |
| D − A | M3 | p99 frame time (ms) | log ratio | 1.887 | [1.869, 1.914] | 12 | D 2.683, A-js 0.405 |
| D − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | D 0, A-js 0 |
| D − A | M5 | process CPU ms per second | log ratio | 0.5547 | [0.5496, 0.5575] | 12 | D 61.8, A-js 35.48 |
| D − A | M6 | main-thread CPU ms per second | log ratio | 0.8275 | [0.8155, 0.8342] | 12 | D 47.62, A-js 20.79 |
| D − A | M8 | peak RSS (bytes) | difference | 6.525e+07 | [6.423e+07, 6.688e+07] | 12 | D 2.651e+08, A-js 2.001e+08 |
| D − A | M9 | startup (ms) | difference | 80 | [55, 100] | 12 | D 745, A-js 660 |
| D − A | M13 | median draw calls per frame | difference | 148 | [148, 148] | 12 | D 154, A-js 6 |
| C − A | M1 | p95 frame time (ms) | log ratio | 1.169 | [1.153, 1.225] | 12 | C 1.168, A 0.3635 |
| C − A | M2 | median frame time (ms) | log ratio | 1.098 | [1.09, 1.108] | 12 | C 0.933, A 0.31 |
| C − A | M3 | p99 frame time (ms) | log ratio | 1.767 | [1.747, 1.785] | 12 | C 2.343, A 0.3995 |
| C − A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | C 0, A 0 |
| C − A | M5 | process CPU ms per second | log ratio | 0.8859 | [0.8715, 0.8947] | 12 | C 86.34, A 35.63 |
| C − A | M6 | main-thread CPU ms per second | log ratio | 0.8886 | [0.877, 0.9] | 12 | C 50.86, A 20.96 |
| C − A | M8 | peak RSS (bytes) | difference | 7.629e+07 | [7.517e+07, 7.731e+07] | 12 | C 2.684e+08, A 1.915e+08 |
| C − A | M9 | startup (ms) | difference | 40 | [15, 90] | 12 | C 705, A 665 |
| C − A | M13 | median draw calls per frame | difference | 104 | [104, 104] | 12 | C 110, A 6 |
| GodotJS template against the module template, A | M1 | p95 frame time (ms) | log ratio | 0.001419 | [-0.01081, 0.01256] | 12 | A-js 0.365, A 0.3635 |
| GodotJS template against the module template, A | M2 | median frame time (ms) | log ratio | 0 | [-0.0112, 0.009616] | 12 | A-js 0.3095, A 0.31 |
| GodotJS template against the module template, A | M3 | p99 frame time (ms) | log ratio | 0.01006 | [-0.01779, 0.03282] | 12 | A-js 0.405, A 0.3995 |
| GodotJS template against the module template, A | M4 | share of long frames | difference | 0 | [0, 0] | 12 | A-js 0, A 0 |
| GodotJS template against the module template, A | M5 | process CPU ms per second | log ratio | -0.003913 | [-0.02062, 0.003082] | 12 | A-js 35.48, A 35.63 |
| GodotJS template against the module template, A | M6 | main-thread CPU ms per second | log ratio | -0.008162 | [-0.025, 0.01244] | 12 | A-js 20.79, A 20.96 |
| GodotJS template against the module template, A | M8 | peak RSS (bytes) | difference | 8.007e+06 | [6.775e+06, 9.153e+06] | 12 | A-js 2.001e+08, A 1.915e+08 |
| GodotJS template against the module template, A | M9 | startup (ms) | difference | -5 | [-20, 15] | 12 | A-js 660, A 665 |
| GodotJS template against the module template, A | M13 | median draw calls per frame | difference | 0 | [0, 0] | 12 | A-js 6, A 6 |

A minus comparison subtracts the second pair's value from the first's in each slot.

## Descriptive measures

```json
{
  "M12": {
    "A": {
      "arm": "A",
      "editor": {
        "sha256": "5785ade524aa573e3e97a75d77553921d91c53bc170f7a922f98ea316fa682fb"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "fc5d546ac772fc48d652edf7951f9616f1d2074abb6437ba17814415421e0028"
      },
      "binary": {
        "bytes": 135589528,
        "sha256": "fc5d546ac772fc48d652edf7951f9616f1d2074abb6437ba17814415421e0028"
      },
      "pck": {
        "bytes": 34456,
        "sha256": "e2b354694ca8debdbfb8327e8b6bbce9a7b976261528c0d3e766f4748953b7a0"
      }
    },
    "B": {
      "arm": "B",
      "editor": {
        "sha256": "5785ade524aa573e3e97a75d77553921d91c53bc170f7a922f98ea316fa682fb"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "fc5d546ac772fc48d652edf7951f9616f1d2074abb6437ba17814415421e0028"
      },
      "binary": {
        "bytes": 135589528,
        "sha256": "fc5d546ac772fc48d652edf7951f9616f1d2074abb6437ba17814415421e0028"
      },
      "pck": {
        "bytes": 34456,
        "sha256": "a8c288561335c488f160d884c91aa1e8023a753926bd1700ce3fd1f6bb67d13a"
      }
    },
    "C": {
      "arm": "C",
      "editor": {
        "sha256": "5785ade524aa573e3e97a75d77553921d91c53bc170f7a922f98ea316fa682fb"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "fc5d546ac772fc48d652edf7951f9616f1d2074abb6437ba17814415421e0028"
      },
      "binary": {
        "bytes": 135589528,
        "sha256": "fc5d546ac772fc48d652edf7951f9616f1d2074abb6437ba17814415421e0028"
      },
      "pck": {
        "bytes": 1005784,
        "sha256": "ddd88f96cc61273c50b8cd3024c7de581e0f53b41529bdcd34aa3cf01d7d5ffa"
      }
    },
    "A-control": {
      "arm": "A",
      "editor": {
        "sha256": "5785ade524aa573e3e97a75d77553921d91c53bc170f7a922f98ea316fa682fb"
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
        "bytes": 34456,
        "sha256": "688f8edd1b050f0229f5dfc965f72eaa138d99cbc76741976abe97af2bfca9d6"
      }
    },
    "check": {
      "arm": "check",
      "editor": {
        "sha256": "5785ade524aa573e3e97a75d77553921d91c53bc170f7a922f98ea316fa682fb"
      },
      "template": {
        "file": "module_template_release.x86_64",
        "sha256": "fc5d546ac772fc48d652edf7951f9616f1d2074abb6437ba17814415421e0028"
      },
      "binary": {
        "bytes": 135589528,
        "sha256": "fc5d546ac772fc48d652edf7951f9616f1d2074abb6437ba17814415421e0028"
      },
      "pck": {
        "bytes": 34456,
        "sha256": "f7b932c11c13f601ae3a9181d5e75b6484b5a08c757cbe9d54370316dc370b73"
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
        "bytes": 34704,
        "sha256": "ff61716d251a1e6fa324578d6cf62bec1f43614fda800c06020b1e1c9ad8a9ca"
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
        "bytes": 34456,
        "sha256": "522818d66718d80b2c25ce2571dd3a1d5e344b3f18ed607f740d51f25f05eca5"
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
        "bytes": 798568,
        "sha256": "576323a3b3f00570d9729ca764749410ed434c71815ce96fd4a18d59507da618"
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
        "bytes": 34456,
        "sha256": "de7216bc5f8f2c6a32cbcf95c8db7fb6dabab07cafba188826afb7b7c9fb5e4c"
      }
    }
  }
}
```

## Runs

| Lane | Slot | Export | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 0.361 | 0.308 | 0.388 |  |  |  |  | 1.91e+08 | 640 | 6 |
| unlimited | 0 | B | 0.873 | 0.722 | 1.102 |  |  |  |  | 2.228e+08 | 680 | 159 |
| unlimited | 0 | D | 1.189 | 0.724 | 2.661 |  |  |  |  | 2.645e+08 | 740 | 154 |
| unlimited | 0 | C | 1.139 | 0.927 | 2.324 |  |  |  |  | 2.683e+08 | 770 | 110 |
| unlimited | 0 | B-js | 0.883 | 0.725 | 1.108 |  |  |  |  | 2.293e+08 | 720 | 159 |
| unlimited | 0 | A-js | 0.369 | 0.31 | 0.405 |  |  |  |  | 2.01e+08 | 690 | 6 |
| unlimited | 1 | B | 0.88 | 0.723 | 1.11 |  |  |  |  | 2.222e+08 | 710 | 159 |
| unlimited | 1 | C | 1.15 | 0.936 | 2.353 |  |  |  |  | 2.684e+08 | 800 | 110 |
| unlimited | 1 | A | 0.369 | 0.316 | 0.425 |  |  |  |  | 1.933e+08 | 620 | 6 |
| unlimited | 1 | A-js | 0.369 | 0.314 | 0.407 |  |  |  |  | 2.023e+08 | 660 | 6 |
| unlimited | 1 | D | 1.189 | 0.73 | 2.679 |  |  |  |  | 2.693e+08 | 790 | 154 |
| unlimited | 1 | B-js | 0.873 | 0.722 | 1.11 |  |  |  |  | 2.353e+08 | 700 | 159 |
| unlimited | 2 | C | 1.296 | 0.934 | 2.348 |  |  |  |  | 2.676e+08 | 690 | 110 |
| unlimited | 2 | A-js | 0.367 | 0.313 | 0.415 |  |  |  |  | 1.994e+08 | 650 | 6 |
| unlimited | 2 | B | 0.88 | 0.719 | 1.125 |  |  |  |  | 2.226e+08 | 710 | 159 |
| unlimited | 2 | B-js | 0.9 | 0.729 | 1.151 |  |  |  |  | 2.292e+08 | 690 | 159 |
| unlimited | 2 | A | 0.362 | 0.311 | 0.396 |  |  |  |  | 1.915e+08 | 650 | 6 |
| unlimited | 2 | D | 1.17 | 0.728 | 2.647 |  |  |  |  | 2.662e+08 | 710 | 154 |
| unlimited | 3 | A-js | 0.366 | 0.314 | 0.401 |  |  |  |  | 2.014e+08 | 660 | 6 |
| unlimited | 3 | B-js | 0.892 | 0.735 | 1.125 |  |  |  |  | 2.293e+08 | 760 | 159 |
| unlimited | 3 | C | 1.166 | 0.928 | 2.329 |  |  |  |  | 2.676e+08 | 710 | 110 |
| unlimited | 3 | D | 1.198 | 0.732 | 2.731 |  |  |  |  | 2.648e+08 | 750 | 154 |
| unlimited | 3 | B | 0.885 | 0.724 | 1.125 |  |  |  |  | 2.228e+08 | 700 | 159 |
| unlimited | 3 | A | 0.354 | 0.304 | 0.388 |  |  |  |  | 1.91e+08 | 680 | 6 |
| unlimited | 4 | B-js | 0.892 | 0.724 | 1.12 |  |  |  |  | 2.293e+08 | 750 | 159 |
| unlimited | 4 | D | 1.215 | 0.725 | 2.687 |  |  |  |  | 2.718e+08 | 750 | 154 |
| unlimited | 4 | A-js | 0.366 | 0.31 | 0.407 |  |  |  |  | 1.988e+08 | 640 | 6 |
| unlimited | 4 | A | 0.364 | 0.312 | 0.399 |  |  |  |  | 1.914e+08 | 670 | 6 |
| unlimited | 4 | C | 1.155 | 0.931 | 2.368 |  |  |  |  | 2.696e+08 | 690 | 110 |
| unlimited | 4 | B | 0.884 | 0.723 | 1.111 |  |  |  |  | 2.218e+08 | 710 | 159 |
| unlimited | 5 | D | 1.183 | 0.723 | 2.686 |  |  |  |  | 2.648e+08 | 720 | 154 |
| unlimited | 5 | A | 0.367 | 0.316 | 0.4 |  |  |  |  | 1.913e+08 | 670 | 6 |
| unlimited | 5 | B-js | 0.881 | 0.726 | 1.11 |  |  |  |  | 2.291e+08 | 700 | 159 |
| unlimited | 5 | B | 0.892 | 0.73 | 1.152 |  |  |  |  | 2.227e+08 | 690 | 159 |
| unlimited | 5 | A-js | 0.364 | 0.309 | 0.408 |  |  |  |  | 1.997e+08 | 670 | 6 |
| unlimited | 5 | C | 1.195 | 0.933 | 2.318 |  |  |  |  | 2.686e+08 | 720 | 110 |
| unlimited | 6 | A-js | 0.357 | 0.309 | 0.391 |  |  |  |  | 1.99e+08 | 640 | 6 |
| unlimited | 6 | B-js | 0.885 | 0.722 | 1.113 |  |  |  |  | 2.292e+08 | 800 | 159 |
| unlimited | 6 | C | 1.307 | 0.937 | 2.37 |  |  |  |  | 2.69e+08 | 730 | 110 |
| unlimited | 6 | D | 1.207 | 0.728 | 2.732 |  |  |  |  | 2.651e+08 | 720 | 154 |
| unlimited | 6 | B | 0.892 | 0.729 | 1.13 |  |  |  |  | 2.233e+08 | 700 | 159 |
| unlimited | 6 | A | 0.356 | 0.307 | 0.388 |  |  |  |  | 1.911e+08 | 660 | 6 |
| unlimited | 7 | B-js | 0.931 | 0.76 | 1.193 |  |  |  |  | 2.399e+08 | 710 | 159 |
| unlimited | 7 | D | 1.214 | 0.728 | 2.734 |  |  |  |  | 2.644e+08 | 750 | 154 |
| unlimited | 7 | A-js | 0.36 | 0.309 | 0.393 |  |  |  |  | 2.015e+08 | 670 | 6 |
| unlimited | 7 | A | 0.368 | 0.309 | 0.42 |  |  |  |  | 1.918e+08 | 660 | 6 |
| unlimited | 7 | C | 1.169 | 0.933 | 2.335 |  |  |  |  | 2.692e+08 | 700 | 110 |
| unlimited | 7 | B | 0.885 | 0.725 | 1.121 |  |  |  |  | 2.226e+08 | 660 | 159 |
| unlimited | 8 | D | 1.193 | 0.738 | 2.664 |  |  |  |  | 2.635e+08 | 740 | 154 |
| unlimited | 8 | A | 0.363 | 0.307 | 0.408 |  |  |  |  | 1.939e+08 | 680 | 6 |
| unlimited | 8 | B-js | 0.886 | 0.726 | 1.134 |  |  |  |  | 2.314e+08 | 730 | 159 |
| unlimited | 8 | B | 0.884 | 0.724 | 1.122 |  |  |  |  | 2.232e+08 | 690 | 159 |
| unlimited | 8 | A-js | 0.36 | 0.307 | 0.405 |  |  |  |  | 2.003e+08 | 660 | 6 |
| unlimited | 8 | C | 1.168 | 0.931 | 2.348 |  |  |  |  | 2.676e+08 | 690 | 110 |
| unlimited | 9 | A | 0.369 | 0.316 | 0.405 |  |  |  |  | 1.914e+08 | 680 | 6 |
| unlimited | 9 | B | 0.898 | 0.732 | 1.133 |  |  |  |  | 2.225e+08 | 670 | 159 |
| unlimited | 9 | D | 1.185 | 0.728 | 2.659 |  |  |  |  | 2.651e+08 | 750 | 154 |
| unlimited | 9 | C | 1.158 | 0.93 | 2.337 |  |  |  |  | 2.679e+08 | 670 | 110 |
| unlimited | 9 | B-js | 0.875 | 0.719 | 1.107 |  |  |  |  | 2.299e+08 | 690 | 159 |
| unlimited | 9 | A-js | 0.369 | 0.309 | 0.424 |  |  |  |  | 1.994e+08 | 660 | 6 |
| unlimited | 10 | B | 0.885 | 0.721 | 1.122 |  |  |  |  | 2.266e+08 | 710 | 159 |
| unlimited | 10 | C | 1.195 | 0.934 | 2.364 |  |  |  |  | 2.683e+08 | 680 | 110 |
| unlimited | 10 | A | 0.373 | 0.316 | 0.412 |  |  |  |  | 1.945e+08 | 700 | 6 |
| unlimited | 10 | A-js | 0.361 | 0.309 | 0.4 |  |  |  |  | 2.001e+08 | 700 | 6 |
| unlimited | 10 | D | 1.164 | 0.723 | 2.627 |  |  |  |  | 2.659e+08 | 720 | 154 |
| unlimited | 10 | B-js | 0.891 | 0.726 | 1.123 |  |  |  |  | 2.311e+08 | 710 | 159 |
| unlimited | 11 | C | 1.171 | 0.935 | 2.331 |  |  |  |  | 2.705e+08 | 710 | 110 |
| unlimited | 11 | A-js | 0.363 | 0.315 | 0.397 |  |  |  |  | 2.002e+08 | 660 | 6 |
| unlimited | 11 | B | 0.89 | 0.728 | 1.123 |  |  |  |  | 2.231e+08 | 680 | 159 |
| unlimited | 11 | B-js | 0.883 | 0.727 | 1.115 |  |  |  |  | 2.303e+08 | 710 | 159 |
| unlimited | 11 | A | 0.359 | 0.309 | 0.391 |  |  |  |  | 1.951e+08 | 660 | 6 |
| unlimited | 11 | D | 1.188 | 0.723 | 2.692 |  |  |  |  | 2.657e+08 | 780 | 154 |
| presented | 0 | A |  |  |  | 0 | 35.46 | 20.87 |  |  |  |  |
| presented | 0 | B |  |  |  | 0 | 57.63 | 44.27 | 1.139 |  |  |  |
| presented | 0 | D |  |  |  | 0 | 61.49 | 47.29 | 2.479 |  |  |  |
| presented | 0 | C |  |  |  | 0 | 86.17 | 50.7 | 1.735 |  |  |  |
| presented | 0 | B-js |  |  |  | 0 | 57.31 | 44.28 | 1.111 |  |  |  |
| presented | 0 | A-js |  |  |  | 0 | 35.3 | 20.53 |  |  |  |  |
| presented | 1 | B |  |  |  | 0 | 57.59 | 44.17 | 1.154 |  |  |  |
| presented | 1 | C |  |  |  | 0 | 92.08 | 53.74 | 2.073 |  |  |  |
| presented | 1 | A |  |  |  | 0 | 36.93 | 21.72 |  |  |  |  |
| presented | 1 | A-js |  |  |  | 0 | 35.48 | 20.71 |  |  |  |  |
| presented | 1 | D |  |  |  | 0 | 61.64 | 47.44 | 2.528 |  |  |  |
| presented | 1 | B-js |  |  |  | 0 | 57.81 | 44.78 | 1.147 |  |  |  |
| presented | 2 | C |  |  |  | 0 | 86.7 | 51.05 | 1.78 |  |  |  |
| presented | 2 | A-js |  |  |  | 0 | 35.63 | 20.87 |  |  |  |  |
| presented | 2 | B |  |  |  | 0 | 57.48 | 44.45 | 1.167 |  |  |  |
| presented | 2 | B-js |  |  |  | 0 | 57.46 | 44.1 | 1.17 |  |  |  |
| presented | 2 | A |  |  |  | 0 | 35.63 | 21.04 |  |  |  |  |
| presented | 2 | D |  |  |  | 0 | 61.66 | 47.12 | 2.508 |  |  |  |
| presented | 3 | A-js |  |  |  | 0 | 35.46 | 20.87 |  |  |  |  |
| presented | 3 | B-js |  |  |  | 0 | 57.46 | 44.27 | 1.131 |  |  |  |
| presented | 3 | C |  |  |  | 0 | 86.32 | 50.85 | 1.723 |  |  |  |
| presented | 3 | D |  |  |  | 0 | 61.82 | 47.62 | 2.626 |  |  |  |
| presented | 3 | B |  |  |  | 0 | 57.15 | 44.11 | 1.095 |  |  |  |
| presented | 3 | A |  |  |  | 0 | 36.94 | 21.56 |  |  |  |  |
| presented | 4 | B-js |  |  |  | 0 | 58.16 | 44.96 | 1.147 |  |  |  |
| presented | 4 | D |  |  |  | 0 | 61.81 | 47.44 | 2.565 |  |  |  |
| presented | 4 | A-js |  |  |  | 0 | 35.29 | 20.87 |  |  |  |  |
| presented | 4 | A |  |  |  | 0 | 35.3 | 20.7 |  |  |  |  |
| presented | 4 | C |  |  |  | 0 | 86.36 | 50.71 | 1.744 |  |  |  |
| presented | 4 | B |  |  |  | 0 | 57.65 | 44.61 | 1.139 |  |  |  |
| presented | 5 | D |  |  |  | 0 | 61.96 | 47.93 | 2.57 |  |  |  |
| presented | 5 | A |  |  |  | 0 | 35.97 | 21.04 |  |  |  |  |
| presented | 5 | B-js |  |  |  | 0 | 57.31 | 44.28 | 1.113 |  |  |  |
| presented | 5 | B |  |  |  | 0 | 57.18 | 43.97 | 1.119 |  |  |  |
| presented | 5 | A-js |  |  |  | 0 | 35.48 | 20.71 |  |  |  |  |
| presented | 5 | C |  |  |  | 0 | 86.84 | 50.87 | 1.726 |  |  |  |
| presented | 6 | A-js |  |  |  | 0 | 35.46 | 20.53 |  |  |  |  |
| presented | 6 | B-js |  |  |  | 0 | 57.48 | 44.28 | 1.127 |  |  |  |
| presented | 6 | C |  |  |  | 0 | 85.98 | 50.52 | 1.722 |  |  |  |
| presented | 6 | D |  |  |  | 0 | 61.65 | 47.38 | 2.619 |  |  |  |
| presented | 6 | B |  |  |  | 0 | 57.45 | 44.42 | 1.137 |  |  |  |
| presented | 6 | A |  |  |  | 0 | 36.52 | 21.41 |  |  |  |  |
| presented | 7 | B-js |  |  |  | 0 | 57.81 | 44.28 | 1.107 |  |  |  |
| presented | 7 | D |  |  |  | 0 | 61.75 | 47.67 | 2.55 |  |  |  |
| presented | 7 | A-js |  |  |  | 0 | 35.31 | 20.71 |  |  |  |  |
| presented | 7 | A |  |  |  | 0 | 35.41 | 20.88 |  |  |  |  |
| presented | 7 | C |  |  |  | 0 | 85.74 | 50.48 | 1.718 |  |  |  |
| presented | 7 | B |  |  |  | 0 | 57.13 | 43.93 | 1.136 |  |  |  |
| presented | 8 | D |  |  |  | 0 | 61.99 | 47.89 | 2.55 |  |  |  |
| presented | 8 | A |  |  |  | 0 | 35.3 | 20.53 |  |  |  |  |
| presented | 8 | B-js |  |  |  | 0 | 57.4 | 44.16 | 1.102 |  |  |  |
| presented | 8 | B |  |  |  | 0 | 59.2 | 45.49 | 1.228 |  |  |  |
| presented | 8 | A-js |  |  |  | 0 | 37.64 | 22.08 |  |  |  |  |
| presented | 8 | C |  |  |  | 0 | 86.84 | 51.2 | 1.736 |  |  |  |
| presented | 9 | A |  |  |  | 0 | 35.47 | 20.7 |  |  |  |  |
| presented | 9 | B |  |  |  | 0 | 58.12 | 44.92 | 1.139 |  |  |  |
| presented | 9 | D |  |  |  | 0 | 61.8 | 47.71 | 2.629 |  |  |  |
| presented | 9 | C |  |  |  | 0 | 86.15 | 51.02 | 1.706 |  |  |  |
| presented | 9 | B-js |  |  |  | 0 | 57.83 | 44.63 | 1.131 |  |  |  |
| presented | 9 | A-js |  |  |  | 0 | 35.48 | 20.71 |  |  |  |  |
| presented | 10 | B |  |  |  | 0 | 57.3 | 44.1 | 1.14 |  |  |  |
| presented | 10 | C |  |  |  | 0 | 85.67 | 50.7 | 1.74 |  |  |  |
| presented | 10 | A |  |  |  | 0 | 35.64 | 21.05 |  |  |  |  |
| presented | 10 | A-js |  |  |  | 0 | 35.63 | 21.04 |  |  |  |  |
| presented | 10 | D |  |  |  | 0 | 61.82 | 47.62 | 2.571 |  |  |  |
| presented | 10 | B-js |  |  |  | 0 | 57.5 | 44.46 | 1.151 |  |  |  |
| presented | 11 | C |  |  |  | 0 | 86.48 | 51.02 | 1.716 |  |  |  |
| presented | 11 | A-js |  |  |  | 0 | 35.84 | 21.06 |  |  |  |  |
| presented | 11 | B |  |  |  | 0 | 57.13 | 43.93 | 1.093 |  |  |  |
| presented | 11 | B-js |  |  |  | 0 | 57.4 | 44.33 | 1.122 |  |  |  |
| presented | 11 | A |  |  |  | 0 | 35.62 | 20.7 |  |  |  |  |
| presented | 11 | D |  |  |  | 0 | 62.66 | 48.29 | 2.593 |  |  |  |

## Attempts

| Lane | Slot | Export | Attempt | Valid | Reason | Load | Governor | Temperature |
|---|---|---|---|---|---|---|---|---|
| unlimited | 0 | A | 1 | True |  | 1.74 | powersave |  |
| unlimited | 0 | B | 1 | True |  | 1.76 | powersave |  |
| unlimited | 0 | D | 1 | True |  | 1.78 | powersave |  |
| unlimited | 0 | C | 1 | True |  | 1.78 | powersave |  |
| unlimited | 0 | B-js | 1 | True |  | 1.66 | powersave |  |
| unlimited | 0 | A-js | 1 | True |  | 1.66 | powersave |  |
| unlimited | 1 | B | 1 | True |  | 1.69 | powersave |  |
| unlimited | 1 | C | 1 | True |  | 1.63 | powersave |  |
| unlimited | 1 | A | 1 | True |  | 1.58 | powersave |  |
| unlimited | 1 | A-js | 1 | True |  | 1.62 | powersave |  |
| unlimited | 1 | D | 1 | True |  | 1.62 | powersave |  |
| unlimited | 1 | B-js | 1 | True |  | 1.49 | powersave |  |
| unlimited | 2 | C | 1 | True |  | 1.45 | powersave |  |
| unlimited | 2 | A-js | 1 | True |  | 1.57 | powersave |  |
| unlimited | 2 | B | 1 | True |  | 1.61 | powersave |  |
| unlimited | 2 | B-js | 1 | True |  | 1.56 | powersave |  |
| unlimited | 2 | A | 1 | True |  | 1.59 | powersave |  |
| unlimited | 2 | D | 1 | True |  | 1.59 | powersave |  |
| unlimited | 3 | A-js | 1 | True |  | 1.55 | powersave |  |
| unlimited | 3 | B-js | 1 | True |  | 1.50 | powersave |  |
| unlimited | 3 | C | 1 | True |  | 1.54 | powersave |  |
| unlimited | 3 | D | 1 | True |  | 1.50 | powersave |  |
| unlimited | 3 | B | 1 | True |  | 1.46 | powersave |  |
| unlimited | 3 | A | 1 | True |  | 1.42 | powersave |  |
| unlimited | 4 | B-js | 1 | True |  | 1.42 | powersave |  |
| unlimited | 4 | D | 1 | True |  | 1.39 | powersave |  |
| unlimited | 4 | A-js | 1 | True |  | 1.44 | powersave |  |
| unlimited | 4 | A | 1 | True |  | 1.40 | powersave |  |
| unlimited | 4 | C | 1 | True |  | 1.40 | powersave |  |
| unlimited | 4 | B | 1 | True |  | 1.45 | powersave |  |
| unlimited | 5 | D | 1 | True |  | 1.41 | powersave |  |
| unlimited | 5 | A | 1 | True |  | 1.38 | powersave |  |
| unlimited | 5 | B-js | 1 | True |  | 1.35 | powersave |  |
| unlimited | 5 | B | 1 | True |  | 1.32 | powersave |  |
| unlimited | 5 | A-js | 1 | True |  | 1.32 | powersave |  |
| unlimited | 5 | C | 1 | True |  | 1.29 | powersave |  |
| unlimited | 6 | A-js | 1 | True |  | 1.27 | powersave |  |
| unlimited | 6 | B-js | 1 | True |  | 1.33 | powersave |  |
| unlimited | 6 | C | 1 | True |  | 1.38 | powersave |  |
| unlimited | 6 | D | 1 | True |  | 1.35 | powersave |  |
| unlimited | 6 | B | 1 | True |  | 1.32 | powersave |  |
| unlimited | 6 | A | 1 | True |  | 1.38 | powersave |  |
| unlimited | 7 | B-js | 1 | True |  | 1.38 | powersave |  |
| unlimited | 7 | D | 1 | True |  | 1.35 | powersave |  |
| unlimited | 7 | A-js | 1 | True |  | 1.32 | powersave |  |
| unlimited | 7 | A | 1 | True |  | 1.29 | powersave |  |
| unlimited | 7 | C | 1 | True |  | 1.29 | powersave |  |
| unlimited | 7 | B | 1 | True |  | 1.27 | powersave |  |
| unlimited | 8 | D | 1 | True |  | 1.25 | powersave |  |
| unlimited | 8 | A | 1 | True |  | 1.23 | powersave |  |
| unlimited | 8 | B-js | 1 | True |  | 1.21 | powersave |  |
| unlimited | 8 | B | 1 | True |  | 1.19 | powersave |  |
| unlimited | 8 | A-js | 1 | True |  | 1.18 | powersave |  |
| unlimited | 8 | C | 1 | True |  | 1.18 | powersave |  |
| unlimited | 9 | A | 1 | True |  | 1.16 | powersave |  |
| unlimited | 9 | B | 1 | True |  | 1.15 | powersave |  |
| unlimited | 9 | D | 1 | True |  | 1.14 | powersave |  |
| unlimited | 9 | C | 1 | True |  | 1.13 | powersave |  |
| unlimited | 9 | B-js | 1 | True |  | 1.12 | powersave |  |
| unlimited | 9 | A-js | 1 | True |  | 1.11 | powersave |  |
| unlimited | 10 | B | 1 | True |  | 1.11 | powersave |  |
| unlimited | 10 | C | 1 | True |  | 1.18 | powersave |  |
| unlimited | 10 | A | 1 | True |  | 1.16 | powersave |  |
| unlimited | 10 | A-js | 1 | True |  | 1.31 | powersave |  |
| unlimited | 10 | D | 1 | True |  | 1.31 | powersave |  |
| unlimited | 10 | B-js | 1 | True |  | 1.29 | powersave |  |
| unlimited | 11 | C | 1 | True |  | 1.42 | powersave |  |
| unlimited | 11 | A-js | 1 | True |  | 1.47 | powersave |  |
| unlimited | 11 | B | 1 | True |  | 1.43 | powersave |  |
| unlimited | 11 | B-js | 1 | True |  | 1.40 | powersave |  |
| unlimited | 11 | A | 1 | True |  | 1.36 | powersave |  |
| unlimited | 11 | D | 1 | True |  | 1.36 | powersave |  |
| presented | 0 | A | 1 | True |  | 0.43 | powersave |  |
| presented | 0 | B | 1 | True |  | 0.37 | powersave |  |
| presented | 0 | D | 1 | True |  | 0.48 | powersave |  |
| presented | 0 | C | 1 | True |  | 0.42 | powersave |  |
| presented | 0 | B-js | 1 | True |  | 0.51 | powersave |  |
| presented | 0 | A-js | 1 | True |  | 0.29 | powersave |  |
| presented | 1 | B | 1 | True |  | 0.13 | powersave |  |
| presented | 1 | C | 1 | True |  | 0.23 | powersave |  |
| presented | 1 | A | 1 | True |  | 0.96 | powersave |  |
| presented | 1 | A-js | 1 | True |  | 0.94 | powersave |  |
| presented | 1 | D | 1 | True |  | 0.56 | powersave |  |
| presented | 1 | B-js | 1 | True |  | 0.31 | powersave |  |
| presented | 2 | C | 1 | True |  | 0.29 | powersave |  |
| presented | 2 | A-js | 1 | True |  | 0.54 | powersave |  |
| presented | 2 | B | 1 | True |  | 0.32 | powersave |  |
| presented | 2 | B-js | 1 | True |  | 0.44 | powersave |  |
| presented | 2 | A | 1 | True |  | 0.45 | powersave |  |
| presented | 2 | D | 1 | True |  | 0.32 | powersave |  |
| presented | 3 | A-js | 1 | True |  | 0.22 | powersave |  |
| presented | 3 | B-js | 1 | True |  | 0.30 | powersave |  |
| presented | 3 | C | 1 | True |  | 0.40 | powersave |  |
| presented | 3 | D | 1 | True |  | 0.43 | powersave |  |
| presented | 3 | B | 1 | True |  | 0.42 | powersave |  |
| presented | 3 | A | 1 | True |  | 0.19 | powersave |  |
| presented | 4 | B-js | 1 | True |  | 0.70 | powersave |  |
| presented | 4 | D | 1 | True |  | 0.83 | powersave |  |
| presented | 4 | A-js | 1 | True |  | 0.33 | powersave |  |
| presented | 4 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 4 | C | 1 | True |  | 0.33 | powersave |  |
| presented | 4 | B | 1 | True |  | 0.24 | powersave |  |
| presented | 5 | D | 1 | True |  | 0.27 | powersave |  |
| presented | 5 | A | 1 | True |  | 0.25 | powersave |  |
| presented | 5 | B-js | 1 | True |  | 0.14 | powersave |  |
| presented | 5 | B | 1 | True |  | 0.19 | powersave |  |
| presented | 5 | A-js | 1 | True |  | 0.23 | powersave |  |
| presented | 5 | C | 1 | True |  | 0.23 | powersave |  |
| presented | 6 | A-js | 1 | True |  | 0.47 | powersave |  |
| presented | 6 | B-js | 1 | True |  | 0.24 | powersave |  |
| presented | 6 | C | 1 | True |  | 0.12 | powersave |  |
| presented | 6 | D | 1 | True |  | 0.48 | powersave |  |
| presented | 6 | B | 1 | True |  | 0.43 | powersave |  |
| presented | 6 | A | 1 | True |  | 0.39 | powersave |  |
| presented | 7 | B-js | 1 | True |  | 0.44 | powersave |  |
| presented | 7 | D | 1 | True |  | 0.32 | powersave |  |
| presented | 7 | A-js | 1 | True |  | 0.19 | powersave |  |
| presented | 7 | A | 1 | True |  | 0.17 | powersave |  |
| presented | 7 | C | 1 | True |  | 0.13 | powersave |  |
| presented | 7 | B | 1 | True |  | 0.16 | powersave |  |
| presented | 8 | D | 1 | True |  | 0.17 | powersave |  |
| presented | 8 | A | 1 | True |  | 0.31 | powersave |  |
| presented | 8 | B-js | 1 | True |  | 0.23 | powersave |  |
| presented | 8 | B | 1 | True |  | 0.30 | powersave |  |
| presented | 8 | A-js | 1 | True |  | 0.67 | powersave |  |
| presented | 8 | C | 1 | True |  | 1.00 | powersave |  |
| presented | 9 | A | 1 | True |  | 0.49 | powersave |  |
| presented | 9 | B | 1 | True |  | 0.31 | powersave |  |
| presented | 9 | D | 1 | True |  | 0.30 | powersave |  |
| presented | 9 | C | 1 | True |  | 0.29 | powersave |  |
| presented | 9 | B-js | 1 | True |  | 0.41 | powersave |  |
| presented | 9 | A-js | 1 | True |  | 0.18 | powersave |  |
| presented | 10 | B | 1 | True |  | 0.33 | powersave |  |
| presented | 10 | C | 1 | True |  | 0.40 | powersave |  |
| presented | 10 | A | 1 | True |  | 0.34 | powersave |  |
| presented | 10 | A-js | 1 | True |  | 0.18 | powersave |  |
| presented | 10 | D | 1 | True |  | 0.16 | powersave |  |
| presented | 10 | B-js | 1 | True |  | 0.12 | powersave |  |
| presented | 11 | C | 1 | True |  | 0.23 | powersave |  |
| presented | 11 | A-js | 1 | True |  | 0.28 | powersave |  |
| presented | 11 | B | 1 | True |  | 0.35 | powersave |  |
| presented | 11 | B-js | 1 | True |  | 0.12 | powersave |  |
| presented | 11 | A | 1 | True |  | 0.18 | powersave |  |
| presented | 11 | D | 1 | True |  | 0.19 | powersave |  |
