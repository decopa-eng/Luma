# EV-REF-160B — exact current design and plan reference replay

Exact reviewed HEAD `8b7fedbd0469febe291a6add5a0668cc3e1285eb`, tree `336e5bcc8cf61d7ddb1d304ce76f3f26bbc0fb36`. Read-only audit identified stale top package summary in PROGRESS (older BACKLOG statuses despite detailed later IN_PROGRESS evidence). Reconcile summary with existing detailed ledger; no new task completion, no new requirement/authority, no gate promotion. WP02/04/05/07/08/10/11/12 now show existing documented IN_PROGRESS; WP16 continuous (work plan). WP09/13 BACKLOG, WP14/15 DEFERRED unchanged. Every integrated product qualification remains NOT RUN. WP01.07/.11 notes distinguish actual public and isolated SDK tests from unresolved final lock, branch rules, local/direct access and product hardware. Historical detailed evidence unchanged.

Reconstructed 15/15 exact current Git blobs, verified Git blob SHA-1 with size framing; actual local Node CLI exit0 for all three commands:

- `node tests/reference/decision_consistency.js`: 92 research,51 features,30 acceptance,38 risks,11 effects,34 HA;123 explicit gate references;15 dependency nodes/32 edges,3 cycle fixtures and 10 named negative fixtures rejected; slot1835008 B/candidate signed ceiling1559756 B.
- `node tests/reference/operational_contract_models.js`: 24 command/preset +18 abstract OTA =42/42.
- `node tests/reference/work_plan_consistency.js`: 16 packages,225 tasks,13 core nodes/31 core edges/35 total, valid DAG and10 named negatives rejected (including attempted physical gate bypass).

These are reference/design checks, not product, actual source guard, native hardware, HA or HIL. Prior actual runner evidence EV159A/160A separately preserved.

Exact input Git blobs:
- `tests/reference/decision_consistency.js` `11f26eaad2c63e297bb582917df05cf2b04f4ddb`
- `tests/reference/operational_contract_models.js` `b9b56ad30b50131b605d7c3b4e6f32d6ee073538`
- `tests/reference/work_plan_consistency.js` `76ddea7f9c2ed562abdeae82ef99a0f6400815b6`
- `docs/research/DUAL_RESEARCH_AUDIT.md` `6f4607f858eb586d4a6bb3dc7cb2d66766d7aef0`
- `docs/research/FEATURE_DECISIONS.md` `f33cad1fb0ad6e9088770d91a1c4f52ec6cb0454`
- `docs/research/ACCEPTANCE_CRITERIA.md` `52329807cf2e43ffa40175e10d0e39b705271bc7`
- `docs/research/RISK_REGISTER.md` `f1514a28ded95e340b94acb240630109467a915b`
- `docs/research/LUMA_EFFECT_ENGINE_VISION.md` `8437fc22742f1b434ede27d54bb8d8fb1e10a4db`
- `docs/architecture/TEST_STRATEGY.md` `e7cc099f9ab42bcb186acc525db402faeaa08eb1`
- `docs/architecture/dependency-policy.json` `d29ade0e61c0cd529bccd2f512cd7dc9aff81be4`
- `docs/architecture/DEPENDENCY_MATRIX.md` `ad7ddd6f52dcffacc2f07cd8306651c3dcdf1392`
- `docs/research/REFERENCE_HARDWARE.json` `cd2deb4b99763aa047f3fa4b585a295d37ca1f91`
- `docs/research/DUAL_PARTITIONS_CANDIDATE.csv` `2a15ed10c117b8bb3121b773546e9279099cd5e2`
- `docs/architecture/MQTT_PROTOCOL.md` `02103579e372f51045da1226677bca492c4cc1ed`
- `docs/planning/work-packages.json` `24fee4dd17cee8fd9e4666127b0baa0684c95f0d`
