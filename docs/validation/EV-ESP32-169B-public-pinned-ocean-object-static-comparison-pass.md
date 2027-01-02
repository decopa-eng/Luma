# EV-ESP32-169B — exact pinned target object static comparison PASS, no adoption

2027-01-01. Actual [public run 53168464558](https://github.com/decopa-eng/Luma/actions/runs/53168464558), job 164644831885 **PASS**. Exact retry source `3b7d93aba6a1aba334fc1b80ba893f7b6ad8199b` tree `c5eec0d3cfde84c3c1b5361ec059c2f4e1e5545b`. [Raw receipt ZIP](artifacts/EV-ESP32-169B-CI-Ocean-Object-Result-53168464558.zip) 25440 B SHA-256 `1606c0144ffee584a86f019092f415a3fd8e846b3c62f6dfc69af5e9523cb616`, Git blob `8ba5d7fe91567c3cf173785f638dcb4a472661b2`. Whole transport ordered chunks, size/hash, CRC, 29 inner hashes verified. 24 real recorded successful command steps, Linux synthetic parser fixtures 12/12 PASS, both exact first-party compiler dependency lists match pinned source paths (Basic 8 headers, Ocean 7 headers, plus respective probe). EV169A FAIL retained; exact pinned header include selection now witnessed, rejected original dependency list unavailable. Source trees unchanged. SDK `051e4c4eb20346e043cdd47bc388fde75ff8af63` tree `798452144f9675ca32cd3700eac2f0b961da279a`, GNU15.2.0 compiler hash `f556eb8b42ff8c0bb748243afa391a216b3482b7d3724e5c2aa6870952b76b74`. Probe SHA-256 `e41d3e949ef653103c3415d3b0e59aeda0dbdec4fa9a40a2b206699596451789`; parser SHA-256 `cfa53a41056422ab827d51c1431dcf8741e51779046307cecd32a21c9e84cee6`.

| Isolated relocatable ESP32 Xtensa C++20/-Os | Basic prepared | Ocean prepared | Ocean−Basic |
|---|---:|---:|---:|
| Prepared object extent (B) | 196 | 92 | -104 |
| Selected .text (B) | 1199 | 733 | -466 |
| Selected .literal (B) | 124 | 72 | -52 |
| Selected .rodata excl. own 40 B layout witness (B) | 512 | 0 | -512 |
| Selected .data/.bss (B) | 0/0 | 0/0 | 0/0 |
| Selected code/literal/rodata excl. witness (B) | 1835 | 805 | -1030 |
| Digest wrapper per-function compiler static .su (B) | 112 | 96 | -16 |
| Matching 64-bit division/modulo helper relocations | 10 | 14 | +4 |
| Relocatable object file (B; not linked flash) | 9948 | 6048 | -3900 |

Both layouts align 4, mapping 20 B/4, palette 68 B/4, pointers 4 B. Basic 6 .su rows, Ocean 4. Both undefined symbol sets exactly __udivdi3 and __umoddi3. Basic digest object SHA-256 `4c3c8cdedf2ff37acb7c77c56a21466810bdcef35028f355483c7a65a4059f04`; Ocean `3577f4e2877e9b51c2831a98bd333428d243fa66c88234ee9bfa5e53dd983e98`.

**Tradeoff:** Ocean's lower isolated static extent and wrapper are encouraging but the Basic reference dispatches different semantic workloads and can retain optional second-scene storage; it is NOT gradient-only or a measure of production incremental cost. More matching helper relocations are not actual calls or timing. No final linked image, simultaneous RAM, peak/task stack, target execution, render cadence, optical or product proof. No production registry/adoption. WP06 partial, EV166A host numerics and EV162C baseline-retained decision preserved. No physical/flash/release authorization.
