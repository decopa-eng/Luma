# EV-ESP32-152A — bounded receive-prefix public C11 qualification

**Actual result: scoped isolated model PASS on GCC and Clang; vendor/native receive/runtime NOT RUN.**

Candidate commit `e6ae70b8016996df2b64c39216e2f71baf397d19`, tree `35312eaefaacfc4060ab37c4baef2cffd9756844`. Public standard runner [run 52718955323](https://github.com/decopa-eng/Luma/actions/runs/52718955323), both jobs completed success.

| Actual profile | Job | Assertions | Compiled mutants independently rejected |
|---|---:|---:|---:|
| GCC C11 ASan/UBSan | 163159586203 | 2863 | 12/12 |
| Clang C11 ASan/UBSan | 163159585874 | 2863 | 12/12 |

Both receipt records report source_unchanged true and exact fixture/source inputs (C model SHA-256 6d59621bb836c5f168c2c2a6fd8d0b099b2a738444bd431c84426bdcc9d7c218; header 5c29f8da2cb67808f07cb462ecdd564fc28f2151bed75899afbc0663da48b573). The independently tested contract distinguishes incomplete, ready and reject; reparses from buffer start; bounds positive read counts and oversized PUBLISH topic prefix. It is a first-party model only, not the actual pinned vendor receive adapter.

Original runner ZIP envelopes decoded with exact length, outer SHA-256, ZIP CRC and all ten inner hashes verified (5+5). Original Library archives in Luma:

| ZIP name | Bytes | SHA-256 | Library ID |
|---|---:|---|---|
| Luma-EV152-CI-Host-GCC-Result-52718955323.zip | 2835 | 43472fcb14fdc07c16f0a98c376b3b1128f49a81c2a64d0e33dca939d021794b | libfile_98ae59ba3d248191805925fa424b9791 |
| Luma-EV152-CI-Host-Clang-Result-52718955323.zip | 2749 | 35df97ce3fd185943884bdbb0e2a3f2a96985316df7bc704530a2235dd83cea8 | libfile_426bc41baa608191b05005f7b317993d |

EV147A unmodified dependency FAIL preserved; actual pin not changed. No firmware runtime, network, broker, physical access, or HIL; no product or gate promotion. Actual consumer source integration, fragmented handling and native isolated qualification remain OPEN.
