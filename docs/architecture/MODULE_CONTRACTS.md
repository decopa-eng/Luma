# Modül sözleşmeleri ve veri sahipliği

2026-12-13 · LMA 2.0 · Kullanıcı onaylı tasarım; uygulama/ürün doğrulaması NOT RUN. [Ana mimari indeks](README.md).

Her port id/version, input/output type/unit/range, error, owner/lifetime, task/ISR, deadline/timeout/cancel, memory/cost, permission, dependency, migration ve negative test içerir. Shared types küçük ve SDK-free; raw pointer persistence/network yok. FFT değişimi yalnız band meanings, units, normalization, validity, timing/tolerances korunursa uyumlu.

| Contract | Sahip ve anlam |
|---|---|
| ControlCommand | scoped principal, absolute patch, expected revision/requestId/epoch where supported, finite bounds |
| StateSnapshot | control immutable revision+epoch; requested/accepted/effective/durable ayrı |
| SceneSnapshot | effect stable IDs, params, immutable resource lease |
| AudioFeatures | DSP timestamp, sample epoch, valid/stale, RMS/peak/bass/mid/treble, optional beat confidence, tolerances |
| RenderFrame | render immutable physical buffer lease, sequence, length/format |
| DriverCompletion | driver token/epoch/status; duplicate ignored, not optical proof |
| DeviceCapabilities | qualified board limits, nominal vs measured, unknown pins fail closed |
| ResourceReservation | reserve/prepare/commit/release, owner, bytes/cycles/peripheral/expiry |
| StorageTransaction | gen/schema/CRC/commit/readback, old valid retained |

State revision decimal uint64 string + epoch; no assumption of atomic uint64 access on 32-bit CPU, explicit safe snapshot lease/copy and memory ordering. Error codes invalid/unauthorized/conflict/busy/resource_limit/unsupported/timeout/driver_fault; redacted details. Canonical schemas and generated validators when implemented; backward-compatible semantic tests, not signature-only. Accepted/applied/durable/TX completed/optical separate. Owner acquires/releases explicitly; no UAF.


## Portable contract primitives — initial host increment
[checked_arithmetic.hpp](../../firmware/components/contracts/include/luma/contracts/checked_arithmetic.hpp): unsigned non-bool arithmetic, zero alignment rejected, overflow preserves output. [result.hpp](../../firmware/components/contracts/include/luma/contracts/result.hpp): typed internal Status and move-only Result<T>; value only on success, invalid failure codes normalized, no throwing accessor; get() returns borrowed pointer on lvalues only, invalidated by move/destruction. Caller must not store borrowed pointer across owner/async boundary; explicit resource quiescence remains owner's obligation. Status is not a serialized schema. These primitives do not authorize hardware or prove timing/resource bounds. Host evidence EV-HOST-001/002; DeviceCapabilities and other contracts pending.


## DeviceCapabilities reference-only increment
[device_capabilities.hpp](../../firmware/components/contracts/include/luma/contracts/device_capabilities.hpp): immutable-by-interface reference inventory from REFERENCE_HARDWARE.json (two targets only); qualified_pins returns no value for both current unqualified profiles. No candidate pins exposed. Optional coherent internal heap observation is separate from nominal resources; epoch nonzero and free/largest relationships checked, DMA/general blocks not assumed disjoint or nested. Inputs supplied by owning platform; caller must enforce epoch/freshness and admission, not treat structural validation as attestation. No qualified board profile factory until WP05, no hardware permission or serialization. Host evidence EV-HOST-003.


## Control freshness stamp (WP03.03 partial)
[control_stamp.hpp](../../firmware/components/contracts/include/luma/contracts/control_stamp.hpp) defines a value-copy stamp (nonzero runtime epoch, revision and OFF fence) and trusted admission expectation; revision optional for standard HA, epoch/fence always compared. Exact expected revision when present; mismatch conflict, invalid zero epoch invalid. This predicate covers ordinary queued/prepared work only, never protection OFF admission. It is not a client wire schema, atomic 64-bit state, authentication, deduplication, reservation or latch handling. Counter advance/rollover policy, sole owner publication and full command/scene/snapshot contracts remain pending; reject stale work even without HA revision. Host evidence EV-HOST-005.


## Bounded queue and logical reservation credits (WP03.04/.07 partial)
[BoundedQueue](../../firmware/components/contracts/include/luma/contracts/bounded_queue.hpp): single-owner normal FIFO for small self-contained trivial value payloads, fixed positive capacity, no allocation, O(1) push/pop, busy on full/empty, failure leaves state/output unchanged. Noncopyable/nonmovable; direct pointers rejected, nested borrow/secret exclusion is caller obligation, not type-proven. No ISR/thread safety or reserved protection OFF lane. [ReservationLedger](../../firmware/components/resources/include/luma/resources/reservation_ledger.hpp): single-owner fixed-capacity logical byte/cycle accounting, O(capacity) reserve, O(1) commit/cancel/release; owner-issued nonzero unique incarnation and nonrecycled sequence/slot identify record; caller must supply trusted monotonic microseconds from same epoch. Commit only before expiry, expiration retains credits until explicit cancel; commit retains credits until explicit release following external owner ACK/quiescence. No automatic timeout release, physical allocation, authorization, physical pool/peripheral lease, cross-task publication, serialized schema or proof of measured target budgets. Full Resource Manager/StateOwner/clock/ABA across boot integration pending. EV-HOST-006.


## Initial light intent contract (EV-HOST-008)
[LightPatch](../../firmware/components/contracts/include/luma/contracts/light_patch.hpp) is a bounded internal power/brightness/RGB8 value subset; optional fields retain preferences, adapters must range-check before narrowing and reject unsupported fields. No wire schema or effect/preset IDs frozen. RGB8 is user code input, not linear RGB16. [LightIntentOwner](../../firmware/components/control/include/luma/control/light_intent_owner.hpp) owns requested-intent snapshot only, copied by value on one owner task. Boot OFF, valid nonzero initial brightness/epoch required, normal stale work rejected by expectation, OFF/brightness zero advances fence, no-op logical revision unchanged. Explicit ON while latched rejected (including ON+zero); OFF or zero without ON allowed. Separate protect_off and trusted local-recovery methods require external scheduling/authorization/health checks; clearing stays OFF and advances fence. Counter maximum reserved for terminal sentinel, terminal transition forces OFF+latch with unchanged preferences and rejects subsequent mutations; status resource_limit can accompany safety state transition, not a normal commit. Recovery requires a fresh uniquely issued runtime epoch; no silent restart. No transport authorization, queue integration, applied/durable/TX/optical evidence, scene lease, publication synchronization or resource admission implemented by this increment.


## TX lease metadata and completion (EV-HOST-009)
[TxLease](../../firmware/components/contracts/include/luma/contracts/tx_lease.hpp): single-task per-buffer metadata, token (nonzero owner-issued epoch, slot, nonrecycled sequence), FREE/FILLING/READY/IN_FLIGHT/QUARANTINED. Explicit producer abort of FILLING requires no outstanding writes; latest-wins only discards READY. Verified successful completion of matching in-flight token permits FREE; failure/timeout quarantines. Late or stale completions do not clear quarantine, only explicit verified external stop/quiescence ACK through trusted owner boundary permits reclaim. Sequence exhaustion rejects allocation without wrap. No backing memory ownership or DMA proof, do not destroy memory based on metadata or call reclaim without genuine ACK. No optical proof; no serialized ABI; unique epoch+slot construction and real driver integration pending. R33 remains open.


EV-HOST-010 consumes the shared TX lease/token contract in VirtualLed with actual owned host pixel arrays and explicit deterministic completion delivery. No physical memory capability, driver task/ISR, applied-state publication, cross-task lifetime proof, electrical cut-off or target timing implied. Historical record distinct from live buffer and from applied/optical state; timeout/failure does not publish a new completed record. No new wire schema or firmware dependency.


## Prepared light scene and logical commit (EV-HOST-011)
[PreparedLightScene / LightSceneOwner](../../firmware/components/control/include/luma/control/light_scene_owner.hpp) provide a bounded power/brightness/RGB8 subset, not full SceneSnapshot. Prepared value carries no leases/pixels; range check effective brightness <= preference and OFF requires zero. Owner binds non-owning reference to live LightIntentOwner (must outlive it; rvalue construction deleted), same owner task only. Commit checks exact epoch/revision/fence and full intent content, terminal faults and nonregressing commit stamps. Call only at actual frame boundary after external trusted permission/resource revalidation; method does not prove those conditions. Last logical commit is historical, source request stamp not an applied revision. Eligible prior lit scene requires current ON, same epoch/fence, no protection/terminal state; old scene may persist during ordinary revision changes but future output/resource owner must separately ensure continued admission and power limits. Null requires blackout handling, not proof of physical OFF. No stale caller-supplied current snapshot, no automatic old-scene resume after OFF. Value copies do not grant lifetime across tasks, TX or durable/optical evidence. Full scene registry, leased resource commit, applied revision, trusted frame scheduling and actual output integration pending.
