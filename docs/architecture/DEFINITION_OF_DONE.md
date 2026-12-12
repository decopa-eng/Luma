# Definition of Done ve yol haritası

2026-12-13 · LMA 2.0 · Kullanıcı onaylı tasarım; uygulama/ürün doğrulaması NOT RUN. [Ana mimari indeks](README.md).

Separate design, implementation, release qualification. Applicable checklist (NA justified), no unearned PASS:

- [ ] Module responsibility/contract/ADR/impact documented.
- [ ] Architecture guard and private boundaries pass.
- [ ] Unit/contract tests pass.
- [ ] ESP32 and ESP32-C3 builds pass.
- [ ] Flash/RAM/stack/DMA/peak budget verified.
- [ ] RT behavior not regressed.
- [ ] Security/privacy/safety preserved.
- [ ] HA compatibility verified or preserved.
- [ ] API/preset/schema backward compatibility and rollback.
- [ ] Affected regressions/golden pass.
- [ ] Required physical tests and pins qualified.
- [ ] ADR/docs/change/risk updated.
- [ ] Commit/actual CI/release artifact evidence verified.

| Step | Deliverable |
|---|---|
| 00/G1 | constitution, groups, graph, dual target, ADR |
| 01/G1–G2a | contracts/schemas, guard, actual CI and negative tests |
| 02/G2a-b | host virtual, resources, safe HWDiag |
| 03/G2c | state, HAL, color/WS2812B/storage |
| 04/G2c | INMP441/DSP/10–15 representative effects |
| 05/G2c-d | native web, HA MQTT discovery/light/preset |
| 06/G2d | security/OTA/migration/recovery qualification |
| 07/G3 | integrated both targets A/E/HA gates and soak |
| 08/G4 | Signature, Composer, advanced HA, automation |
| 09/G5 | bounded Effect Studio and optional native HA |
| 10 | catalog/maintenance/regression/security |

Security day one, HA contracts early, phases may overlap; 100 candidate effects not release condition. Dependency locking, reproducible builds, SBOM, ADR, crash diagnostics, fault/fuzz, deprecation, capability discovery, data portability, backups, monotonic/wall time, localization TR/EN/accessibility, flash wear, technical debt, performance history, feature flag expiry and license audits. No time or percentage promises.
