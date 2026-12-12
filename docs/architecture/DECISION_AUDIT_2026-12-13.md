# Luma — karar çapraz denetimi (2026-12-13)

Input commit [687f90f](https://github.com/decopa-eng/Luma/commit/687f90f2eed1f57b5ed1b242c92a98830efebf58). Desk design/decision audit, not independent human review or product certification. Inventory 58 blobs; active V5/LMA/ADR, F/A/R, 92-topic adaptation, historic research section/decision excerpts and reference files retrieved; large historical reports scanned by headings and relevant decision lines, not line-by-line independent re-research of every external source. Two oversized connector batches hit tool-call limit; smaller batches used. Historical research preserved.

| Finding | Correction |
|---|---|
| D01 A20 P0 absent from critical list and G2 acceptance | A20 explicit gate and G2/G3 alignment |
| D02 A27 comparison vs marketing wording | Required final owner quality; positive superiority separate |
| D03 F26 advanced noise vs P0 basic noise | Distinguish basic F03 and advanced F26 |
| D04 A22 graph vs mandatory geometry rejection | A03 P0 rejects dimensions, P2 graph only when shipped |
| D05 Multiple live decision sources | Canonical authority map and AGENTS instructions |
| D06 HA actual protocol ambiguities | Operational contract for state, preset, replay, protection, discovery |
| D07 OTA image/data atomicity assumption | Slot/schema-aware staged recovery and cut tests |
| D08 HA TLS/peak budget unallocated | Explicit steady/transient/reconnect/discovery budgeting, no fit claim |
| D09 Risk delta omitted impact severity | Uniform risk severity and R34–38 |
| D10 55 FPS wording could weaken 60 nominal | 55 degraded only, 60 nominal gate preserved |
| D11 HA negative coverage | HA26–34 additional regression cases |
| D12 Licensing and release readiness | Explicit rights/SDK/trust/CI/physical gates |

Official HA [Light](https://www.home-assistant.io/integrations/light.mqtt/), [Select](https://www.home-assistant.io/integrations/select.mqtt/), [MQTT](https://www.home-assistant.io/integrations/mqtt/) and [IDF v5.5.6 C3 OTA](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32c3/api-reference/system/ota.html) rechecked. HA JSON transition defaults true, explicitly advertise false until qualified. Actual pinned HA schemas, real broker and devices not tested. Existing 01–92 sources not re-fetched from upstream wholesale.

Open: actual ESP32/C3 target builds, physical board pins and device-bound backups, LED/mic lots and electrical qualification, flash/RAM/DSP/RMT performance, TLS bootstrap, MQTT HA compatibility, OTA/power-cut, licensing/SDK/advisories, CI enforcement and WLED matched evidence. No product PASS; no automatic flash, eFuse or release. No absolute perfection or zero-defect guarantee.

Second pass: corrected actual MQTT discovery example (transition=false) and added complete preset select discovery, explicit Manual semantics and readiness fence; synchronized runtime, OTA, effect, test plan and 92-topic overlay. New [reference model](../../tests/reference/operational_contract_models.js) executed in V8: {"commandAndPresetCases":24,"abstractOtaCases":6,"total":30}. This model checks abstract predicates only; color array is internal normalized form, not HA wire parser. The OTA model does not execute actual flash or bootloader. No actual HA/firmware PASS.
