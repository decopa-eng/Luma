# EV-ESP32-151A — Actual first typed candidate selected/native PASS, review finding retained

2026-12-30 · source c5677a34a9fee5bf1b2b474fd85556ac7ee7df8d / tree c497c175892c274f5ae2ae98a5f5f7fbae849f5f · [run 52717622984](https://github.com/decopa-eng/Luma/actions/runs/52717622984), standard public ubuntu-24.04. Both selected GCC and Clang actual 24/24 PASS each, 241 typed gate checks and 11/11 independently compiled typed mutants per compiler. Native-increment actual16/16 PASS default unsigned app149472 B/boot25904 B. Three original ZIPs ordered length/SHA, CRC and 48 inner hashes verified and saved. Actual initial tests passed their stated scope, but independent review identified an uncovered pre-begin witness fault path. **Do not promote the first candidate.** See EV151B; no native execution, product release or real producer/worker/SDK lifetime proof.

| Profile | Job | Bytes | SHA256 | Library ID |
|---|---:|---:|---|---|
| probe-gcc | 163155119786 | 15076 | `69bcef90f84c8fc592f01ae0962e4e602e0ddee0868e7c976d452898120a3a54` | `libfile_a6071f3d67d08191a2f7c55248d35230` |
| probe-clang | 163155120463 | 15003 | `3a1b83ab44cf1395b95b548dbe4e92c85a8eed58cf262fb35e82f3efb4da854f` | `libfile_0471a1f69e34819182f9bcc88bbc918a` |
| native | 163155120571 | 49226 | `bb65dc7762c96cb02d87c1aa775d51862437c08d68a81c0fb019e91a401ca860` | `libfile_7579de1f95308191be3b9648a2cde23e` |
