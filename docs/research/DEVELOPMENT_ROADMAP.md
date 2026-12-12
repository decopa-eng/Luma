# Luma — development roadmap
Tarih: 2026-12-12. Araştırma girdisi: Luma main `f27c464527f3f4c56a26d5874e6b258290cf3aef`. Durum: kaynak temelli tasarım/karar önerisi; üretim onayı veya uygulanmış firmware değildir.
No duration promises; gates depend on evidence. User authorized research, not flash or production coding.
| Gate | Deliverable | Exit conditions | State |
|---|---|---|---|
| G0 | 01–92 consolidated research, index, product/audit/blueprint/decisions/risks/acceptance | all 92 topic numbers represented; scope limits and SHA preserved | documentation delivered subject to commit readback |
| G1 | design decision/implementation planning | explicit authorization, board profile and SDK selection, risk review, architecture acceptance, test constraints recorded | not started |
| G2a | host core models / contracts | state/parse/storage/color/admission reference tests, dependency locks and provenance | not started |
| G2b | diagnostic firmware / board validation | board identity, flash/PSRAM, pin/driver resource map, no unsafe output; separate flash consent | not started |
| G2c | one-lane LED + local audio and UI | A01–A06, A08, A11, A12, A15, A25 on reference profile | not started |
| G2d | secure lifecycle | A07, A09, A10, A13, A14, A26 and security provisioning | not started |
| G3 | P0 integrated qualification | required A gates all documented, 24h soak and power-loss tests; no public release without critical evidence | not started |
| G4 | P1 opt-in integrations and advanced features | F18–26,F34–35,F44,F46 gates, no regression | deferred |
| G5 | P2/P3 experiments | measured demand, resource/security/privacy/UX evidence; no compulsory additions | deferred |

Sequence can overlap host implementation and explicit diagnostic planning after authorization; unknown physical hardware never enabled by default. Actual diagnostic firmware may exist in another workstream; not inspected here and not declared built. P0 INMP441 is core design, not optional product feature, but user consent required to activate mic. If user has no hardware lab or browser test tooling, no repeated requests as research condition; use desk/host reference only, actual qualification remains NOT RUN. No fake completion. All source files remain unchanged. Next distinct phase requires separate owner authorization; this document does not authorize actual flash, eFuse, releases or production.
