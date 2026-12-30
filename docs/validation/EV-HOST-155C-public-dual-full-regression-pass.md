# EV-HOST-155C — actual dual full host regression PASS

Exact source `2df2ee0efba6b0efb1b436133bb7a5e6f932e049`, tree `05b804e45964c2a98bdd14b8acac7f0d5daa4400`. Standard public runner [52843096247](https://github.com/decopa-eng/Luma/actions/runs/52843096247), both original full host jobs success; separate native 16/16 recorded EV155B. Actual full suite includes repeated qualification registrations by design; counts are CTest executions, not unique feature gates.

| Required profile | Unit normal | Guard | Unit mutation | Qualification normal | Qualification mutation | Total |
|---|---:|---:|---:|---:|---:|---:|
| GCC |116/116|2/2|93/93|17/17|2/2|230/230|
| Clang |116/116|2/2|93/93|17/17|2/2|230/230|

460/460 total executions; source unchanged, sanitizer-enabled host build, exact group registry and JUnit result. All prior evidence/failures retained. No full host claim for later source revisions, actual hardware, native runtime, HIL, release or product certification.

| Original archive | Job | Bytes | SHA-256 | Git blob |
|---|---:|---:|---|---|
| [Gcc](raw-public-runner-evidence/Luma-EV155A-CI-Host-Gcc-Result-52843096247.zip) | 163581442640 | 63913 | `70eeb9e4da179250c0b7c6ba7f348bd4e339eceb8b6152404977edc2e7fe76fe` | `9bbd82367fdf615266601eb4f1d49835a16544b5` |
| [Clang](raw-public-runner-evidence/Luma-EV155A-CI-Host-Clang-Result-52843096247.zip) | 163581443368 | 64025 | `cd922d75c20a38566982efea2f442cfd9aa3d74ebe042b4cd8d0b74c2573c755` | `44b00ee935447ded2ed289958f9481c3957bb49b` |

Exact outer archive lengths, SHA, ZIP CRC, 46 complete inner hash entries (23 each), source identity and all five groups per compiler independently verified.
