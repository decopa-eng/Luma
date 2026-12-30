#include <limits.h>
#include "mqtt_receive_prefix.h"

/*
 * Isolated candidate for the pinned native receive adapter (MQTT 3.1.1).
 * The owner must retain exclusive access to the actual populated receive
 * buffer and transport. A nonconforming transport that writes beyond its
 * requested count cannot be repaired by checking its returned count.
 */
static int mqtt_message_receive(esp_mqtt_client_handle_t client, int read_poll_timeout_ms)
{
    if (client == NULL) {
        return -2;
    }
    uint8_t *const buffer = client->mqtt_state.in_buffer;
    const int signed_capacity = client->mqtt_state.in_buffer_length;
    esp_transport_handle_t t = client->transport;
    client->mqtt_state.message_length = 0;
    if (buffer == NULL || signed_capacity < 2) {
        goto err;
    }
    const size_t capacity = (size_t)signed_capacity;
    size_t extent = client->mqtt_state.in_buffer_read_len;
    if (extent > capacity) {
        goto err;
    }

    /* On each resume, reparse the fixed header from its beginning. Never
     * infer continuation from the last byte of a partially buffered body. */
    luma_rx_prefix_plan_t fixed;
    for (;;) {
        const bool approved = extent != 0U && mqtt_has_valid_msg_hdr(buffer, 1U) != 0;
        fixed = luma_rx_plan_fixed_prefix(buffer, capacity, extent, approved);
        if (fixed.status == LUMA_RX_PREFIX_REJECT) {
            goto err;
        }
        if (fixed.status == LUMA_RX_PREFIX_READY) {
            break;
        }
        if (fixed.status != LUMA_RX_PREFIX_INCOMPLETE ||
                fixed.read_offset != extent || fixed.read_count == 0U ||
                fixed.read_count > capacity - extent ||
                fixed.read_count > (size_t)INT_MAX) {
            goto err;
        }
        const int received = esp_transport_read(t, (char *)(buffer + fixed.read_offset),
                                                (int)fixed.read_count, read_poll_timeout_ms);
        const luma_rx_read_result_t append = luma_rx_commit_prefix_read(&fixed, capacity,
                                                                      extent, received);
        if (received <= 0) {
            if (append.status != LUMA_RX_READ_UNCHANGED || append.next_extent != extent) {
                goto err;
            }
            return esp_mqtt_handle_transport_read_error(received, client, extent != 0U);
        }
        if (append.status != LUMA_RX_READ_APPENDED) {
            goto err;
        }
        extent = append.next_extent;
        client->mqtt_state.in_buffer_read_len = extent;
    }

    const size_t declared = fixed.frame_total;
    const uint8_t type = mqtt_get_type(buffer);
    const uint8_t qos = mqtt_get_qos(buffer);
    const bool mqtt3 = client->mqtt_state.connection.information.protocol_ver != MQTT_PROTOCOL_V_5;
    if (fixed.fixed_size < 2U || fixed.fixed_size > extent ||
            declared < extent || declared > (size_t)INT_MAX) {
        goto err;
    }
    /* The existing pre-connected MQTT 3.x CONNACK consumer reads its return
     * code at a fixed offset. Do not return a short/overlong legacy CONNACK. */
    if (mqtt3 && type == MQTT_MSG_TYPE_CONNACK &&
            (fixed.fixed_size != 2U || declared != 4U)) {
        goto err;
    }
    client->mqtt_state.message_length = declared;
    const size_t target = declared > capacity ? capacity : declared;
    if (declared > capacity) {
        /* MQTT 5 property headers and other oversized protocol packets have
         * not been qualified by this planner; fail closed for this candidate. */
        if (type != MQTT_MSG_TYPE_PUBLISH ||
                client->mqtt_state.connection.information.protocol_ver != MQTT_PROTOCOL_V_3_1_1) {
            goto err;
        }
        luma_rx_prefix_plan_t topic = luma_rx_plan_publish_topic_length(buffer, capacity,
                                                                      extent, true);
        if (topic.status == LUMA_RX_PREFIX_INCOMPLETE) {
            if (topic.read_offset != extent || topic.read_count == 0U ||
                    topic.read_count > capacity - extent ||
                    topic.read_count > (size_t)INT_MAX) {
                goto err;
            }
            const int received = esp_transport_read(t, (char *)(buffer + topic.read_offset),
                                                    (int)topic.read_count, read_poll_timeout_ms);
            const luma_rx_read_result_t append = luma_rx_commit_prefix_read(&topic, capacity,
                                                                          extent, received);
            if (received <= 0) {
                if (append.status != LUMA_RX_READ_UNCHANGED || append.next_extent != extent) {
                    goto err;
                }
                return esp_mqtt_handle_transport_read_error(received, client, true);
            }
            if (append.status != LUMA_RX_READ_APPENDED) {
                goto err;
            }
            extent = append.next_extent;
            client->mqtt_state.in_buffer_read_len = extent;
            if (extent < topic.topic_length_prefix_end) {
                return 0;
            }
            topic = luma_rx_plan_publish_topic_length(buffer, capacity, extent, true);
        }
        /* Prove the entire topic plus optional packet ID can fit the first
         * fragment before requesting any remaining fragment bytes. */
        if (topic.status != LUMA_RX_PREFIX_READY ||
                topic.fixed_size != fixed.fixed_size || topic.frame_total != declared ||
                topic.topic_length_prefix_end != fixed.fixed_size + 2U ||
                topic.topic_length_prefix_end > extent ||
                topic.topic_length_prefix_end > target) {
            goto err;
        }
        const size_t topic_start = topic.topic_length_prefix_end;
        const size_t topic_len = ((size_t)buffer[topic_start - 2U] << 8U) |
                                 (size_t)buffer[topic_start - 1U];
        const size_t id_len = qos > 0U ? 2U : 0U;
        if (topic_len == 0U || topic_len > target - topic_start ||
                id_len > target - topic_start - topic_len) {
            goto err;
        }
    }
    if (extent > target) {
        goto err;
    }
    if (extent < target) {
        /* Request only actual remaining space in this frame or first fragment. */
        const size_t missing = target - extent;
        if (missing > (size_t)INT_MAX) {
            goto err;
        }
        const int received = esp_transport_read(t, (char *)(buffer + extent), (int)missing,
                                                read_poll_timeout_ms);
        if (received <= 0) {
            return esp_mqtt_handle_transport_read_error(received, client, true);
        }
        if ((size_t)received > missing) {
            goto err;
        }
        extent += (size_t)received;
        client->mqtt_state.in_buffer_read_len = extent;
        if (extent < target) {
            return 0;
        }
    }

    /* Verify actual read extent before the legacy direct PUBLISH consumer.
     * This includes complete and fragmented messages; empty data is valid,
     * but a zero-length topic or a QoS packet ID of zero is not. */
    if (mqtt3 && type == MQTT_MSG_TYPE_PUBLISH) {
        if (extent < fixed.fixed_size || extent - fixed.fixed_size < 2U) {
            goto err;
        }
        const size_t topic_start = fixed.fixed_size + 2U;
        const size_t topic_len = ((size_t)buffer[topic_start - 2U] << 8U) |
                                 (size_t)buffer[topic_start - 1U];
        if (topic_len == 0U || topic_len > extent - topic_start) {
            goto err;
        }
        const size_t id_start = topic_start + topic_len;
        if (qos > 0U && (extent - id_start < 2U ||
                (buffer[id_start] == 0U && buffer[id_start + 1U] == 0U))) {
            goto err;
        }
    }
    ESP_LOGV(TAG, "%s: transport_read():%"NEWLIB_NANO_COMPAT_FORMAT" %"NEWLIB_NANO_COMPAT_FORMAT, __func__,
             NEWLIB_NANO_COMPAT_CAST(extent), NEWLIB_NANO_COMPAT_CAST(declared));
    return 1;

err:
    client->mqtt_state.message_length = 0;
    esp_mqtt_client_dispatch_transport_error(client);
    return -2;
}
