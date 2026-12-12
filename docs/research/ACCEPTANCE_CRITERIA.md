# Luma — ölçülebilir kabul kriterleri

> **HW-394 active scope (Rev4):** [Binding hardware baseline](HW394_BASELINE.md) and [01–92 crosswalk](HW394_RESEARCH_CROSSWALK.md) supersede conflicting historical proposals. Existing ESP32-D0WD-V3 rev3.1, 4MiB, no required PSRAM, WS2812B 1D only, INMP441. All target/product tests remain NOT RUN.

Tarih: 2026-12-12. Araştırma girdisi: Luma main `f27c464527f3f4c56a26d5874e6b258290cf3aef`. Durum: kaynak temelli tasarım/karar önerisi; üretim onayı veya uygulanmış firmware değildir.
A01–A27 synthesis; thresholds are planning targets not measurements. Detailed original H01–25, V01–18, N01–26, UX01–20 and security G01–20 plus render/firmware gates remain in specialist reports, not superseded or marked passed. All actual target/product tests NOT RUN. Only arithmetic and 22 fixture reference predicate tests run in this synthesis; neither counts as production test. Where benchmark constraints unavailable, criteria remain external and release is unverified.
| ID | Scope | Target/pass rule | Required evidence | Detailed trace |
|---|---|---|---|---|
| A01 | Board capability & boot | Unknown/conflicting profile rejects enable; all pin reservations and safe boot trace | HW-394 D0WD-V3 rev3.1 4MiB, pin candidates 18/26/25/33, actual header and HIL | 48–57 H01–25; 58–67 G |
| A02 | LED output capacity | 300px target ≥55fps; 1000 ≥29 only supported; classic non-DMA RMT, actual four pulse bounds/reset, zero corrupt frames in 1h reference stress; finite driver allocation | scope/HIL & heap | 08–17 §20–21; 48–57 H |
| A03 | Basic control/scenes | Color and power correctness incl black/full; stable IDs; max bounds; reject 2D/3D/matrix/HUB75 config in P0; no silent mutation | host and optical | 18–27 Ek C |
| A04 | INMP441 capture | 64 BCLK/frame, 1.536MHz @24k or 1.024MHz @16k, correct slot/sign; no silent gaps; actual module qualification | logic trace and I2S stress | 78–92 V01–18 |
| A05 | DSP & calibration | FFT bins fixture; clip counted before gain, stale decay, p99 DSP≤3ms, mean audio CPU≤15% one core (provisional) and p95 light≤100ms at reference300/60Hz | synthetic plus acoustic/optical trace | 78–92 V |
| A06 | Microphone privacy | Mute publication veto immediately, stop/delete confirmed, no PCM in logs/dumps/network/files; unknown not OFF | lifecycle fault injection and audit | 78–92 D15/V |
| A07 | Auth/trust | No unauthorized read/write/restart/admin, per-client isolation, replay/CSRF/Origin tests; verified trusted channel | host, browser/network & key lifecycle | 58–67 G; 38–47 N |
| A08 | State/queues | Revision conflict no partial state; uint64 exact, duplicate scoped id once within retention, resync, no buffer overwrite | host concurrency and API fixtures | 38–47 N; 08–17 |
| A09 | Persistence/recovery | Power cut at every commit step recovers old/new compatible generation; failed write never success, no autoformat | fault injection and flash HIL | 58–67 G |
| A10 | OTA | 4MiB two 1792KiB slots, signed/padded ≤1559756B target; wrong signature/target/size rejected; eligible rollback or verified wired recovery if both invalid; no silent downgrade | target signed image and cut tests | 58–67 G |
| A11 | Local UX/network | WAN absent core works; reconnect without unsafe replay; initial UI≤48KiB, total≤96KiB including recovery≤12KiB gzip goals, fallback IP | actual bundle and network tests | 28–37 UX; 38–47 N |
| A12 | Accessibility/usability | Keyboard and single-pointer non-drag; 44px product target, TR/EN, reduced motion; first setup≤5min, daily≤2 actions hypothesis | browser/AT and user tests | 28–37 UX01–20 |
| A13 | Diagnostics | Counters represent actual validity; no secret/PCM export, bounded memory, fault reason | host privacy + device stress | 58–67 G; 78–92 V |
| A14 | Power/physical safety | Actual worst-case voltage/current/thermal within qualified ratings; independent fuse/cutoff policy; estimator never labelled measured | electrical/HIL, no arbitrary amp threshold | 48–57 H |
| A15 | Preview | 1 shared subscriber initial, latest-only; 32 RGB samples×5Hz target, dropped preview not control; no optical claim | browser+network stress | 28–37 C; 38–47 N; 78–92 D13 |
| A16 | Timer/rules | Invalid clock skip, DST and backward jump fixture; manual OFF overrides, bounded loops/cooldown | host and network clock | 38–47 N |
| A17 | DDP/stream | Bounded packet/offset/length, loss/reorder, lease expiry, safe restore, auth scope and power veto | fixtures/pcap/HIL | 38–47 N01–26 |
| A18 | Migration | Dry run no mutation/command execution, version-specific mapping, unsupported explicit, undo, no secrets | real WLED export fixtures; 22 reference predicate cases only passed | 68 §68 |
| A19 | Legacy adapter | Version-specific JSON/WS fixture conformance; no legacy admin bypass; disabled by default | integration/client capture | 38–47 §46 |
| A20 | MQTT/HA | Discovery/availability/color_mode, reconnect/repeat idempotence, broker absent core independent | actual broker+HA | 38–47 §41 |
| A21 | Render quality | Deterministic reference colors; transitions bounded; comfort and power instantaneous cap; no heap churn | host oracles and optical bench | 18–27 Ek C |
| A22 | Advanced 1D graph/timeline and geometry rejection | Cycles/unbounded cost rejected; 2D/3D/matrix/HUB75 import/config rejected; 1D bounds, typed params, measurable need | future admission/UX tests | 18–27 §23–25 |
| A23 | Tempo/onset | Real licensed corpus, confidence/multiple tempi, false triggers threshold defined before adoption; ambiguous stays invalid | dataset and acoustic latency | 78–92 §17–22 |
| A24 | Audio/group sync | Auth replay and epoch, bounded jitter/clock, stale fade, no PCM | multi-device HIL and packet capture | 38–47 N; 78–92 D14 |
| A25 | Whole-system resources | ≥40KiB internal post-peak reserve, general largest≥24KiB, DMA largest≥1.25x next allocation, stack≥25% &512B; bounded p99 render; 24h soak no unexplained reset/leak | instrumented HW-394 simultaneous TLS/audio/render and OTA request; safe maintenance serialization, no active unqualified flash/cache-off | 08–17; 58–67 G; 78–92 D10 |
| A26 | Supply chain/development | Exact SDK/component/asset hash, resolved SBOM, license/advisory disposition, host sanitizers and CI; no unrestricted code | selected build and review | 58–67 §33–36 |
| A27 | Comparative claims | Matched board/strip/settings and user tasks; publish methods/p50/p95/p99 and limitations, no claim if no data | A/B test | 68 §70; 28–37 UX |

Release report template: ID, exact firmware commit + SDK + board + LED/mic lot, scenario/seed, environment, measured value, acceptance range, raw artifact hash, PASS/FAIL/NOT RUN/NOT APPLICABLE with justification. Critical gates A01/A02/A04/A06/A07/A09/A10/A14/A25/A26 cannot be waived by score. Optional P1/P2 gate failed => feature absent/disabled, not falsely supported. No test run, no pass mark. A27 only needed before superiority marketing; missing A27 means no claim, not desk research blockage.
