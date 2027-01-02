# EV-ESP32-135CA — Actual exact SDK profile bundle PASS; strict one-switch FAIL retained

2026-12-29 · standard public Ubuntu24 GitHub run [52538356773](https://github.com/decopa-eng/Luma/actions/runs/52538356773) job [162549379703](https://github.com/decopa-eng/Luma/actions/runs/52538356773/job/162549379703), exact source `e5b5fd5138e86c46d904c3944246742011642894` tree `849ed8643a9b84c4599ad4dae11dabe6910ca480`. SDK commit 051e4c4eb20346e043cdd47bc388fde75ff8af63/tree798452144f9675ca32cd3700eac2f0b961da279a. Separate GCC and Clang full host jobs still in progress at this harvest.

Actual job concluded success, **5/5 selected steps PASS**: 16 batch, 20 optimization, 15 profile fixtures, 21/21 real build boundary negatives and both native builds/comparison. Original bounded public ZIP 80,192 B SHA256 `8e0086354e7000c3972824b0347613bf5517a249f3604c07482714c3f7d6e029`; extracted from 53 numbered log chunks, 19 entries, CRC and all 18 manifest hashes/lengths independently verified. Report 145,297 B SHA256 `d6e42845f2c01e31ef9d36e086933dcb52bbc0308e5fd946db87530c88415d15`; summary SHA256 `280422ed3f416141e11f42e6857031b320967ba01eb66252ad7824854c404880`. Original archive preserved as Luma-EV135C-CI-Optimization-Result-52538356773.zip.

| Observation | Size | Performance |
|---|---:|---:|
| Native build steps (app + boot) | 528/528 +143/143 | 528/528 +143/143 |
| Native structural audit | PASS | PASS |
| Unsigned app BIN bytes | 123696 | 132752 |
| Bootloader BIN bytes | 25856 | 25856 |
| Direct archive inventory | 44 | 44 |
| Observed build wall seconds | 31.461 | 29.573 |
| Exact raw argv count per selected TU | 196 | 195 |
| Legacy strict projected argv | 196 | 194 |
| Exact SDK policy projected argv | 194 | 194 |

App +9,056 bytes (+7.321%); boot hash equal `0c5d193112805165b47afbacaccc4848e859a0958d167613e4d7483e45f754b7`. Audit receipt size5866 B SHA256 `a73bfd484599172780810c336d6939a298a66e594a7a172ecc8855dd75043a9b`, performance5907 B `1ddc28b2c58e9918d2ac0f54d1addedbe97416684aacaa616ff22e8ea48f6bf1`. Both raw audit/log digests recomputed.

Actual full expanded argv from both first-party rows independently reconstructed: each size row contains exactly one contiguous `-Os -freorder-blocks -mno-target-align` at zero-based index108, each performance row exactly `-O2` at index109 with one explicit performance marker; no size extras. Independently compare literal ordered lists after replacing only the exact triple with -O2, removing only that single performance marker and projecting respective build root: **194/194 tokens equal on each of two TUs**, including unchanged -fno-jump-tables and -fno-tree-switch-conversion. Recomputed strict projections 196 versus194: FALSE/FAIL. Exact pinned SDK policy-source proof and all six other controls true; only two choices + two aliases differ in config; normalized headers/specs/link response/structure/epoch/archive inventory equal. **SDK profile-bundle comparison PASS; isolated single-switch comparison FAIL**. No broad normalization, no runtime/timing or full toolchain/package equivalence, signed/padded size gate NOT RUN, no promotion. App byte-size repeat does not establish equal binaries across different source commits (43/44 archives equal against each corresponding EV135B profile; source-dependent hashes differ). Existing default -Os retained.

Public job used no paid runner or artifact storage. Native build only, no flash/physical/HIL/network runtime/product/license/release claims. B02/B07/B09 remain OPEN; no DONE.
