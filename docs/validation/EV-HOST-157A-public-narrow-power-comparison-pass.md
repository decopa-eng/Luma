# EV-HOST-157A — actual paired baseline/narrow candidate host comparison

Exact source `669fe41094a26a7f04431fb0b2e0a754ff3f24ab`, tree `0d65406c2b7ca525ee5fe343aebd1f8a365f8688`, baseline `4bdd48447b079c585929e764e13e750cf45fd61c` tree `b6ae17e609e00558a1d333c191a28bce2f53ef1e`. Free standard public runner [52845014140](https://github.com/decopa-eng/Luma/actions/runs/52845014140), job 163587962033 success. Exact source identities unchanged. Actual Ubuntu x86_64 GCC13.3.0 and Clang18.1.3, AMD EPYC 7763 host, 4 logical runner CPUs. Baseline and candidate strict C++20 ASan/UBSan unit PASS in both compilers (four runs), 65536 cap cases, 1481 effect pixels, 1024 heterogeneous exact oracle cases, four additional overflow groups and **two positive sum boundary cases** per run. All 27 workload checksum pairs per compiler equal over five alternating pairs plus warm runs. Not a mutation test nor native execution.

| Host compiler | Evaluate .text (baseline→candidate) | Evaluate static stack | Median of 27 paired median timing ratios (candidate/baseline) | Range across case medians | Cases with smaller median |
|---|---|---|---:|---|---:|
| GCC | 860→828 B | 240→240 B | 0.9962 | 0.9230–1.0040 | 20/27 |
| Clang | 927→897 B | 48→48 B | 0.9933 | 0.9023–1.0282 | 23/27 |

Host 300-pixel one-port estimate paired median ratio GCC0.9487, Clang0.9912; actual limiting 0.9934 and 1.0015. 1000-pixel two-port estimate ratio GCC0.9230, Clang0.9933. Some per-pair ranges include slower measurements. These are host-only timings, generally small and runner-noise exposed; no demonstrated target speedup. Reported total object sections GCC4059→4027 and Clang3919→3889 B; static host stack unchanged per compared entries. No primary header adoption. Further isolated Xtensa object comparison requested (no target runtime claim), mutation fixture compatibility still required before adoption.

Original [runner archive](raw-public-runner-evidence/Luma-EV157-CI-Power-Narrow-Result-52845014140.zip) 83770 B SHA-256 `76a28885b1d0d49187a8713d92dea64169cf40fdc8ac973b5eb00984b8dd323b`, Git blob `9936030d39f45635f9f8d5b2204011db27d2f8b5`. Exact envelope, CRC, complete 51 inner SHA-256 entries, receipt and metadata verified locally. No firmware binary, HIL, target clock, physical or product qualification.
