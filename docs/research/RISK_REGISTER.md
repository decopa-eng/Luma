# Luma — risk ve doğrulama kaydı

> **HW-394 active scope (Rev4):** [Binding hardware baseline](HW394_BASELINE.md) and [01–92 crosswalk](HW394_RESEARCH_CROSSWALK.md) supersede conflicting historical proposals. Existing ESP32-D0WD-V3 rev3.1, 4MiB, no required PSRAM, WS2812B 1D only, INMP441. All target/product tests remain NOT RUN.

Tarih: 2026-12-12. Araştırma girdisi: Luma main `f27c464527f3f4c56a26d5874e6b258290cf3aef`. Durum: kaynak temelli tasarım/karar önerisi; üretim onayı veya uygulanmış firmware değildir.
Severity qualitative impact, not CVSS or measured probability. All OPEN until corresponding test/decision evidence. Owner = responsible future engineering discipline, not currently appointed person. User's restriction against bench tests/external experts applies to research scope; unresolved release risk is not waived.

| ID | Risk | Impact | Proposed mitigation | Gate |
|---|---|---|---|---|
| R01 | HW-394 pin/lot or module provenance mismatch | Critical | Unqualified output disabled; manifest, board trace, waveform | A01,A02 |
| R02 | Overcurrent/thermal/ground bounce | Critical | Independent DC fusing/cutoff, validated PSU/wire, no software-only protection | A14 |
| R03 | LED holds frame after reset | High | Distinguish OE/data/power cutoff; independent fault veto | A14 |
| R04 | Classic RMT shared blocks/ISR starvation | High | Non-DMA RMT shared 64-word blocks; IRQ/IRAM and I2S/Wi-Fi stress, finite admission | A02,A25 |
| R05 | I2S gap/clock alignment/noise | High | Validate 64 clocks, contiguous sample, gap invalidation; safe ambient | A04,A05 |
| R06 | PCM leakage/backfeed or false mute | Critical | No PCM logs/network, generation veto, acknowledged stop and physical option | A06 |
| R07 | TLS trust/provisioning unresolved | Critical | Verify proof of possession and trusted channel; block admin if not | A07 |
| R08 | Unauthorized state/reset, CSRF | High | Per-session role and deny, origin, POST, expiry/rate | A07 |
| R09 | State race/stale revision | High | Single writer, immutable lease, epoch and resync | A08 |
| R10 | Queue starvation, heap fragmentation | High | Bounded queues/pools, capability-aware reserve, deadline and drop policy | A25 |
| R11 | Config torn write or schema rollback | High | Generation, commit marker, readback and compatible old state | A09 |
| R12 | OTA invalid image/eFuse recovery lock | Critical | Signatures, eligible slot, health, separate irreversible approval | A10 |
| R13 | DDP/legacy unauth stream | High | Off by default, scoped lease/isolated network, always clamp | A17,A19 |
| R14 | Import dynamic commands/palette mismatch | High | Data-only dry run, explicit mapping/review and undo | A18 |
| R15 | False beat/BPM, aggressive flash | High | P2 experimental; governor, no strobe default | A21,A23 |
| R16 | INMP441 lifecycle NRND/obsolete/authentic lot | High | User part stays; manufacturer/lifecycle verification; no silent substitute | A04 |
| R17 | Supply-chain/CVE/license uncertainty | High | Pin SDK & dependencies, SBOM, advisory/license audit, no unverified adoption | A26 |
| R18 | Unvalidated UX/competitor superiority | Medium | No claims, documented A/B test plan | A12,A27 |
| R19 | Network loss/time invalid | Medium | Offline core, reconnect backoff, timer skip, stale state | A11,A16 |
| R20 | Feature creep/maintenance | Medium | Decision table, P0 bounded, defer unmeasured graph/protocols | A22,A26 |
| R21 | Audio sync replay/clock drift | High | P2; standard secure transport, authenticated epoch, no PCM | A24 |
| R22 | Preview/client flood | High | One shared subscriber initially, 32 RGB samples×5Hz, latest-only, drop preview first; second connection stress only | A15,A25 |
| R23 | Incompatible rollback data/no eligible slot | Critical | Keep compatible generation and recovery-required, no downgrade bypass | A09,A10 |
| R24 | Power estimation mistaken for measurement | High | Label estimate vs sensor, actual independent protection | A14 |

Owner: R01–04/R16/R24 hardware+firmware, R05–06/R15/R21 audio/security/render, R07–09/R12/R13/R17/R23 security/state/release, R10/R11/R19/R22 firmware/network, R14/R18/R20 product/UI. Actual HW-394 identity known from transcript; wiring/lot/PSU, target build, trust setup, dependency lock and physical measurement missing; document evidence alone cannot close. Record evidence URL/hash, selected profile, test environment, result, reviewer, residual risk and decision for each closure. No critical safety/security/privacy risk accepted by default. If external validation never available, supported product claims remain unverified and energization/release gates remain closed.

HW-394 delta: R12/R23 also cover 4MiB signed image size and absence of factory slot, wired eligible recovery. R04/R10 also cover cache-off flash maintenance barrier, no PSRAM dependence. R01/R15/R20 include explicit rejection of matrix/2D/3D and no extra hardware assumption. No risk closed by this design update.
