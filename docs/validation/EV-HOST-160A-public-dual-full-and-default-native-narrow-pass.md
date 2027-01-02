# EV-HOST-160A — actual dual full host and default native narrow accumulator PASS

Exact source `0f53f2af6a24ab5324207b1a4369afdcde899947`, tree `a625f97217af7acff3b7587eb5ac1f95fd3987cf`, [public runner 52847379372](https://github.com/decopa-eng/Luma/actions/runs/52847379372), all three jobs success. Source unchanged and exact per-report source identity verified; GCC/Clang host sanitizer-requested profile; original ZIP CRC, SHA-256 and exact manifests verified (23+23+34 =80 inner hashes).

| Registered CTest groups | GCC | Clang |
|---|---:|---:|
| Unit normal | 116/116 | 116/116 |
| Unit guard | 2/2 | 2/2 |
| Unit mutation | 93/93 | 93/93 |
| Qualification normal | 17/17 | 17/17 |
| Qualification mutation | 2/2 | 2/2 |
| Total | 230/230 | 230/230 |

460 actual registered executions, not unique product gates. Both exact power-test XML outputs verified 65536 code/cap combinations,1481 effect pixels,1024 heterogeneous oracle cases,four overflow groups,two positive adjacent sum-boundary cases PASS. Both exact mutation XML outputs confirm 11 rejected mutants and two final-code recheck probes; newly added wide-only incorrect coefficient gets exit27, missing narrow product widening gets exit19, off-by-one threshold gets exit27. Existing eight rejected and two probes retained. Supplemental author-reported Windows MSVC unit and three newly added faults matched expected exits4/4; canonical evidence is actual GCC/Clang runner.

Actual independent default ESP32 native-increment16/16 required steps PASS, source/SDK checkouts unchanged. Unsigned image149488 B/chip0/min300/max399, unsigned headroom1410268 B. Prior EV155B actual unsigned image149616 B on a different source revision; aggregate difference -128 B, not isolated attribution. EV157D isolated compiler section evidence (-293 B) is separate and is not measured timing. Native runtime, actual rendering cadence, measured current, physical devices and signed image/release/HIL/product NOT RUN. No hardware or flash authority. Narrow header remains adopted in development source; main untouched and no release gate promotion.

Original archives:
- [Luma-EV160-CI-Native-Result-52847379372.zip](raw-public-runner-evidence/Luma-EV160-CI-Native-Result-52847379372.zip) 49330 B, SHA-256 `e98c38b91f92bd86fba76636502072ca503252c9fa0ef60a5b28a6c75648e3c9`, Git blob `1b91eb43bfe54825bb6b20714e516a34779f9545`, job 163596085258.
- [Luma-EV160-CI-Host-Clang-Result-52847379372.zip](raw-public-runner-evidence/Luma-EV160-CI-Host-Clang-Result-52847379372.zip) 64026 B, SHA-256 `a36c5a18c6697e7ea5afc73e92cb75248ddae87b3ab95c01b502ad8e9009461b`, Git blob `de480426afe7f450bfba1a53aa608832007d87c9`, job 163596085544.
- [Luma-EV160-CI-Host-Gcc-Result-52847379372.zip](raw-public-runner-evidence/Luma-EV160-CI-Host-Gcc-Result-52847379372.zip) 63958 B, SHA-256 `29fd4d827018db085ae0f3fb7de50fd0d3c3286a1e99a3a2a664f9b2d9153c64`, Git blob `929c9229963171fefaa4aa1da5c790c6a7e1fa65`, job 163596085602.
