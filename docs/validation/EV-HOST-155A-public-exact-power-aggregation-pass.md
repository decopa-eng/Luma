# EV-HOST-155A — actual dual compiler exact power aggregation regression PASS

Source `4bdd48447b079c585929e764e13e750cf45fd61c`, tree `b6ae17e609e00558a1d333c191a28bce2f53ef1e`. Free standard public runner [52842621067](https://github.com/decopa-eng/Luma/actions/runs/52842621067). Both jobs completed success. Actual C++20 focused build with ASan/UBSan and explicit leak detection; exact tracked source verified unchanged, receipt scopes HOST_EXECUTION only. Mutation compiler fixtures preserve their established strict flags.

| Profile | CTest selected | Code/cap combinations | Effect pixels | Heterogeneous oracle | Added overflow groups | Power mutants/probes |
|---|---:|---:|---:|---:|---:|---:|
| GCC | 13/13 | 65536 | 1481 | 1024 | 4 | 8+2 |
| Clang | 13/13 | 65536 | 1481 | 1024 | 4 | 8+2 |

No observed address sanitizer or UBSan runtime error strings in CTest logs. Tests exact power/checked overflow and existing color, effect, pacing, output coordinator, leased owner, runtime scheduling and root regression; all three actual Node reference/operational/plan checks exit 0 in both profiles. No product hardware observations. Independent reconstruction and complete ZIP CRC and SHA-256 manifest verification (10 inner entries per archive); exact receipt identity, source unchanged, CTest selected result and numeric test output confirmed.

| Original public runner archive | Job | Bytes | SHA-256 | Git blob |
|---|---:|---:|---|---|
| [Gcc](raw-public-runner-evidence/Luma-EV155-CI-Host-Gcc-Result-52842621067.zip) | 163579842521 | 7890 | `197b90d0552f099fcec35208feeb537c7780236d61f9606663a26c25d93e9a88` | `c853edfc3ca9ec6e0322d860a387078a403ba4a5` |
| [Clang](raw-public-runner-evidence/Luma-EV155-CI-Host-Clang-Result-52842621067.zip) | 163579842277 | 7809 | `45093322e2b27229e9384063e27a9f690c15d2772263598d420a8c071b7c6bd3` | `dba110565a59d6c339449b85fc87c9d55adacaf7` |

The actual weighted coefficient operation count is reduced structurally from 3 per pixel to 3 per port per evaluation; no measured Xtensa performance claim. Full later-revision GCC/Clang and exact native compile/link requested in the separate workflow added by this evidence commit; neither is claimed PASS yet. No target execution/flash, physical safety or product qualification; no requirement, risk or dependency promotion.
