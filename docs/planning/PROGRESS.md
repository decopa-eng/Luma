# LUMA — Güncel ilerleme kaydı

2026-12-13 · Kullanıcı onaylı iş planı · Başlangıç main: `d6d2bfa3a5e806b286452d76dfb66a5087995b71`. İlk planlama kaydı; 2026-12-13 itibarıyla B01 kapsamında geliştirme/build yetkisi verilmiştir. Donanım/release ve diğer ayrı izinler saklıdır.

Bu dosya görev durumu için tek güncel otorite; [machine plan](work-packages.json) statik kapsam ve bağımlılık, [kanıt indeksi](../validation/EVIDENCE_INDEX.md) test sonucu otoritesi. Her yetkili görevde güncel HEAD kontrol edilip bu kayıtta yalnız kanıtlanan durum değiştirilir. Takvim veya yüzdelik ilerleme yok. Durumlar: BACKLOG, READY, IN_PROGRESS, REVIEW, TESTING, BLOCKED, DONE, DEFERRED; ayrı evidence PASS/FAIL/NOT RUN/NA gerekçesi. DONE ilgili DoD şartlarının tümü karşılandı demek; implementation done ile release qualification ayrı. Sürekli WP16 increment bazında takip, paket DONE olmaz.

| Paket | İş durumu | Uygulama | Hedef/ürün yeterliliği | Not |
|---|---|---|---|---|
| WP01 | IN_PROGRESS | Plan kayıtları teslim; kalan hazırlık açık | NOT RUN | G1 kapısı açık |
| WP02 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP03 | IN_PROGRESS | WP03.02 portable contracts host increment | NOT RUN | WP02 target skeleton / full guard pending |
| WP04 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP05 | BACKLOG | NOT STARTED | NOT RUN | Kart/izin/araç koşulları |
| WP06 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP07 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP08 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP09 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP10 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP11 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP12 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP13 | BACKLOG | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP14 | DEFERRED | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP15 | DEFERRED | NOT STARTED | NOT RUN | Ön koşullar bekler |
| WP16 | BACKLOG | NOT STARTED | NOT RUN | WP01 ile başlayan sürekli yönetişim |

## Tamamlanan planlama alt görevleri (belge kapsamı)
| Görev | Durum | Kanıt |
|---|---|---|
| WP01.01 | DONE | Pinned baseline main kontrolü |
| WP01.02 | DONE | Karar otoritesi ve arşiv ayrımı korundu |
| WP01.03 | DONE | [Ana plan](MASTER_WORK_PLAN.md) |
| WP01.04 | DONE | [İş paketleri](WORK_PACKAGES.md) / [machine plan](work-packages.json) |
| WP01.05 | DONE (plan yapısı) | [İzlenebilirlik](TRACEABILITY_MATRIX.md), yapısal test; uzman test applicability daha sonra |
| WP01.06 | IN_PROGRESS | [Engeller](BLOCKERS.md), teknik kararların çözümü açık |
| WP01.07 | IN_PROGRESS | EV-ENV-001: host araçları ve GitHub connector erişimi doğrulandı; SDK ve doğrudan Git ağ erişimi açık |
| WP01.08 | IN_PROGRESS | [Provenance inventory](PROVENANCE.md); owner license and full audit pending |
| WP01.09 | IN_PROGRESS | SECURITY_MODEL initial increment review; full threat model/fixtures pending |
| WP01.10 | DONE (şablon) | [Evidence index](../validation/EVIDENCE_INDEX.md) |
| WP01.11 | IN_PROGRESS | İş akışı tanımlı, gerçek repo rule/CI doğrulaması yok |
| WP01.12 | DONE (politika) | [Engeller](BLOCKERS.md) ve AGENTS; izin verilmiş sayılmaz |

Listelenmeyen alt görevler BACKLOG (deferred package ise DEFERRED); özel durum değişikliği ID, kapsam, commit, evidence ID ve açıklamayla eklenir. G0 belgeler mevcut; G1–G3 çıkış koşulları açık; G4/G5 deferred. Sonraki bağımsız planlama görevi WP01.07 ortam ve erişim envanteri; WP01.08 lisans hak sahibi kararı ayrı; üretim/build yetkisi B01 ile verilmiştir. Host implementation increments are recorded below; actual CI and board build/flash/HA/HIL remain pending.

## Güncelleme biçimi
Görev ID / iş durumu / uygulama durumu / test sonucu ve evidence ID / girdi HEAD ve değişiklik commit / engel ID / sonraki hazır görev. Değişiklikler aynı yetkili commit/PR ile ilgili sözleşme/test/risk/index kayıtlarına bağlanır. Birden fazla sohbet aynı paket üzerinde çalışıyorsa görev sahipliği/branch notunu koordine et; stale update yok.


## 2026-12-13 execution authorization
Owner explicitly authorized production source development, accessible builds, tests and scoped GitHub changes under the existing work plan. B01 authorization resolved; no flash/erase/eFuse, provisioning, energization, license selection, spending, scope change or release authorization. Existing quality and dependency gates unchanged. WP01.07 remains in progress; see EV-ENV-001. Historical planning-only statements describe the initial plan, not the current authorization.


WP01.07 / EV-REF-003: three pinned reference scripts executed in V8 with in-memory filesystem adapter; two static checkers hardened and rerun. Node CLI and SHA256 evidence remain pending. No task DONE or gate promotion.


WP01.07 / EV-REF-004: exact Git blob transferred for operational model; Node CLI baseline 30/30 and updated 42/42 model predicates PASS; selector-bypass mutant rejected. Other two Node CLI scripts and full checkout remain pending. WP01.07 remains IN_PROGRESS; B02/B09 open.


WP03.02 / IN_PROGRESS / EV-HOST-001: portable checked unsigned arithmetic implementation and real host tests (GCC, Clang ASan/UBSan); Result/Status and DeviceCapabilities not yet implemented. WP02.04/.05 host-only evidence partial; actual ESP32/ESP32-C3 flags and C ABI NOT RUN. R09/R10/R32/R33 remain open; no gate closure. B02/B09 remain open. Isolated contract increment, no SDK dependencies or board operations.

WP03.02 / IN_PROGRESS / EV-HOST-002: Result/Status and arithmetic contracts implemented and host-tested; DeviceCapabilities pending. WP01.11 / IN_PROGRESS: private repo and PR/CI status inspected; no hosted run initiated without verified free allowance. Local host checks are reproducible via tests/unit CMake. B09 remains open; no merge or branch policy bypass.


WP03.02 / IN_PROGRESS / EV-HOST-003: DeviceCapabilities reference inventory, fail-closed pins and separate heap observation implemented; 270 host cases on each compiler, prior contracts regressions pass. WP05 qualified profile factory, target builds and actual admission remain pending. R09/R10/R32/R33 remain open; B02/B03/B05/B09 remain open. No gate closure.

WP03.09 / IN_PROGRESS / EV-HOST-004: first partial real host include/flag guard runs as CTest using generated compile_commands.json, GCC/Clang include traces, canonical paths and active dependency policy; 9 fixtures (2 allowed, 7 rejected) pass on each compiler. Fresh GCC configuration also passes. Not a full source or target link/SDK/CI guard; R32/R33 and B09 remain open. WP03.03/.04/.11 not started in this guard increment.

WP03.03 / IN_PROGRESS / EV-HOST-005: value-copy ControlStamp and CommandExpectation freshness predicate for normal queued/prepared work; epoch, optional revision and OFF fence checks. 972+4 cases each compiler, all 6 CTest groups PASS. Full ControlCommand/StateSnapshot/SceneSnapshot, identity/authorization, latch, reservations, counter advancement and StateOwner not implemented. WP03.04/.11 remain pending. No product gate closed; R09/R10/R32/R33 remain open.

WP03.04 / WP03.07 / IN_PROGRESS / EV-HOST-006: normal single-owner bounded FIFO and logical byte/cycle reservation ledger; 60000 deterministic FIFO operations plus drain, 17 ledger assertion groups and 255 narrow-counter allocations, 4 isolated mutants rejected with exact expected exit codes. GCC and Clang ASan/UBSan 8/8 CTest groups each PASS, operational Node model 42/42 PASS. Actual measured resource admission, physical pool, peripheral lease and quiescence, incarnation issuance, trusted monotonic time, protection OFF lane, concurrency and target tests pending. WP03.03/.06/.11 not advanced. R09/R10/R32/R33 and B02/B09 remain open; no product gate closed.

WP03.11 / WP03.08 / WP03.09 / IN_PROGRESS / EV-HOST-007: VirtualClock host-only deterministic monotonic and optional wall clock with overflow rejection; reservation integration, 15 assertion groups pass. Host guard extended to simulator public/private boundary; 14 fixtures (10 negative, 4 positive), 7 actual TUs/12 observed edges. GCC and Clang ASan/UBSan 9/9 each. Firmware clock port, runtime epoch issuance, Virtual LED, completion and actual target/CI remain pending. No gate closure. Next ready independent increment: explicit bounded light patch/control payload plus StateOwner safety OFF and counter exhaustion, or typed value pool after owner/quiescence contract; verify full contracts first.

WP03.03 / WP03.06 / IN_PROGRESS / EV-HOST-008: bounded typed light patch and single-task requested-intent owner; boot OFF, epoch/revision/fence, zero-brightness OFF, protection latch, local recovery does not energize, terminal counter sentinel. 27 assertion groups, 508 narrow-counter advances, all 256 power enum values, four mutants rejected with exact exit codes; GCC and Clang ASan/UBSan 10/10 CTest each, Node operational model 42/42. Not full StateOwner or applied/scene/durable/TX snapshot. Trusted gateway, actual priority scheduling, unique epoch issuance, resource revalidation, frame-boundary commit, protection/driver integration and schema/registry remain pending. R09/R10/R32/R33 open; no gate closed. B02/B07/B09 remain open.

WP03.05 / WP03.11 / IN_PROGRESS / EV-HOST-009: logical TxToken/DriverCompletion and TxLease state transitions, 16 assertion groups and 255 narrow sequence allocations; timeout/fault quarantine, stale/late completion rejection, explicit quiescence reclaim only. Four mutants rejected with exact exit codes. GCC and Clang ASan/UBSan final 11/11 CTest each; 14 guard fixtures. No backing buffer, actual Virtual LED, hardware ACK, DMA/RMT, concurrency or physical waveform. R33 remains critical/open; A02/A25 not closed. Next independent increment: host Virtual LED with real owned fixed buffers and deterministic completion faults, then frame-boundary integration and trusted owner/gateway separation. No task DONE or gate promotion.

WP03.11 / WP03.05 / WP03.15 / IN_PROGRESS / EV-HOST-010: executable VirtualLed single-slot host adapter using shared TxLease and VirtualClock; owns copied staging pixels and historical successful record. 15 assertion groups, 4 frame sizes/1480 pixels, 4 repeatable compiler-built mutation fixtures with exact exit codes; full local GCC/Clang ASan/UBSan 13/13 groups. Timeout/failure quarantine, dropped/stale completion rejection, explicit simulated stop and recovery; no physical driver ACK or optical evidence. R33 remains critical/open. Actual multi-slot DMA pool, frame-boundary control integration, device/target/CI checks pending. No product gate closure. Next independent host task: explicit applied scene/TX outcome separation and frame-boundary admission path, followed by storage/microphone fault adapters.

WP03.03 / WP03.06 / WP03.15 / IN_PROGRESS / EV-HOST-011: typed PreparedLightScene and single-task LightSceneOwner logical commit predicate, directly reading the bound live LightIntentOwner. GCC and Clang ASan/UBSan 15/15 CTest each; 130560 preparation combinations, 23 further assertion groups, 3 repeatable scene mutations with exact exit codes. Prior scene remains historical and may be eligible only across ordinary revisions with same fence, never OFF/latch/terminal or new fence. Real gateway reauthorization, fresh resource/power admission, scheduler/frame boundary, cross-task publication, render/driver/durable evidence and full scene effect/preset schema pending. R09/R10/R32/R33 open; no product gate closed. Next independent increment: bounded storage generation transaction and virtual fault injection, or immutable frame/TX correlation under explicit owner boundaries.

WP03.05 / WP03.13 / WP03.15 / IN_PROGRESS / EV-HOST-012: reference StorageRecord codec and VirtualStorage two-slot ordinary same-schema save model. 55 byte-write cut boundaries, 416 single-bit corruption cases, four exact-exit mutation tests; GCC and Clang ASan/UBSan 17/17 CTest each; Node 42/42. Old active slot preserved in model, staged/readback/marker order enforced; fail closed on nonzero invalid markers/records, duplicate generation or incompatible schema. Zero marker assumed inactive; arbitrary marker corruption and physical erase/write durability not proven. No OTA selector, migration, retention authorization or actual storage port; all related product gates open. Next independent increment: Virtual Microphone/AudioFeatures privacy and deterministic gaps, or immutable frame correlation. B02/B07/B09 open.

WP03.05 / WP03.12 / WP03.15 / IN_PROGRESS / EV-HOST-013: partial AudioBlock/AudioLevelFeatures contract, portable integer RMS/peak and deterministic VirtualMicrophone. 65536 constant signed sample levels + 19 assertion groups, five automatic exact-exit mutations, GCC/Clang ASan/UBSan 19/19 CTest each, Node 42/42. Explicit local epoch grant, mute/gap/overflow stop and latest-block eligibility including next-hop deadline; host only. R05/R06/R09/R10/R32/R33 open. No real privacy/driver stop ACK, consumer copy deletion, FFT, qualified backend or target measurements. WP07 and WP04 production integration not complete. Next independent task: bounded Virtual Network fault adapter or immutable frame/TX correlation; resource fail injection and actual target skeleton remain open. B02/B07/B09 open.

WP03.13 / WP03.15 / IN_PROGRESS / EV-HOST-014: bounded VirtualNetwork synthetic inbound delivery, epoch/readiness gates, FIFO copied payload, delay/TTL/drop, disconnect flush, retained rejection and duplicate metadata. Actual LightIntentOwner integration fixture distinguishes connection eligibility from OFF-fence validation; A/B/A interleaving intentionally not deduplicated. 17 assertion groups, 10000 flood cycles and six automatic exact-exit mutants; GCC/Clang ASan/UBSan 21/21 CTest each, Node 42/42. No real broker/TLS/ACL/PUBACK, wire parser, fragment handling, outbox, authorization or network task. R07/R09/R10/R29/R32 remain open, A20/A25 and HA gates not closed. Next independent host increment: deterministic resource fail injection and fixed pool ownership or immutable frame/TX correlation. B02/B07/B09 remain open.

WP03.04 / WP03.07 / WP03.12 / WP03.15 / IN_PROGRESS / EV-HOST-015: fixed aligned byte pool backed by ReservationLedger with copy-only synchronous ownership, committed-only read, explicit rollback/release, sequence/incarnation checks and deterministic host fail-nth checkpoint. 24 assertion groups, 255 narrow sequences, 72 checkpoints (8 injected failures), five automatic exact-exit mutants. GCC/Clang ASan/UBSan 23/23 CTest each; Node 42/42. Static storage paid in full, occupied block credit excludes metadata; no physical DMA, heap capability or concurrent publication. Actual Resource Manager peak admission/driver quiescence and incarnation issuer pending. R09/R10/R32/R33 remain open. Next independent increment: immutable render frame and TX outcome correlation; then Virtual Board or remaining reference CLI transfer. B02/B07/B09 open.

WP03.05 / WP03.06 / WP03.15 / WP06.04 / IN_PROGRESS / EV-HOST-016: independent applied revision with no-op preservation and exhaustion veto, single-owner copied FrameSlot, exact scene key (epoch/request revision/OFF fence/applied revision), TxLease-backed completion/timeout/quarantine, historical outcome distinct from eligible scene. 18 assertion groups, 255 narrow applied revisions and five automated exact-exit mutations, GCC and Clang ASan/UBSan 25/25 CTest each; Node 42/42. FrameSlot is reference copy-only, not DMA, real scheduler, output authorization, power clamp or physical/optical proof. Real live-key provenance, cross-task publication, unique slot/epoch issuance and blackout/quiescence ACK remain pending. R09/R10/R32/R33 open. Next independent increment: Virtual Board fail-closed profile and resource observations; investigate full reference CLI input transfer and actual target skeleton without claiming SDK qualification. B02/B07/B09 open.

WP03.02 / WP03.15 / IN_PROGRESS / EV-HOST-017: VirtualBoard synthetic profile probe and live heap observation freshness, both reference profiles, 33 assertion groups and 512 GPIO veto values, six automatic exact-exit mutants. GCC and Clang ASan/UBSan each 27/27 unique CTest groups PASS across interrupted full run (26 recorded PASS) and separate missing mutant group (1 PASS). Node operational model 42/42. WP05.02/.07 physical evidence remains NOT RUN; B03 remains open. WP03.14 is schema/registry/geometry, not Virtual Board; task IDs unchanged. Host identity is not hardware attestation or OTA eligibility; no GPIO permission. Next ready independent WP03.14 increment: bounded 1D geometry and registry validation with actual generated fixtures; prioritize remaining full reference CLI input transfer and WP02 toolchain availability. B02/B07/B09 open.

WP03.14 / WP03.15 / WP06.14 / WP06.15 / IN_PROGRESS / EV-HOST-018: reference compile-time integer parameter registry, bounded 1D segment admission and deterministic fixture metadata export from the same descriptors. 256 geometry codes, 41 stepped-range cases, 14 additional assertion groups, five exact-exit mutants and one expected static assertion; both uninterrupted GCC and Clang ASan/UBSan 29/29 CTest. Metadata byte equality across host compilers. No production catalog/ID/wire ABI frozen, no actual renderer, UI/HA integration, complete parser/migration or target parity. A03/A28/E01/E09 remain open as applicable. EV-REF-005: current pinned decision and work plan scripts PASS in V8 with in-memory filesystem adapter (8+10 rejected negatives); actual Node CLI for both still NOT RUN. Operational Node CLI 42/42. Next independent task: linear RGB16/reference color math and bounded 1D mapping (WP06.05/.06/.09), then first actual effects under candidate IDs; prioritize SDK access and complete reference CLI input transfer. B02/B07/B09 open.

WP06.05 / WP06.06 / WP06.07 / WP06.09 / WP03.15 / IN_PROGRESS / EV-HOST-019: LinearRgb16 UNORM16, sRGB8 inverse transfer LUT, bounded integer mix/scale/nominal linear duty quantization and checked 1D segment mapping. 256 decode codes, 65536 quantization and scale cases each, 1638400 mix cases, 45760 mapping positions, seven exact-exit mutants. Final uninterrupted GCC and Clang ASan/UBSan 31/31 CTest each, Node operational model 42/42. No actual render backend, LED calibration, electrical clamp or target resource/timing proof. A03/A14/A25/A28/E02/E04 open. Next independent host increment: solid/gradient algorithms and palette interpolation under candidate IDs; integrate final-code power admission only with explicit safe estimate semantics. SDK/CI/licensing/physical blockers remain; two reference Node CLI still NOT RUN.
