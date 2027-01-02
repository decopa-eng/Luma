#include "mqtt_receive_prefix.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t assertions;
#define CHECK(condition) do { \
    ++assertions; \
    if (!(condition)) { \
        fprintf(stderr, "receive-prefix check failed at %d: %s\n", __LINE__, #condition); \
        exit(2); \
    } \
} while (0)

static void rejected(luma_rx_prefix_plan_t plan)
{
    CHECK(plan.status == LUMA_RX_PREFIX_REJECT);
    CHECK(plan.phase == LUMA_RX_PHASE_NONE);
    CHECK(plan.read_count == 0U);
    CHECK(plan.read_offset == 0U);
    CHECK(plan.fixed_size == 0U);
    CHECK(plan.frame_total == 0U);
    CHECK(plan.topic_length_prefix_end == 0U);
}

static void incomplete(luma_rx_prefix_plan_t plan, luma_rx_prefix_phase_t phase,
                       size_t capacity, size_t extent, size_t count)
{
    CHECK(plan.status == LUMA_RX_PREFIX_INCOMPLETE);
    CHECK(plan.phase == phase);
    CHECK(plan.capacity == capacity);
    CHECK(plan.observed_extent == extent);
    CHECK(plan.read_offset == extent);
    CHECK(plan.read_count == count);
    CHECK(count <= capacity - extent);
}

static void ready(luma_rx_prefix_plan_t plan, luma_rx_prefix_phase_t phase,
                  size_t capacity, size_t extent, size_t fixed, size_t frame)
{
    CHECK(plan.status == LUMA_RX_PREFIX_READY);
    CHECK(plan.phase == phase);
    CHECK(plan.capacity == capacity);
    CHECK(plan.observed_extent == extent);
    CHECK(plan.read_count == 0U);
    CHECK(plan.read_offset == 0U);
    CHECK(plan.fixed_size == fixed);
    CHECK(plan.frame_total == frame);
}

static void read_result(luma_rx_read_result_t result, luma_rx_read_status_t status,
                        size_t extent)
{
    CHECK(result.status == status);
    CHECK(result.next_extent == extent);
}

/* Fixture-only independent canonical encoder, not a transport sender. */
static size_t literal_prefix(uint8_t buffer[5], uint8_t octet, uint32_t remaining)
{
    size_t size = 1U;
    buffer[0] = octet;
    do {
        uint32_t digit = remaining % 128U;
        remaining /= 128U;
        if (remaining != 0U) {
            digit += 128U;
        }
        CHECK(size < 5U);
        buffer[size++] = (uint8_t)digit;
    } while (remaining != 0U);
    return size;
}

static void all_canonical_splits(void)
{
    const uint32_t values[] = { 0U, 1U, 63U, 127U, 128U, 129U, 16383U, 16384U,
                               2097151U, 2097152U, UINT32_C(268435455) };
    for (size_t test = 0U; test < sizeof values / sizeof values[0]; ++test) {
        uint8_t canonical[5] = {0};
        uint8_t buffer[16] = {0};
        const size_t size = literal_prefix(canonical, UINT8_C(0x30), values[test]);
        size_t extent = 0U;
        while (extent < size) {
            const bool approved = extent != 0U;
            const luma_rx_prefix_plan_t plan = luma_rx_plan_fixed_prefix(buffer, sizeof buffer,
                                                                        extent, approved);
            incomplete(plan, LUMA_RX_PHASE_FIXED, sizeof buffer, extent, 1U);
            CHECK(plan.fixed_size == 0U && plan.frame_total == 0U);
            read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, extent, 0),
                        LUMA_RX_READ_UNCHANGED, extent);
            read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, extent, -1),
                        LUMA_RX_READ_UNCHANGED, extent);
            read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, extent, INT_MIN),
                        LUMA_RX_READ_UNCHANGED, extent);
            read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, extent, 2),
                        LUMA_RX_READ_REJECT, extent);
            read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, extent, INT_MAX),
                        LUMA_RX_READ_REJECT, extent);
            /* Only populate the simulated byte approved by the actual plan. */
            buffer[plan.read_offset] = canonical[extent];
            read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, extent, 1),
                        LUMA_RX_READ_APPENDED, extent + 1U);
            ++extent;
        }
        const luma_rx_prefix_plan_t complete = luma_rx_plan_fixed_prefix(buffer, sizeof buffer,
                                                                          extent, true);
        const size_t frame = size + (size_t)values[test];
        ready(complete, LUMA_RX_PHASE_FIXED, sizeof buffer, extent, size, frame);
        read_result(luma_rx_commit_prefix_read(&complete, sizeof buffer, extent, 1),
                    LUMA_RX_READ_REJECT, extent);
        /* Re-entry after already-read body bytes: last byte is irrelevant. */
        for (size_t more = extent; more < frame && more < sizeof buffer; ++more) {
            buffer[more] = UINT8_C(0x80);
            ready(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, more + 1U, true),
                  LUMA_RX_PHASE_FIXED, sizeof buffer, more + 1U, size, frame);
            buffer[more] = UINT8_C(0x00);
            ready(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, more + 1U, true),
                  LUMA_RX_PHASE_FIXED, sizeof buffer, more + 1U, size, frame);
        }
    }
}

static void bounds_and_rejection(void)
{
    uint8_t buffer[8] = { UINT8_C(0x30), UINT8_C(0x80), UINT8_C(0x01) };
    rejected(luma_rx_plan_fixed_prefix(NULL, sizeof buffer, 0U, false));
    rejected(luma_rx_plan_fixed_prefix(buffer, 0U, 0U, false));
    rejected(luma_rx_plan_fixed_prefix(buffer, 1U, 0U, false));
    rejected(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, sizeof buffer + 1U, true));
    rejected(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, SIZE_MAX, true));
    rejected(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, 1U, false));
    rejected(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, 3U, false));
    rejected(luma_rx_plan_fixed_prefix(buffer, 2U, 2U, true));
    ready(luma_rx_plan_fixed_prefix(buffer, 3U, 3U, true), LUMA_RX_PHASE_FIXED,
          3U, 3U, 3U, 131U);

    /* Rejected length grammar controls; no transport or packet emission. */
    buffer[2] = 0U;
    rejected(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, 3U, true));
    memset(buffer + 1U, 0x80, 4U);
    rejected(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, 5U, true));
    buffer[1] = 0U;
    rejected(luma_rx_plan_fixed_prefix(buffer, sizeof buffer, 3U, true));
}

static void topic_length_exact_reads(void)
{
    uint8_t buffer[8] = { UINT8_C(0x30), 20U };
    luma_rx_prefix_plan_t plan = luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 2U, true);
    incomplete(plan, LUMA_RX_PHASE_PUBLISH_TOPIC_LENGTH, sizeof buffer, 2U, 2U);
    CHECK(plan.fixed_size == 2U && plan.frame_total == 22U && plan.topic_length_prefix_end == 4U);
    read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, 2U, 0), LUMA_RX_READ_UNCHANGED, 2U);
    read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, 2U, -2), LUMA_RX_READ_UNCHANGED, 2U);
    read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, 2U, 3), LUMA_RX_READ_REJECT, 2U);
    read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, 2U, 2), LUMA_RX_READ_APPENDED, 4U);
    /* Alternative simulated one-byte short read then exact one-byte request. */
    buffer[2] = UINT8_C(0x80);
    read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, 2U, 1), LUMA_RX_READ_APPENDED, 3U);
    plan = luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 3U, true);
    incomplete(plan, LUMA_RX_PHASE_PUBLISH_TOPIC_LENGTH, sizeof buffer, 3U, 1U);
    read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, 3U, 2), LUMA_RX_READ_REJECT, 3U);
    buffer[3] = 1U;
    read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, 3U, 1), LUMA_RX_READ_APPENDED, 4U);
    plan = luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 4U, true);
    ready(plan, LUMA_RX_PHASE_PUBLISH_TOPIC_LENGTH, sizeof buffer, 4U, 2U, 22U);
    CHECK(plan.topic_length_prefix_end == 4U);
    CHECK(luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 5U, true).read_count == 0U);
    read_result(luma_rx_commit_prefix_read(&plan, sizeof buffer, 4U, 1), LUMA_RX_READ_REJECT, 4U);

    rejected(luma_rx_plan_publish_topic_length(buffer, 3U, 2U, true));
    rejected(luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 1U, true));
    rejected(luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 2U, false));
    buffer[0] = UINT8_C(0x20);
    rejected(luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 2U, true));
    buffer[0] = UINT8_C(0x30);
    buffer[1] = 4U;
    rejected(luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 2U, true));
    buffer[1] = UINT8_C(0x80);
    buffer[2] = UINT8_C(0x80);
    buffer[3] = UINT8_C(0x80);
    buffer[4] = 1U;
    plan = luma_rx_plan_publish_topic_length(buffer, 7U, 5U, true);
    incomplete(plan, LUMA_RX_PHASE_PUBLISH_TOPIC_LENGTH, 7U, 5U, 2U);
    CHECK(plan.topic_length_prefix_end == 7U && plan.fixed_size == 5U);
    rejected(luma_rx_plan_publish_topic_length(buffer, 6U, 5U, true));
}

static void invalid_commit_plan(void)
{
    uint8_t buffer[8] = { UINT8_C(0x30), 20U };
    luma_rx_prefix_plan_t original = luma_rx_plan_fixed_prefix(buffer, sizeof buffer, 1U, true);
    incomplete(original, LUMA_RX_PHASE_FIXED, sizeof buffer, 1U, 1U);
    read_result(luma_rx_commit_prefix_read(NULL, sizeof buffer, 1U, 1), LUMA_RX_READ_REJECT, 1U);
    read_result(luma_rx_commit_prefix_read(&original, sizeof buffer, 2U, 1), LUMA_RX_READ_REJECT, 2U);
    read_result(luma_rx_commit_prefix_read(&original, sizeof buffer - 1U, 1U, 1), LUMA_RX_READ_REJECT, 1U);
    read_result(luma_rx_commit_prefix_read(&original, sizeof buffer, SIZE_MAX, 1), LUMA_RX_READ_REJECT, SIZE_MAX);
    luma_rx_prefix_plan_t changed = original;
    changed.read_offset = 0U;
    read_result(luma_rx_commit_prefix_read(&changed, sizeof buffer, 1U, 1), LUMA_RX_READ_REJECT, 1U);
    changed = original;
    changed.read_count = 2U;
    read_result(luma_rx_commit_prefix_read(&changed, sizeof buffer, 1U, 1), LUMA_RX_READ_REJECT, 1U);
    changed = original;
    changed.read_count = SIZE_MAX;
    read_result(luma_rx_commit_prefix_read(&changed, sizeof buffer, 1U, 1), LUMA_RX_READ_REJECT, 1U);
    changed = original;
    changed.phase = LUMA_RX_PHASE_NONE;
    read_result(luma_rx_commit_prefix_read(&changed, sizeof buffer, 1U, 1), LUMA_RX_READ_REJECT, 1U);
    changed = original;
    changed.fixed_size = 2U;
    read_result(luma_rx_commit_prefix_read(&changed, sizeof buffer, 1U, 1), LUMA_RX_READ_REJECT, 1U);
    changed = luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 2U, true);
    changed.frame_total = sizeof buffer;
    read_result(luma_rx_commit_prefix_read(&changed, sizeof buffer, 2U, 1), LUMA_RX_READ_REJECT, 2U);
    changed = luma_rx_plan_publish_topic_length(buffer, sizeof buffer, 2U, true);
    changed.topic_length_prefix_end = 5U;
    read_result(luma_rx_commit_prefix_read(&changed, sizeof buffer, 2U, 1), LUMA_RX_READ_REJECT, 2U);
}

int main(void)
{
    all_canonical_splits();
    bounds_and_rejection();
    topic_length_exact_reads();
    invalid_commit_plan();
    printf("MQTT receive-prefix contract PASS: %zu deterministic assertions (no SDK/transport)\n", assertions);
    return 0;
}
