# EV-ESP32-146A — Actual native/TSan PASS, focused transfer FAIL retained

2026-12-30 · source eab297e4dd69cf7d17e4788530112a2332c02d21 / tree 0a260e9cc69cb2fdec2ccc021ca8a8d347ef5543 · [run 52675988745](https://github.com/decopa-eng/Luma/actions/runs/52675988745). Standard public ubuntu-24.04. Exact SDK candidate 051e4c4eb20346e043cdd47bc388fde75ff8af63/tree 798452144f9675ca32cd3700eac2f0b961da279a and Xtensa 15.2.0 for native. Preserve all result distinctions.

- GCC focused 17/18, anchor 5178 checks; Clang focused 17/18, anchor 5130 checks. Each 64 actual host release sessions, 16 blocked quarantine sessions and 128 races, claim/close first 128/0 and 104/24 respectively. Deterministic close-first separately. Sole failed test both runs was SyntaxError line 1 of mutation Python script: PowerShell startup warning erroneously prefixed by integrator. No mutation execution in these public runs. EV146B corrects exact transfer; failures remain.
- GCC separate TSan job 3/3 actual PASS; mailbox 5310 checks, 128 sessions, 256 races (140 claim first/116 close first); executor 133 checks; anchor 5164 checks, 64 release sessions, 16 blocked quarantines, 128 races (121/7). No TSan diagnostics in observed runs. Not comprehensive scheduling or target proof.
- ESP32 native-increment actual 16/16 required profile steps PASS; host full NOT RUN. Two qualification TUs; default unsigned image149472 B, bootloader25904 B, slot1835008 B; image revision min300/max399; default firmware source unchanged except gate/header qualification. Native build is parse/build/structural only, no real worker execution. Native ELF/BIN content equivalence/full SDK authenticity/complete toolchain lock/signed gate not attested by structural audit. No flash.
- All four exact original evidence ZIP transports verified length, ordered chunks, SHA256, CRC and all 56 inner hashes; saved /Luma. No physical, product, release, deadline/native task/resource reclamation claim.

| Profile | Job | Bytes | SHA256 | Library ID |
|---|---|---:|---|---|
| tsan-gcc | success | 2753 | `9e59ec5e3806e6eb296e285280de81b5b26117cdda940d5f4120aee15404e103` | `libfile_39eb0550988481919369d68a94c09cc7` |
| probe-clang | failure | 12565 | `be80db3e5761f47ad659beafbb154d76696b822b44ae5577626db5504897062b` | `libfile_710219e2ba848191aa4a8cd4b6ab0249` |
| probe-gcc | failure | 12649 | `622c469ae14f389899c7e801777977df52c5b3004cf402a903369af9fff3dc23` | `libfile_1ca1e7811f5081919f62393fbae9d9df` |
| native | success | 49242 | `6b5d3b0deb1175e5ad3186fdf0570312def9918b558ac9da7db11d92a0508e65` | `libfile_04ca41b1539c81919a50049898e36cb7` |

Related [transfer correction](EV-ESP32-146B-worker-anchor-mutant-transfer-correction.md). Keep B02/B07/B09 and native producer admission open.
