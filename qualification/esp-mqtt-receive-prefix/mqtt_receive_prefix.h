#ifndef LUMA_MQTT_RECEIVE_PREFIX_H
#define LUMA_MQTT_RECEIVE_PREFIX_H

/* Isolated receive-prefix qualification; no SDK, I/O, allocation or body admission. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    LUMA_RX_PREFIX_REJECT = 0,
    LUMA_RX_PREFIX_INCOMPLETE,
    LUMA_RX_PREFIX_READY
} luma_rx_prefix_status_t;

typedef enum {
    LUMA_RX_PHASE_NONE = 0,
    LUMA_RX_PHASE_FIXED,
    LUMA_RX_PHASE_PUBLISH_TOPIC_LENGTH
} luma_rx_prefix_phase_t;

typedef struct {
    luma_rx_prefix_status_t status;
    luma_rx_prefix_phase_t phase;
    size_t capacity;
    size_t observed_extent;
    size_t read_offset;
    size_t read_count;
    size_t fixed_size;
    size_t frame_total;
    size_t topic_length_prefix_end;
} luma_rx_prefix_plan_t;

typedef enum {
    LUMA_RX_READ_REJECT = 0,
    LUMA_RX_READ_UNCHANGED,
    LUMA_RX_READ_APPENDED
} luma_rx_read_status_t;

typedef struct {
    luma_rx_read_status_t status;
    size_t next_extent;
} luma_rx_read_result_t;

/* Buffer begins at this frame (not a coalesced next frame). Extent denotes
 * actual bytes populated and must be <= actual capacity. No pointer returned.
 * When extent != 0, caller must authenticate the approval of the first byte
 * with its existing MQTT flag/type validation, on every re-entry. */
luma_rx_prefix_plan_t luma_rx_plan_fixed_prefix(const uint8_t *buffer,
                                               size_t capacity,
                                               size_t extent,
                                               bool first_octet_approved);

/* Separate oversized MQTT 3.1.1 PUBLISH branch: only read its two topic-length
 * prefix octets. READY does not validate topic length, packet ID, variable
 * header or body; no complete-frame/callback/fragment admission. */
luma_rx_prefix_plan_t luma_rx_plan_publish_topic_length(const uint8_t *buffer,
                                                       size_t capacity,
                                                       size_t extent,
                                                       bool first_octet_approved);

/* Exact pending plan must be the one issued for the same unchanged extent,
 * capacity, buffer and frame. Caller prevents substitution/concurrent writes.
 * Negative/zero transport returns leave extent unchanged for owner-specific
 * timeout/error handling; never interpret them as successful progress.
 * Positive count above requested count is rejected; this cannot undo an
 * already-performed out-of-bounds write by a nonconforming transport. */
luma_rx_read_result_t luma_rx_commit_prefix_read(const luma_rx_prefix_plan_t *plan,
                                                 size_t capacity,
                                                 size_t extent,
                                                 int read_result);

#endif
