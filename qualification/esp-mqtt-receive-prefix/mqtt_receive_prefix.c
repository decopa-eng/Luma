#include "mqtt_receive_prefix.h"

static luma_rx_prefix_plan_t rejected(void)
{
    return (luma_rx_prefix_plan_t){0};
}

static luma_rx_prefix_plan_t fixed_incomplete(size_t capacity, size_t extent)
{
    if (extent >= capacity || extent >= 5U) {
        return rejected();
    }
    return (luma_rx_prefix_plan_t){
        .status = LUMA_RX_PREFIX_INCOMPLETE,
        .phase = LUMA_RX_PHASE_FIXED,
        .capacity = capacity,
        .observed_extent = extent,
        .read_offset = extent,
        .read_count = 1U,
    };
}

luma_rx_prefix_plan_t luma_rx_plan_fixed_prefix(const uint8_t *buffer,
                                               size_t capacity,
                                               size_t extent,
                                               bool first_octet_approved)
{
    /* MQTT fixed header needs at least two bytes; refuse before access. */
    if (buffer == NULL || capacity < 2U || extent > capacity) {
        return rejected();
    }
    if (extent == 0U) {
        return fixed_incomplete(capacity, extent);
    }
    if (!first_octet_approved) {
        return rejected();
    }

    uint32_t remaining = 0U;
    for (size_t group = 0U; group < 4U; ++group) {
        const size_t index = group + 1U;
        if (index >= extent) {
            return fixed_incomplete(capacity, extent);
        }
        const uint8_t length_octet = buffer[index];
        const uint32_t digit = (uint32_t)(length_octet & UINT8_C(0x7f));
        remaining |= digit << (7U * group);
        if ((length_octet & UINT8_C(0x80)) != 0U) {
            continue;
        }
        /* Canonical MQTT variable-byte integer; high group may not be zero
         * if the encoding uses more than one group. */
        if (group != 0U && digit == 0U) {
            return rejected();
        }
        const size_t fixed_size = index + 1U;
        if ((uintmax_t)remaining > (uintmax_t)(SIZE_MAX - fixed_size)) {
            return rejected();
        }
        const size_t frame_total = fixed_size + (size_t)remaining;
        if (extent > frame_total) {
            return rejected();
        }
        return (luma_rx_prefix_plan_t){
            .status = LUMA_RX_PREFIX_READY,
            .phase = LUMA_RX_PHASE_FIXED,
            .capacity = capacity,
            .observed_extent = extent,
            .fixed_size = fixed_size,
            .frame_total = frame_total,
        };
    }
    /* Continuation still set after four groups: do not request another byte. */
    return rejected();
}

luma_rx_prefix_plan_t luma_rx_plan_publish_topic_length(const uint8_t *buffer,
                                                       size_t capacity,
                                                       size_t extent,
                                                       bool first_octet_approved)
{
    const luma_rx_prefix_plan_t fixed = luma_rx_plan_fixed_prefix(buffer, capacity,
                                                                extent,
                                                                first_octet_approved);
    if (fixed.status != LUMA_RX_PREFIX_READY || fixed.frame_total <= capacity) {
        return rejected();
    }
    /* Access is now authorized by fixed READY (at least two populated bytes). */
    if ((buffer[0] & UINT8_C(0xf0)) != UINT8_C(0x30)) {
        return rejected();
    }
    if (capacity - fixed.fixed_size < 2U || fixed.frame_total - fixed.fixed_size < 2U) {
        return rejected();
    }
    const size_t target = fixed.fixed_size + 2U;
    luma_rx_prefix_plan_t result = fixed;
    result.phase = LUMA_RX_PHASE_PUBLISH_TOPIC_LENGTH;
    result.topic_length_prefix_end = target;
    if (extent < target) {
        result.status = LUMA_RX_PREFIX_INCOMPLETE;
        result.read_offset = extent;
        result.read_count = target - extent;
    }
    return result;
}

luma_rx_read_result_t luma_rx_commit_prefix_read(const luma_rx_prefix_plan_t *plan,
                                                 size_t capacity,
                                                 size_t extent,
                                                 int read_result)
{
    const luma_rx_read_result_t reject = { LUMA_RX_READ_REJECT, extent };
    if (plan == NULL || plan->status != LUMA_RX_PREFIX_INCOMPLETE ||
            plan->capacity != capacity || plan->observed_extent != extent ||
            plan->read_offset != extent || extent >= capacity ||
            plan->read_count == 0U || plan->read_count > capacity - extent) {
        return reject;
    }
    if (plan->phase == LUMA_RX_PHASE_FIXED) {
        if (capacity < 2U || extent >= 5U || plan->read_count != 1U ||
                plan->fixed_size != 0U || plan->frame_total != 0U ||
                plan->topic_length_prefix_end != 0U) {
            return reject;
        }
    } else if (plan->phase == LUMA_RX_PHASE_PUBLISH_TOPIC_LENGTH) {
        if (plan->fixed_size < 2U || plan->fixed_size > 5U ||
                extent < plan->fixed_size || plan->frame_total <= capacity ||
                plan->topic_length_prefix_end != plan->fixed_size + 2U ||
                plan->topic_length_prefix_end > capacity ||
                extent >= plan->topic_length_prefix_end ||
                plan->read_count != plan->topic_length_prefix_end - extent) {
            return reject;
        }
    } else {
        return reject;
    }

    if (read_result <= 0) {
        return (luma_rx_read_result_t){ LUMA_RX_READ_UNCHANGED, extent };
    }
    if ((uintmax_t)read_result > (uintmax_t)plan->read_count) {
        return reject;
    }
    return (luma_rx_read_result_t){ LUMA_RX_READ_APPENDED, extent + (size_t)read_result };
}
