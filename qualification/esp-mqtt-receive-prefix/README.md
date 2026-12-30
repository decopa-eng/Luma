# EV152 candidate — bounded receive-prefix planning (isolated/offline)

This first-party C11 contract models **only** prefix reads at the consumer boundary. It does not modify ESP-MQTT, replace its receive function, perform transport I/O, approve a complete packet, invoke a callback or authorize product/native use. EV150's isolated direct-helper correction and EV147A's original pinned direct-helper failures are retained separately. A passing result here is not evidence of SDK/receive-path remediation.

## Source-bound rationale

Pinned ESP-MQTT commit `2c3e1e0942afcc5b3cea2710ffe220fe699da02a`, tree `f3b5a05eccfc42412d055f7afed8c02859565918`; `mqtt_client.c` blob `dd0ca7f2146b3345471c769391943aa86551a4a2`. Source review of `mqtt_message_receive` at lines 1255–1362 identifies these consumer-level obligations:

- Validate actual buffer capacity and observed extent **before** forming `buffer + extent`, reading any byte, or narrowing counts to the native API's integer type.
- Re-evaluate the fixed header **from its first octet** on every re-entry. A later call can already have populated variable-header/body bytes. Whether the last accumulated byte has its high bit set must not govern another length read.
- Distinguish a canonical complete prefix, an incomplete prefix with space for another byte, and rejection. A complete prefix may describe a frame larger than the buffer; that is not body admission. If extent exceeds the declared frame total, reject rather than silently treat bytes as another frame. This assumes the pinned one-frame intake boundary, not a coalescing transport API.
- Before the oversized MQTT 3.1.1 PUBLISH topic-length intake at lines 1311–1337, establish the complete fixed header and an independently approved first octet, then bound the two-byte target against the actual capacity and frame total. Request exactly the missing count, not an expression that grows after partial progress. The plan deliberately does not inspect the topic-length value or validate topic, packet identifier, QoS, variable header or body.
- Commit only a positive transport result within the exact requested count. Negative/zero returns leave the extent unchanged and remain subject to the existing `esp_mqtt_handle_transport_read_error` and `mqtt_process_receive` behavior. An over-reported positive count is rejection; a return-value check cannot undo bytes already written by a transport violating the supplied buffer length.

## Narrow integration seam (not implemented in pinned source)

The caller owns the buffer, capacity, current actual populated extent, frame lifetime and native flag/type validation. When extent is zero the first-byte plan is exactly one byte. On subsequent entry, first check capacity/extent, safely validate the first byte using the pinned existing flag/type check, and supply that check's approval. `luma_rx_plan_fixed_prefix` is stateless; first-octet approval must refer to the same bytes/frame and be re-established on every re-entry, not a stale cached flag. Never use a caller-supplied optimistic approval as a trust decision.

Only an `INCOMPLETE` plan permits a read at its exact `read_offset`, with `read_count` (fixed-header plan: exactly one). The caller must retain the returned plan, same actual buffer, capacity, extent and exclusive ownership across that single native read. `luma_rx_commit_prefix_read` rejects stale/mismatching metadata, impossible stage/offset/count, and positive over-reporting. Negative/zero leaves extent unchanged for the native error/timeout policy. Replan after each positive read. Do not replay or fabricate plans, reuse a buffer across frames, or commit under concurrent writes; the C struct is not a native-authenticity token. Reject paths close/fail via existing owner policy rather than calling transport in this module. No pointer is exposed by the planner.

`READY` provides only fixed-size and total-frame length, with no further fixed-prefix read. The separate `luma_rx_plan_publish_topic_length` recomputes the prefix and accepts only the already-approved oversized PUBLISH type, in an explicitly MQTT 3.1.1 integration profile. Its readiness means the two topic-length prefix octets are populated; it does not authorize interpreting the topic length, variable-header length, packet identifier, payload, fragment or message dispatch. The actual receive path and its later arithmetic/read/fragment processing need further separately pinned tests and review.

The caller also must prove positive native return counts bounded by requests, validate actual native field widths/conversions, handle transport failures, and establish SDK/client migration and integration eligibility. No native object or SDK behavior is represented as tested here.

## Local actual execution and proposed public runner

Local MSVC x64 v17.14.42, `/std:c11 /TC /W4 /WX /O2`, both translation units compiled, program exit 0; **2863 deterministic assertions PASS**. The independent mutation driver repeated the baseline and actually compiled **12/12 distinct source mutants**, each explicitly rejected by fixture assertion exit 2; no compiler failure, crash or timeout accepted. No SDK/transport/network/physical execution. This is an actual local portable result only.

For independently recorded GCC/Clang on standard public runners, execute separately in the same folder using a fresh output path outside the source checkout:

```sh
gcc -std=c11 -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pedantic \
  -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
  mqtt_receive_prefix.c test_mqtt_receive_prefix.c -o "$RUNNER_TEMP/ev152-gcc"
ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$RUNNER_TEMP/ev152-gcc"
```

Repeat with `clang` and a distinct executable. At this checkpoint those two runner tests are **NOT RUN**. Preserve compilation/exit/stdout/stderr and exact source/checkout hash evidence. Controls cover canonical boundaries and every split, partial/zero/negative/over-reported read, exhausted capacity, invalid approval, truncated/rejected length, no reading after readiness, re-entry after body bytes, oversized PUBLISH topic length-prefix exact two/one-byte planning, and inconsistent/stale commit metadata. No actual packet transport, client, broker, or SDK.

The independent compiled mutation driver at `tests/qualification/test_mqtt_receive_prefix_mutants.py` can run via `python3 -B tests/qualification/test_mqtt_receive_prefix_mutants.py --root <repo> --compiler gcc` (repeat for Clang; each builds baseline + 12 single-anchor mutants with ASan+UBSan). It accepts only exact assertion rejection after actual compilation; a sanitizer finding, compile error, crash, timeout, or unexpected return fails the driver. For local MSVC it supports `--source-dir` and `--msvc`.

Actual local MSVC x64 C11 baseline 2863 deterministic assertions PASS and 12/12 compiled mutation assertions rejected; no GCC/Clang or vendor execution locally. Linux runner additionally uses explicit non-PIE host sanitizer configuration; no native meaning.
