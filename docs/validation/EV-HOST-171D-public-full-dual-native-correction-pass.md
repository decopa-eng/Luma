# EV-HOST-171D — corrected full dual host and default native qualification PASS

Exact corrected source `0cac3454824a9de42a304ec0735525f736e58cb0`, tree `55cb5d492270bd3e7f39f3aba918cc975676b0c5`, [standard public run 53221961637](https://github.com/decopa-eng/Luma/actions/runs/53221961637). All three independent jobs completed successfully. The two original EV171B 230/232 FAIL archives remain preserved; the only correction to production source was the missing projector header in the explicit ordered native manifest. Existing test predicates, C++20 and acceptance boundaries unchanged. No fallback or result substitution.

| Registered groups | GCC | Clang |
|---|---:|---:|
| Unit normal | 117/117 | 117/117 |
| Unit guard | 2/2 | 2/2 |
| Unit mutation | 94/94 | 94/94 |
| Qualification normal | 17/17 | 17/17 |
| Qualification mutation | 2/2 | 2/2 |
| Total | 232/232 | 232/232 |

Both exact JUnit registrations of the manifest now report 11 modules/61 public+36 private,12/12 negative fixtures rejected. All JUnit cases pass; 464 registered executions, not unique acceptance gates. Both source unchanged, exact commit, runner checkout tree, ZIP CRC and 23+23 inner hashes verified. Default native already recorded in [EV171C](EV-HOST-171C-native-header-inventory-correction.md): actual 16/16, exact source/SDK unchanged,34 inner hashes, unsigned qualification image149488 B chip0 rev300–399 headroom1410268 B. Total 80 inner hashes across the corrected three jobs. Original archives:
- [Luma-EV171C-CI-Full-Gcc-Result-53221961637.zip](raw-public-runner-evidence/Luma-EV171C-CI-Full-Gcc-Result-53221961637.zip) 64342 B SHA-256 `ac1294af02279a5817c8b98141f4fd6ba5bfda3142e50111cc091aac63246351`, Git blob `6e4fba5a1b4e7ec7cbe1f9e870ff45051739391f`, job 164814506355
- [Luma-EV171C-CI-Full-Clang-Result-53221961637.zip](raw-public-runner-evidence/Luma-EV171C-CI-Full-Clang-Result-53221961637.zip) 64395 B SHA-256 `6dae1746bba474adc8174700c5ba239d087686252eabebc2955d5ec8662cb134`, Git blob `9963b88ee2e36040cfc2b6183bd360031fe30436`, job 164814506227
- [Luma-EV171C-CI-Native-Result-53221961637.zip](raw-public-runner-evidence/Luma-EV171C-CI-Native-Result-53221961637.zip) 49431 B SHA-256 `9673c9b95e51ca722aaa7a1d8a4562790f00f33a9295f7372fb2de8ebcfbc28d`, Git blob `1480eae680453f568969449638aa68a1610545ca`, job 164814505870.

Current development source after this tested commit contains additional qualification-only EV172/173/174 evidence/candidates, not inferred full production acceptance on a newer commit. Digital preview projector host and native parse-only now proven, actual integration, transport, A15, physical board/runtime, product, signed release remain NOT RUN. No merge, release, flashing or hardware operation. Original failure classification preserved; no gate promotion.
