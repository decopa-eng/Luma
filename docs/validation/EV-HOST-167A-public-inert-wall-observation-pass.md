# EV-HOST-167A — actual independent inert daily wall observation PASS

Date 2026-12-31. Actual standard public ubuntu-24.04 [run 52981672763](https://github.com/decopa-eng/Luma/actions/runs/52981672763), job 164042099570, success. Exact source `0c292dc9dfb8a1f63f0f0bdabca34035f0106823`, tree `cf684863abeb8b2bbebe3e48fbdf9b1fe7fda216`, source unchanged; all three reported source blob identities separately matched remote.

| Actual strict C++20 compiler (ASan/UBSan) | configure/build/CTest | exact reason assertions | host object extent |
|---|---|---:|---:|
| GCC 13.3.0 | PASS / PASS / 1/1 PASS | 60,078 | 32 B |
| Clang 18.1.3 | PASS / PASS / 1/1 PASS | 60,078 | 32 B |

Both independently ran 78 directed + 60,000 synthetic observations (10,000 days). Actual exact count verified, including initial/recovered/gapped/backward/overlap input, duplicate, veto, monotonic fault, malformed and numeric boundaries. Compile-time fixture preserved. This is a single immutable-minute, reason-only synthetic observer; no actual clock/calendar/DST/NTP resolution or real scheduling. Conservative adjacency and high-water may suppress legitimate occurrences after correction/polling gaps; not adopted product semantics. Object reconstruction loses history; no persistent/reboot dedup proof. Caller must supply trusted resolved civil fields, continuity and veto; it creates no command/authority.

No product action, native target, actual clock/timezone resolution, real OFF/Manual arbitration, persistence, physical, product integration or qualification; all NOT RUN. F17/A16/R19 open. No policy/gate promotion or flash. The source was provided in memory after local executor disconnect, not previously compiled locally; this exact public result is independent.

[Original bounded ZIP](artifacts/EV-HOST-167A-CI-Daily-Wall-Observation-Result-52981672763.zip) — 4827 B, SHA-256 `05b1fa953c9e52d9891a693cd43cb80a4c13208f2aac00d478bbbc652c46abca` / 4 chunks. Actual host reconnected; Python verified original digest, 12 ZIP entries CRC, 11 inner manifest hashes and commit/tree, exact counts. Original raw blob `01720c52f08398e6f27a5c53e3d850fd1aab0a8d`.

## EV166A provenance follow-up

After host reconnect, original local Ocean Dynamics header and test SHA-256 were measured and match the actual GitHub EV166A candidate receipt byte-exact (header `507c4083c0b885e84aa284484ef221bc92661c154eb14bb0fccd440340eb2579`; test `1e1d756b62a18638e814649a84f8f3c5aff429d220a764c6f423b43e734531db`). This resolves original local source identity uncertainty for these two files only; the new workflow/runner was separately tested in public CI. No product qualification promotion.
