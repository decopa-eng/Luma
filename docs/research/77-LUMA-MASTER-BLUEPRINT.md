# 77 — LUMA MASTER BLUEPRINT — HW-394 Rev4

**Current canonical design:** [HW394_BASELINE.md](HW394_BASELINE.md). Owner requirements supersede previous reference-board proposals. Target ESP32-D0WD-V3 rev3.1 / HW-394 / 4MiB flash / no PSRAM requirement / one WS2812B 1D strip initial / INMP441 P0 opt-in. Matrix/2D/3D/HUB75 excluded (not deferred). Native esp32 ESP-IDF, classic non-DMA RMT, I2S RX DMA, 4MiB A/B candidate, signed artifact budget, no new MCU. Use the new baseline for all resource, pin, flash, security, scope and timing decisions. Historical full 77 unchanged in [pinned original](https://github.com/decopa-eng/Luma/blob/dcbc4bd8678b31ea426807830ce74bdb69048d15/docs/research/77-LUMA-MASTER-BLUEPRINT.md); source research evidence preserved in Git history. 

- [Machine-readable board](HW394_PROFILE.json) and [partition candidate](HW394_PARTITIONS_CANDIDATE.csv)
- [01–92 crosswalk](HW394_RESEARCH_CROSSWALK.md)
- [Features](FEATURE_DECISIONS.md), [risks](RISK_REGISTER.md), [acceptance](ACCEPTANCE_CRITERIA.md), [roadmap](DEVELOPMENT_ROADMAP.md)

Design only, actual build and device qualification NOT RUN; no flashing/eFuse/production approval. All historical safety/security/privacy gates remain binding. Actual GPIO wiring, LED/mic lot, electrical protection, heap, signed build size and trust bootstrap open.

## Efekt tasarımına ek — 2026-12-13

[Luma Effect Engine vizyonu](LUMA_EFFECT_ENGINE_VISION.md) efekt alt sisteminde iki eşit referans hedefini ESP32 ve ESP32-C3 olarak belirler. Buradaki HW-394 teknik baseline klasik kart için korunur; tek MCU şartı efekt kapsamı için artık geçerli değildir. C3 kaynak/pin/partition ve 01–92 genel revizyonu ayrı iş akışı. Yeni belge mevcut güvenlik ve test kapılarını kaldırmaz.
