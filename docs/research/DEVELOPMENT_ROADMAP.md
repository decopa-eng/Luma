# Luma — development roadmap

> **HW-394 active scope (Rev4):** [Binding hardware baseline](HW394_BASELINE.md) and [01–92 crosswalk](HW394_RESEARCH_CROSSWALK.md) supersede conflicting historical proposals. Existing ESP32-D0WD-V3 rev3.1, 4MiB, no required PSRAM, WS2812B 1D only, INMP441. All target/product tests remain NOT RUN.

Tarih: 2026-12-12. Araştırma girdisi: Luma main `f27c464527f3f4c56a26d5874e6b258290cf3aef`. Durum: kaynak temelli tasarım/karar önerisi; üretim onayı veya uygulanmış firmware değildir.
No duration promises; gates depend on evidence. User authorized research, not flash or production coding.
| Gate | Deliverable | Exit conditions | State |
|---|---|---|---|
| G0 | 01–92 consolidated research, index, product/audit/blueprint/decisions/risks/acceptance | all 92 topic numbers represented; scope limits and SHA preserved | documentation delivered subject to commit readback |
| G1 | design decision/implementation planning | explicit authorization, HW-394 owner scope, pinned esp32 SDK selection, risk review, architecture acceptance, test constraints recorded | not started |
| G2a | host core models / contracts | state/parse/storage/color/admission reference tests, dependency locks and provenance | not started |
| G2b | diagnostic firmware / board validation | HW-394 identity confirmed by previous esptool; actual flash mode, PSRAM check, pin/driver map, validated backup sizes/hashes and separate consent, no unsafe output; separate flash consent | not started |
| G2c | one-lane non-DMA RMT + local INMP441 + 1D UI | A01–A06, A08, A11, A12, A15, A25 on reference profile | not started |
| G2d | secure lifecycle | A07, A09, A10, A13, A14, A26 and security provisioning | not started |
| G3 | P0 integrated qualification | required A gates all documented, 24h soak and power-loss tests; no public release without critical evidence | not started |
| G4 | P1 opt-in integrations and advanced features | F18–22,F24–26,F34–35,F44,F46 gates, no regression | deferred |
| G5 | P2/P3 1D-only experiments | measured demand, resource/security/privacy/UX evidence; no compulsory additions | deferred |

F23 calibration is P0; matrix/2D/3D and new MCU excluded. 4MiB signed A/B build target and maintenance barrier are explicit gates; no S3/PSRAM mandatory. Sequence can overlap host implementation and explicit diagnostic planning after authorization; unknown physical hardware never enabled by default. Actual diagnostic firmware may exist in another workstream; not inspected here and not declared built. P0 INMP441 is core design, not optional product feature, but user consent required to activate mic. If user has no hardware lab or browser test tooling, no repeated requests as research condition; use desk/host reference only, actual qualification remains NOT RUN. No fake completion. All source files remain unchanged. Next distinct phase requires separate owner authorization; this document does not authorize actual flash, eFuse, releases or production.

## Efekt geliştirme alt yol haritası — 2026-12-13

[Luma Effect Engine vizyonu](LUMA_EFFECT_ENGINE_VISION.md#10-uygulama-sırası-ve-açık-kararlar): G1/G2a ortak ABI ve iki target; G2b/G2c güvenli HAL, temel renk ve DSP; G3 temsilî 10–15 efekt prototipi; G4 Signature/Composer/metadata; G5 bounded Effect Studio. 100 aday hedefi koşullu. ESP32 ve ESP32-C3 eşit öncelik, her yeni ortak yetenek iki hedefte gate geçmeli; Full/Lite yok. G3 üretim onayı ve diğer güvenlik/donanım gate'leri korunur. Gerçek implementasyon/derleme/test NOT RUN. Geniş donanım revizyonu ayrı.
