# EV-ESP32-146C — Corrected focused public PASS

2026-12-30 · candidate c1c834055bf84b3a2c2dc3a4e82a2335a7220393 / tree 2f64e209b1ccd142fec110c5c9a9ba81bae40950. [Run 52676424280](https://github.com/decopa-eng/Luma/actions/runs/52676424280). Exact corrected transfer from EV146B; original EV146 failure retained. Both standard public ubuntu-24.04 focused GCC and Clang **18/18 actual selected CTest PASS each** including exact 14/14 compiled worker-anchor mutants each. Raw complete selected-tests.log contains all independent assertion rejects; JUnit stdout truncates after 1024 bytes for mutation case, not the raw log. GCC 5178 checks, Clang 4984 checks; each 64 actual release sessions, 16 blocked quarantines, 128 races; GCC claim/close=128/0, Clang=31/97. Mutation baselines 5162/5174 checks. Tests use ASan/UBSan; no physical/native worker execution. Prior separate TSan3/3 and native16/16 of unchanged portable source retained from EV146A. Full host on this revision NOT RUN; real native producer/SDK integration/deadline/TCB resource, B02/B07/B09, security and HIL remain OPEN.

| Profile | Job ID | Bytes | SHA256 | Library ID |
|---|---:|---:|---|---|
| probe-gcc | 163019720577 | 12989 | ec9113eff66d59bfcdadc1722595f2074a320e79086285ead038b2d44eb0ebe0 | libfile_1643017f22748191963e2d76799f6476 |
| probe-clang | 163019720918 | 12928 | 6741f3c41dba5773f78913212e8fdd9b742fc3829221213fa23c91b1f3d7f812 | libfile_4a16d54ed7d08191bbdb35b8c07b41d0 |

Exact ordered transport, length/SHA, ZIP CRC and all 14 inner hashes verified; original ZIPs saved /Luma. No firmware activation or main merge.
