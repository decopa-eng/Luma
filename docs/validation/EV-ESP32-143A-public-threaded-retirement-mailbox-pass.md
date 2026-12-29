# EV-ESP32-143A — actual threaded portable MQTT retirement mailbox selected host/native parse PASS
2026-12-29. Exact candidate `e49dee4924f2bbebceb1fee51254144b545b5c5c`, tree `2f0bf4e6fc50f6be1af60aba994fef2751db8415`. Actual standard public [run 52609169030](https://github.com/decopa-eng/Luma/actions/runs/52609169030), all three jobs success.

GCC13.3 job162794638151 and Clang18.1.3 job162794637590 each 13/13 selected CTest, 92/92 configured sanitizer compile DB rows, 5426 actual mailbox checks, 128 real 3-step host worker sessions (synthetic native operations), 256 actual close/claim races each. Both sanitized runs happened to observe 256 claim-wins/0 close-wins; deterministic direct close-before-claim covered. Independent compiled mutant baseline observed GCC253/3 and Clang255/1, demonstrating both actual race orderings without demanding nondeterministic scheduling. Each 12/12 new compiled source mutants rejected; adjacent 567/19 native retirement and 136/10 callback-session checks/mutants retained. Blocked worker gate deadline test retained late receipt and quarantined without release. Host mailbox sizeof56 B each. ASan+UBSan configured, leak detection requested; not TSan or native timing proof.

Actual native job162794638095 selected native-increment16/16 required steps PASS (full-host step explicitly NOT RUN). Default unsigned ESP32 app149472 B/boot25904 B, exact header inventory94 including mailbox SHA-256 `add98d887dd0bcba6afa8760d43b324ec41c1bbd59562ba004e98277cd69024c`; native parse/build/guard/direct edges/symbols only. Does not prove instantiated mailbox target instructions, RTOS task or actual SDK call/detachment. No resource release, physical, broker, HIL or product approval.

Original numbered envelope sequence, size+outer SHA-256, CRC and complete inner membership/hashes checked (7+7+34=48).
| ZIP | Bytes | SHA-256 | Library |
|---|---:|---|---|
| Luma-EV143-CI-Probe-GCC-Result-52609169030.zip | 11032 | `cec1ae567eb270e4c38aa7ddd26f6f90d22d12daf5ccb3b7cbf89069e8f36408` | `libfile_6a7dfd5644848191a217a95cc7339ba1` |
| Luma-EV143-CI-Probe-Clang-Result-52609169030.zip | 10953 | `da750e1aa81a28e2966942a2d77ce002cd0ecd45c987f2ab64e3cd5e8129b0cb` | `libfile_2af596d2765c8191959e598925a156f5` |
| Luma-EV143-CI-Native-Result-52609169030.zip | 49033 | `1b1c0b6253b876c8c6ef894c51c3701b8b0aa53bd70173da7c8002968be41385` | `libfile_d5135d6120388191b79efe468bca3945` |

B02/B07/B09 remain OPEN, later full host remains pending. EV140B actual full split preserved.
