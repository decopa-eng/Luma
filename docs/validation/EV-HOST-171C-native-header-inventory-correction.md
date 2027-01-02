# EV-HOST-171C — preserve failed full regression; correct native header inventory

EV171B exact source `5708f0a49f1c2e5c6067ea8ee0ead3a71f826dde`, tree `84eaeb4b407b8328a7ec3f36a000abc1b86e0943`: [run 53219942221](https://github.com/decopa-eng/Luma/actions/runs/53219942221), Clang job 164807897479 **FAIL**. Original ZIP [Luma-EV171B-CI-Full-Clang-Result-53219942221.zip](raw-public-runner-evidence/Luma-EV171B-CI-Full-Clang-Result-53219942221.zip), 65255 B, SHA-256 `710adc43baee7dd1e023c257c1474e0083bb5cf71ac3e3a53a505f2b8c98d1e6`, Git blob `0a39c00ed3395c0c8d1cdef3521b5f1e2556b2ec`; numbered transport, CRC, 23 inner hashes and source identity verified. GCC was still running when this record was written; no result inferred.

| Registered groups | Clang |
|---|---:|
| Unit normal | 116/117 |
| Unit guard | 2/2 |
| Unit mutation | 94/94 |
| Qualification normal | 16/17 |
| Qualification mutation | 2/2 |
| Total | 230/232 |

Both failures are the same registered static checker: `qualification_native_header_manifest`, exact rejection `header inventory/order` from `tests/qualification/test_native_header_manifest.py`. Root cause: EV171 added `luma/render/preview_samples.hpp` (blob `86c36c35ef18d8a17a40fca2e54971c59a5666a5`) without updating the required parse-only native inventory. The new header is now inserted directly after `power_governor.hpp` in the explicit ordered `firmware/main/qualification_portable_headers.hpp`. This is a source inventory correction, not a modified acceptance predicate or an inferred target PASS. Projector logic, original check, dependencies, and regression runner commands are unchanged.

Re-execute the existing EV160 standard public runner (host-gcc, host-clang, native-increment) against this exact correction revision; only the workflow trigger comment changes. Real full host and SDK compile/link receipts pending. Previous selected EV171A PASS is scoped only; no product/transport/A15/board/flash approval or runtime claim.


## Completed original GCC result

GCC job 164807896984 **FAIL** on identical input, unchanged source true; unit normal 116/117, guard 2/2, mutation 94/94, qualification normal 16/17, mutation 2/2 = 230/232. Both JUnit errors are exactly `Rejected: header inventory/order`, all other registered groups pass. [Original GCC ZIP](raw-public-runner-evidence/Luma-EV171B-CI-Full-Gcc-Result-53219942221.zip), 65259 B, SHA-256 `84c30e69785fae1973192949861165aebbedc8dc2445bef52b5cfbf52a1a1f7e` and blob `3517a1ba1fbeac46fb785f334b036ca4879a043f`; transport size/hash/order, CRC, 23 inner hashes and exact source identity verified. Both independent initial failures retained (46 inner hashes). Corrected input `0cac3454824a9de42a304ec0735525f736e58cb0`, tree `55cb5d492270bd3e7f39f3aba918cc975676b0c5`, [actual rerun 53221961637](https://github.com/decopa-eng/Luma/actions/runs/53221961637) running as of this record. No inferred pass.

## Actual default ESP32 correction receipt

Exact source `0cac3454824a9de42a304ec0735525f736e58cb0`, tree `55cb5d492270bd3e7f39f3aba918cc975676b0c5`, pinned SDK commit `051e4c4eb20346e043cdd47bc388fde75ff8af63` tree `798452144f9675ca32cd3700eac2f0b961da279a`: [job 164814505870](https://github.com/decopa-eng/Luma/actions/runs/53221961637/job/164814505870) SUCCESS, **16/16** required native-increment steps PASS with source and SDK unchanged; original whole ZIP and 34 inner size/hash records and CRC verified. [Original native ZIP](raw-public-runner-evidence/Luma-EV171C-CI-Native-Result-53221961637.zip) 49431 B, SHA-256 `9673c9b95e51ca722aaa7a1d8a4562790f00f33a9295f7372fb2de8ebcfbc28d`, Git blob `1480eae680453f568969449638aa68a1610545ca`. Static inventory now 11 modules, 61 public and 36 app-private headers, 12/12 negative manifest fixtures rejected. Actual native build, native dependency/edge/symbol checks PASS. Unsigned qualification image 149488 B, chip 0, revisions 300–399, unsigned headroom 1410268 B. Structural output audit limitations retained; no timing/runtime/board/product/signed/flash proof. Full independent GCC/Clang still running at this checkpoint.
