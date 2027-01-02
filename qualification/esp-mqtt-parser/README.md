# Pinned ESP-MQTT inbound helper qualification (candidate, non-product)

Scope: **one complete original `lib/mqtt_msg.c` translation unit** compiled as
C11 on Linux GCC/Clang with ASan+UBSan, nonrecovering sanitizer flags, exact
pinned source identity and declaration-only host includes. No source patch,
function extraction, replacement parser, SDK runtime, RTOS task, event-loop,
broker, socket, native callback execution, device, flash, product composition
or release. Nothing here admits the vendor to Luma's default firmware.

## Source observations and limits

Candidate ESP-MQTT commit `2c3e1e0942afcc5b3cea2710ffe220fe699da02a`, tree
`f3b5a05eccfc42412d055f7afed8c02859565918`.

- `lib/mqtt_msg.c` blob `582fc92d80b1229b910851b728cbcf2ec72345c3`,
  lines 141–157 and 218–263: direct Remaining Length helpers use signed
  intermediate shifts without a local four-byte termination check. They
  return numeric/shape outputs rather than an explicit malformed-header
  result. This is a **source-origin hazard hypothesis**, not proof of a
  receiver flaw or exploitable runtime vulnerability.
- `mqtt_client.c` blob `dd0ca7f2146b3345471c769391943aa86551a4a2`, lines
  1255–1304: the receive path reaches the helper before Luma's callback.
  The actual receive path is intentionally NOT RUN. These direct-helper
  probes cannot prove wire acceptance, reachability or device impact.
  Lines 1397/1044 use logical message length or buffer capacity for
  `mqtt_get_id` whereas the first received fragment has its own extent.
  This remains an independent source-review question, not proven by the
  fixture.
- `mqtt_get_suback_data` lines 266–277 is specifically one-byte-length
  shaped. The fixture covers only valid single-topic MQTT 3.1.1 SUBACK
  return-code and ID windows. No multi-topic, malformed SUBACK or MQTT5
  compatibility admission.
- `deliver_publish` lines 1081–1170 and `deliver_suback` lines 1173–1210
  expose borrowed buffer-backed fields. `esp_mqtt_dispatch_event` lines
  1060–1078 posts a shallow event struct and executes its loop. Continuation
  overwrites the original receive buffer; Kconfig
  `d438858b9e7177a00a33540553f285f43d4e832e` lines 180–188 allows optional
  copied topic on each continuation, default disabled.
- Luma EV145 already requires independently proven readable spans, a stable
  registration identity and external no-invocations-returned/lifetime proof.
  It must never manufacture readable span extents merely from SDK event
  lengths. A local parser result or successful direct helper test is not
  native callback extent/lifetime evidence; do not narrow this blocker.

## Independent test oracle and 22 cases

The fixture independently decodes canonical 1–4-byte Remaining Length with
unsigned bounded arithmetic and rejects incomplete, nonminimal, or
over-width encodings. A **fixture-only** 1,024-byte body budget is separate
from protocol canonicality and does not assert or choose a product budget.
The direct helper observes header bytes only, never allocates a body based on
the declared value. Ten canonical boundary/budget controls compare total
and fixed lengths; four rejected-header categories are isolated observations.
Four valid publish window controls cover QoS0, QoS1, empty payload and
partial payload prefix. Four valid one-topic SUBACK controls check the
returned one-byte window and packet ID. No on-wire messages, packet injection,
network harness, SDK receiver, or device tests.

A direct helper numeric value on an oracle-rejected case is explicitly
`ORACLE_REJECT_UNVALIDATED_NUMERIC`, not vendor successful wire acceptance;
the qualification fails closed. Sanitizer diagnostics are also FAIL, with
raw stderr, return code and oracle line preserved rather than being labeled
an expected test pass. Canonical protocol-valid values outside the local
fixture budget are `POLICY_REJECT_CANONICAL_MATCH` if vendor numeric
decoding is correct; this is a passing policy-separation control, not a
protocol defect. Invalid compile/link, timeout, incomplete/malformed receipt,
control divergence and any sanitizer diagnostic all fail closed.

## Host declaration boundary

The actual pinned vendor headers are included, not reconstructed:
`mqtt_client.h`, `mqtt_msg.h`, `mqtt_config.h`, `platform.h`.
Minimal ESP error/opaque transport/event type declarations and host
configuration shim permit parsing the complete C TU without ESP-IDF.
`esp_transport_keep_alive_t` declaration shape is from pinned SDK
`components/tcp_transport/include/esp_transport.h` blob
`c8c14e25a7fb89b61ff82fbf5289268ed9641473`; no target ABI claim. The
`platform_random` declaration follows vendor
`lib/include/platform_esp32_idf.h` blob
`98f5fe14f93a4c8f727197101345365b008fdda2`; no implementation is supplied.
Full-TU outbound sections are compiled, garbage-collected at link, not
executed. The final host executable's unresolved symbols are inspected to
reject platform, ESP, RTOS or network dependencies; the executable itself
and object files remain in temporary scratch and are not archived.

## Public-runner integration

Use standard public Ubuntu runner GCC and Clang separately (no paid runner
or native SDK installation). Fetch only exact clean Luma and ESP-MQTT
checkouts as in existing candidate workflows, with separate external output.
Set `GIT_OPTIONAL_LOCKS=0` and `PYTHONDONTWRITEBYTECODE=1`. Example of
invocation using paths already resolved by an existing exact-source runner:

```bash
python3 -B "$work/luma/tests/qualification/test_esp_mqtt_parser_qualification.py"
python3 -B "$work/luma/tools/qualify_esp_mqtt_parser.py" \
  --source-commit "$GITHUB_SHA" --esp-mqtt "$work/esp-mqtt" \
  --compiler "$(command -v gcc)" --output "$work/parser-evidence"
```

For Clang change only compiler executable. Each fixed case is a separate
bounded process with 10-second deadline; source/toolchain commands have
separate bounds. The runner returns **nonzero** for any failed admission.
Never use `continue-on-error` to convert this qualification to PASS.
Retain original evidence even when qualification rejects: wrapper shell
records the exit status, emits complete receipt/log envelope plus checksums,
and exits with the original nonzero status. Existing Luma
`run_host_qualification.evidence_zip` packaging may wrap the output into
the bounded numbered transport envelope; retain the internal manifest,
external ZIP hash and actual job conclusion. The output directory includes
all exact original stdout/stderr, `receipt.json`, `SHA256SUMS`; no binaries.

Before CI completion, these are candidate controls only. Local Windows
agent ran six static Python classifier fixtures; **actual vendor host
compile, sanitizer run, all 22 actual cases, native/SDK receiver/callback
and physical tests NOT RUN** at preparation. A source helper hazard result
must remain unresolved pending separate upstream correction and actual
admission proof, not be bypassed by substituting the test oracle into Luma.


## Explicit expanded candidate mode (EV153)

The existing baseline and EV150 fixed-header candidate mode keep their 22-case inventories. EV153 adds a separate `--candidate-overlay fixed-header-and-publish-windows` mode with 44 direct bounded observations, using the same exact original pinned TU, EV150 replacement plus exact PUBLISH window and ID overlay ranges. The candidate is not adopted by product. See [EV153 evidence and source constraints](../../docs/validation/EV-ESP32-153-bounded-direct-publish-window-overlay-candidate.md).
