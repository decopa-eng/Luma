# EV-ESP32-153 — Bounded direct PUBLISH windows overlay candidate

2026-12-30 · parent e6ae70b8016996df2b64c39216e2f71baf397d19 · B01 source/build only. EV147A unmodified original FAIL and EV150A isolated direct-helper PASS preserved. Actual public dual full-TU ASan/UBSan pending. Local synthetic classifier 12/12 PASS; exact candidate expansion from pinned full TU reproduced prior EV150 candidate identical SHA and new candidate hash below. No real SDK or transport.

This subdirectory contains an isolated **qualification-only** extension, not an SDK or product dependency change. This candidate changes five first-party source/test paths:

- `qualification/esp-mqtt-parser/publish_window_overlay.c.inc`
- `qualification/esp-mqtt-parser/publish_id_overlay.c.inc`
- `qualification/esp-mqtt-parser/parser_conformance.c`
- `tools/qualify_esp_mqtt_parser.py`
- `tests/qualification/test_esp_mqtt_parser_qualification.py`

The previous 22-case default and fixed-header candidate modes remain unchanged. Select the explicit expanded 44-case mode with `--candidate-overlay fixed-header-and-publish-windows` alongside the existing runner arguments. This mode extends the same pinned original translation unit and fixed-header candidate with the two narrowly bounded source replacements. It records each overlay's SHA-256 and the candidate translation-unit SHA-256. No overlay or test code is adopted by the application.

## Reproducibility

| Material | Bytes | SHA-256 |
| --- | ---: | --- |
| Pinned original mqtt_msg.c (git blob 582fc92d80b1229b910851b728cbcf2ec72345c3) | 20083 | f536a71cb75bcf054f997bda520c3a2f804daa29831ed18277fb3d8f9fe00087 |
| Existing fixed-header replacement | 1143 | d3b722afde253c57875e5e1d2f3ce422e7dd30d6e33194ee3a9e8c2a2557547a |
| Reproduced EV150 candidate TU | 20820 | 8423050c635426f08459086b18d4f2014d1d02e0d38aa8b3751983ec29ff575f |
| PUBLISH window replacement | 3153 | 32089f25235f1bbdda050623038d892839bd74ac275bd047ee8dc2634fde04e7 |
| PUBLISH ID replacement | 499 | b10a7f21c90cc5e4221a0dfb4f3e163dca728ae500d5ce560242308e6e5d43ef |
| Expanded candidate TU | 21636 | 43364e4459a0fcc021be3aa1e442b9006d02a015f74181193c43be537a45152d |

Local Python test execution: `python -B tests/qualification/test_esp_mqtt_parser_qualification.py -v`, 12/12 PASS. Exact candidate expansion verified against the pinned original source. C compilation and ASan/UBSan evidence require the existing qualification runner and are not claimed by this local Python result. No network, target device, SDK modification, or deployment was performed.

## Bound and semantic contract

Each direct PUBLISH helper shares one bounded view: validate readable fixed-header extent and canonical size, validate PUBLISH fixed-header semantics, clamp the readable window to the minimum of declared and provided extents, validate the entire nonempty topic and required nonzero packet ID, then expose only the present payload prefix (an empty prefix is legal). Invalid direct getters return NULL with zero output length and ID 0, header validity is false. Existing non-PUBLISH ID paths are unchanged. Expanded controls check exact pointer offsets and lengths, including zero payload, fragmented prefixes, multi-byte canonical remaining length, and trailing bytes outside the declared extent. Negative cases require independent offline oracle rejection and matching helper sentinel behavior; rejection cannot pass on a process/sanitizer failure.

## Explicitly unresolved

This contract needs a truthful actual-readable-extent argument. It does not qualify `mqtt_client.c` consumers. In the pinned source, `mqtt_process_receive()` passes the declared `message_length` into `mqtt_get_id`; `esp_mqtt_dispatch_event_with_msgid()` passes buffer capacity `in_buffer_length`. `deliver_publish()` instead uses the actual `in_buffer_read_len`, but its payload NULL check is conditional on nonzero output length. Its prior topic check is now stronger with coherent actual-readable bytes; consumer qualification remains separately required. Fragmented receive intake arithmetic also requires separate scrutiny. This candidate does not claim non-PUBLISH parsing, MQTT topic UTF-8/wildcard or all protocol semantics, whole SDK runtime, or product acceptance.
