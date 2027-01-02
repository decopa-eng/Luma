# EV-HOST-162A — actual paired host gradient normalized-position comparison PASS, no adoption

Exact experiment `a09762c332bc646b5431db19c22549c1abecbc0b`, tree `3eae526cea2f830915b32abe166c1b147877838e`; exact baseline `8b7fedbd0469febe291a6add5a0668cc3e1285eb`, tree `336e5bcc8cf61d7ddb1d304ce76f3f26bbc0fb36`. [Public runner 52904022099](https://github.com/decopa-eng/Luma/actions/runs/52904022099) job 163785381432 actual PASS, run72.092s, source unchanged, strict C++20 -Os no exceptions/RTTI, ASan/UBSan for four baseline/candidate direct oracle runs. Exact old and candidate header and fixture blob identities verified in metadata. Four actual direct oracle outputs each 18752 frames,5417280 exact pixels,200 extreme runs and exact hash e8533ac67c233ee2; mapping20/prepared224 B unchanged on x64. Two candidate runs each 3130010 exact recurrence observations. Three prior exact golden suites PASS per variant/compiler (12 executions), including existing 65536 palette positions,5924 gradient+5924 solid pixels,8100 layouts/1200 mapped pixels,16 effect pairs/640 differential pixels. Both compilers all five exact mutants matched exits40/40/40/40/5. No production source changed.

Host CPU AMD EPYC 9V74 80-Core, runner4 logical CPUs; GCC13.3.0 / Clang18.1.3. Actual 64 workload pairs ×5 alternating repetitions per compiler, timed digests invariant vs warm/baseline/candidate. Medians of workload paired medians (candidate/baseline; less than1 faster on this host):
| Host measure | GCC | Clang |
|---|---:|---:|
| Aggregate median ratio | 1.0176 | 0.8466 |
| Group1 | 1.0261 | 0.8098 |
| Group4 | 0.9913 | 0.8128 |
| Group17 | 1.0080 | 0.8760 |
| Isolated total .text B baseline→candidate | 2027→2335 | 1978→2298 |

Static host per-function stack also increases in some wrappers (GCC prepared wrapper192→208 B, normalized position wrapper96→160 B; Clang prepared88→104 B and positions48 unchanged). Not stack peak, registered product test, or ESP32 timing. Actual GCC results do not demonstrate a host speed improvement; Clang suggests benefit, but code and stack costs remain. Candidate NOT ADOPTED. Proceed with separate actual pinned Xtensa compile-only comparison for code, division helper and stack tradeoff; retain baseline until justified by target evidence, no target execution or timing claims. No hardware, product, flash or release.

Original [runner archive](raw-public-runner-evidence/Luma-EV162-CI-Gradient-Position-Comparison-52904022099.zip) 84034 B SHA-256 `268b34da92dedc679d916697036c3a718047edf84fd427c75408a397729a0756`, Git blob `8586c4f4848c3efe7e7157b0d5be7be1f8cf671f`; exact envelope, ZIP CRC and all 85 manifest hashes verified.
