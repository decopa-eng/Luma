# EV-HOST-156B — actual dual compiler isolated bridge PASS

Exact source `1273cca8c653abe9dbc2e9ccf7450ee7078fe3a6`, tree `942892d7b0751353f0436926147380e240e2c41c`. Standard public runner [52844001628](https://github.com/decopa-eng/Luma/actions/runs/52844001628), both jobs success. Explicit workspace bridge and baseline fixture unchanged from EV156; EV156A only changed one mutation diagnostic expectation and preserved the original aggregate FAIL. Fresh actual isolated GCC and Clang strict C++20 ASan/UBSan tests; source unchanged.

| Profile | Baseline independent processes | Checks | Compiled negative tests |
|---|---:|---:|---:|
| GCC | 2/2 | 5298 | 4/4 |
| Clang | 2/2 | 5298 | 4/4 |

Per process 2649 assertions, four mock transform calls, two initializations, one retirement, 13/14 observations in vendor-partial-failure/post-observation-fault modes. Each profile verifies exact scalar layout, typed alignment mismatch, both input bounds, stale/zero token, reentry, canonical no-write after failure and ordinary scratch wipe. Each mutant compiled and rejected with exact exit 1, intended diagnostic: earlier exact rejection status, exact output component handoff, canonical input unchanged after vendor mutation, idle scratch cleared after rejection. No observed sanitizer diagnostics in mutant rejection logs (runner explicitly checks). Host layout identical to reported MSVC: typed workspace2048 B, bridge2064 B (payload2048 B), align16, owner1072 B. No actual vendor FFT/ESP32 execution, full stream normalization, native memory admission, resource lifecycle, physical or product qualification. The narrower ±8192 envelope and extra workspace prevent automatic promotion.

| Original archive | Job | Bytes | SHA-256 | Git blob |
|---|---:|---:|---|---|
| [Gcc](raw-public-runner-evidence/Luma-EV156A-CI-Host-Gcc-Result-52844001628.zip) | 163584544954 | 4000 | `c4cd9442e5a6bcc48513baea2237cabf896ec5d305c91bab0ba9454e446d5ca6` | `58080c8273599fd2ba07d056d96eb939b18b4fd0` |
| [Clang](raw-public-runner-evidence/Luma-EV156A-CI-Host-Clang-Result-52844001628.zip) | 163584544486 | 3908 | `9864b74b3d3fc8a5124eabbcd70d72a639078040c105c8ae1896a040f256b379` | `b8b20619f230e4610c91260814946122ecb9a595` |

Exact envelopes, archive byte length/SHA, CRC and complete 26 inner manifest hashes (13 each) independently verified; source identity and receipt checked. No physical, runtime or gate closure.
