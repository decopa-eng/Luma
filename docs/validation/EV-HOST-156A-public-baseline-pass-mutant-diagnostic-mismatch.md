# EV-HOST-156A — actual baseline PASS; mutation oracle diagnostic mismatch FAIL

Exact candidate `70abf5f8fb151e182baa9ec763e1f3ee1da0c2b9`, tree `e2740c6ded7cdb356988fd6db28c70f1a8273935`. Free standard public runner [52843573841](https://github.com/decopa-eng/Luma/actions/runs/52843573841); both jobs overall FAIL. Source unchanged. Actual baseline compiled C++20 with strict warnings/ASan/UBSan, vendor-failure and post-observation synthetic scenarios independently PASS per GCC and Clang: 2649 checks per process, four transform callbacks, two opens, one retirement, 13/14 observations; host workspace 2048 B, bridge 2064 B, alignment16, payload2048, owner1072. No actual vendor FFT or native runtime. First compiled mutant was actually rejected with exact exit 1 and diagnostic "exact rejection status" (wrong real-field source eliminates out-of-envelope input before the typed-copy ordering assertion). Harness expected a later ordering diagnostic and consequently rejected its own aggregate receipt. No remaining three mutants ran. Preserve original FAIL, do not claim complete mutation test PASS. Correction adjusts ONLY the expected diagnostic to the earlier actual meaningful rejection, no bridge/test baseline relaxation or production change. Fresh public rerun requested.

| Original archive | Job | Bytes | SHA-256 | Git blob |
|---|---:|---:|---|---|
| [Gcc](raw-public-runner-evidence/Luma-EV156-CI-Host-Gcc-Result-52843573841.zip) | 163583090326 | 2684 | `00dc7af8434942778496137e252420ca17df55cc45570caaab00faee924fba07` | `68c20878ceced2a94fd3fafd0440d96748d2152c` |
| [Clang](raw-public-runner-evidence/Luma-EV156-CI-Host-Clang-Result-52843573841.zip) | 163583089864 | 2592 | `2363ae32dea7d7494d25da5657691d450db210c86ad4408f970a1604fd2f8ffe` | `9711c469c7a629101b41087d6457a68176e8a43d` |

Independent exact transport size/hash, CRC and complete seven inner hashes each verified. No SDK, product, board or DSP numerical admission.
