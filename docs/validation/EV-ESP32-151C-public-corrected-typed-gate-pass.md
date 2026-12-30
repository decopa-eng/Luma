# EV-ESP32-151C — corrected typed producer-retirement public evidence

**Actual result: PASS for the exact scoped portable and default-native build profiles; native runtime NOT RUN.**

Candidate commit `7493533d417b5ad699aba25924e0586c3a7d378c`, tree `395f12c419425039cdf538d4a227e93c453b5d52`. Public standard runner [run 52718355252](https://github.com/decopa-eng/Luma/actions/runs/52718355252), all three jobs completed success. EV151A's initial pass is retained, not substituted: independent review demonstrated the pre-begin active witness-fault quarantine path could bypass local revoke. The new regression compiled against original exact header failed at check 251 (line 174). EV151B centralizes idempotent revoke in both begin and quarantine; five pre-begin active fault branches and a twelfth mutant are independently covered.

| Actual profile | Job | Result |
|---|---:|---|
| GCC selected | 163157597776 | 24/24 JUnit; 316 typed gate checks; 12/12 typed and 19/19 legacy compiled mutants independently rejected |
| Clang selected | 163157598239 | 24/24 JUnit; 316 typed gate checks; 12/12 typed and 19/19 legacy compiled mutants independently rejected |
| ESP32 default native | 163157598138 | 16/16 required checks; app 149472 B; boot 25904 B; classic ESP32 chip 0 rev 300–399; unsigned headroom 1410284 B |

Original runner ZIP envelopes were decoded without modifying archive bytes; length, external SHA-256, ZIP CRC and all 48 inner SHA-256 values verified (7+7+34). Library folder Luma, original archives:

| ZIP name | Bytes | SHA-256 | Library ID |
|---|---:|---|---|
| Luma-EV151B-CI-Probe-Clang-Result-52718355252.zip | 15057 | afc9a78a2594e67a5bff4b3f31597e64304382fee0d1e0736f14868f13df5e8a | libfile_1fc4582d60348191ae2cba93c71c7c10 |
| Luma-EV151B-CI-Probe-GCC-Result-52718355252.zip | 15119 | c54d970a32d88c844a5fdc4236a71d3d966e39e4a2bf9c3a799386dcf196d5ed | libfile_c69b64b810ec8191ba27c7ca9a4a75b7 |
| Luma-EV151B-CI-Native-Result-52718355252.zip | 49231 | 8103919a123798e9a65863ea5c13fc5669ca61ce1313f8ff0daad39cae7fcd0a | libfile_7d7005b6c0548191b1621a7c54e1e11f |

No product slot reservation, actual producer identity/native callback execution, SDK lifecycle, network, hardware, resource reclaim, or HIL was tested; no gate or risk closure and no dependency promotion. B01 scope unchanged.
