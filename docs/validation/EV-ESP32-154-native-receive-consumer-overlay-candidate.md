# EV-ESP32-154 — Exact receive-consumer overlay source candidate

2026-12-30 · parent `dc38336a79f4c23e99c25fc47f6371822f5b9600` · B01 source/build only. EV147A unmodified pinned helper FAIL and positive EV150A, EV152A, EV153A qualification evidence retained. This commit preserves independently authored source candidates and does **not** claim any new compiled result. Native isolated compile/link and independent scripted host regression are the next qualification steps.

Pinned `espressif/esp-mqtt` commit `2c3e1e0942afcc5b3cea2710ffe220fe699da02a`, tree `f3b5a05eccfc42412d055f7afed8c02859565918`; exact original `mqtt_client.c` blob `dd0ca7f2146b3345471c769391943aa86551a4a2`. Source replacements only in an isolated qualification copy, not dependency or application source. No change to pin.

| Replacement file under qualification/esp-mqtt-native-receive | Git blob | Bytes | SHA-256 |
|---|---|---:|---|
| receive_client_overlay.c.inc | 9ab0901dde3f24ee308d6dba05cdf7f1e37860a2 | 8202 | 2bc22e6cab39369fcb136b504d89791e37d64219081d6af5de8f35050fc4ff30 |
| publish_delivery_overlay.c.inc | 76298e8b31173fa8981f0e8831c780ec6a4556aa | 7114 | f1975ad70e0bf4fd69a3cdf392e5dc8a85c860af71c1c06a6f33e61807bcf790 |
| publish_process_overlay.c.inc | c3c6fdd9f91b0785fad7568b093285486ce4a60d | 1412 | e27ff197b39e738d89087a3027a63c29d56bc9c0d2920884a5d9bf5d109ae896 |

Exact original ranges were found uniquely and length-checked (6052, 4005, 539 bytes) in original source: receive definition lines 1255–1362 inclusive with trailing LF; delivery from definition through newline before deliver_suback; process from declaration of read_len through the next msg_type/msg_id log (exclusive). Independently authored candidate SHA values above; content checked from each Git blob. Concatenated client candidate can be formed without overlap, total 106121 ASCII character length. Full generated source, exact per-range SHA and build provenance must be independently verified by isolated native runner rather than inferred from this source review.

Receive replacement reuses the EV152 fixed-header/topic-prefix plan, validates actual capacity/extent on re-entry, bounds each requested read, validates returned count and complete topic/required packet identifier before delivery, and guards the fixed-offset legacy CONNACK consumer. PUBLISH delivery uses coherent actual readable extent, distinguishes empty valid prefix from NULL, bounds fragment reads and offsets, and refuses successful completion on incomplete transport results. Existing optional fragmented-topic path copies exact bytes and frees the copy on all post-allocation exit paths. Process uses actual, not declared, extent for PUBLISH identifier parsing. The legacy non-PUBLISH full-frame identifier input remains equivalent; its helper semantics are not independently qualified.

Scope is MQTT 3.1.1 receive; oversized other protocols rejected in this candidate. Retained complete MQTT5 code paths not qualified. Native source build, integration, real SDK runtime, transport write contract, callback ownership and broader protocol, security, resource and HIL remain OPEN. No real network, hardware, flashing, product promotion or acceptance. B02/B07/B09 and R17/R30/R35 remain OPEN.
