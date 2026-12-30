# EV-ESP32-148A — Actual selected, native and TSan PASS

2026-12-30 · source 11a53c46760ba0f1906aba0378cb19b80c15aa9f / tree 036b54b660398ce1c4b9584262cdf65da1ca431b · [run 52715913860](https://github.com/decopa-eng/Luma/actions/runs/52715913860). Standard public ubuntu-24.04. Four observed jobs PASS; remaining two full host jobs still in progress at this checkpoint, not claimed.

- GCC/Clang selected **21/21 each**, actual ASan/UBSan and **23/23 independently compiled producer-exit witness mutants each** explicitly assertion-rejected. Both raw selected logs confirm complete count. Earlier worker-anchor mutants also included in selected registry.
- Separate GCC TSan actual **4/4** (mailbox, executor, worker anchor, producer exit); mailbox 5188 checks, 128 sessions, 256 races (18 claim won/238 close won); executor133; anchor4930 checks/64 releases/16 blocked quarantines/128 races (4/124). Witness actual threaded publication/quarantine fixture successful; no TSan findings for these runs. Not exhaustive or native proof.
- Native pinned SDK development parse/build profile **16/16** PASS; default unsigned app149472 B, boot25904 B, min/max revision300/399, no execution. Source default product behavior unchanged. Full host pending.
- Exact four ZIPs ordered transport length/SHA, CRC and 58 inner hashes verified and preserved. No real SDK slot, task/callback lifetime, stop, resource reclaim, physical, product or release claim. EV147A remains FAIL, B02/B07/B09 open.

| Profile | Job | Bytes | SHA256 | Library ID |
|---|---:|---:|---|---|
| tsan-gcc | 163149368527 | 3159 | `cf95468616415de8ab87497ff81e594fab56fb7658389e73f1b18b1d0f02da8c` | `libfile_9060e48aedc0819193dd20aa9c06e83b` |
| probe-clang | 163149368564 | 14063 | `89e9237de9288c39934c7476ca2f38750509b318d0f70cebd1b1d09883dad577` | `libfile_80ef9bb1853c81918932759c6ea80347` |
| probe-gcc | 163149368706 | 14109 | `aa5c227bee15667317801b24d405b65c8611415606606482d34d2174c6ee5838` | `libfile_0a44338d60048191acc33902950a7a2a` |
| native | 163149368560 | 49332 | `05ea4ca4e90bf31844bc72499c04cd829659e3cf4d23246b0745f7342ea20a21` | `libfile_c0c0f7cbb71081919707b446b2c27778` |
