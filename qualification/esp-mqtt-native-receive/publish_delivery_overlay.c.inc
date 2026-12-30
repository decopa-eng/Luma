/* EV154 qualification-only matching caller for the EV150/153 helper
 * candidates. Receive readiness is a complete actual-readable prefix:
 * min(declared packet total, actual buffer capacity). This proves framing
 * and the admitted MQTT 3.x PUBLISH variable-header window only.
 */
#include <limits.h>

static bool luma_qualification_publish_receive_ready(esp_mqtt_client_handle_t client)
{
    if (client->mqtt_state.connection.information.protocol_ver != MQTT_PROTOCOL_V_3_1 &&
            client->mqtt_state.connection.information.protocol_ver != MQTT_PROTOCOL_V_3_1_1) {
        return false;
    }
    uint8_t *buffer = client->mqtt_state.in_buffer;
    const int capacity_signed = client->mqtt_state.in_buffer_length;
    const size_t actual = client->mqtt_state.in_buffer_read_len;
    const size_t declared = client->mqtt_state.message_length;
    if (buffer == NULL || capacity_signed <= 0 || actual < 2U) {
        return false;
    }
    const size_t capacity = (size_t)capacity_signed;
    if (actual > capacity || actual > declared || declared > (size_t)INT_MAX ||
            actual != (declared < capacity ? declared : capacity)) {
        return false;
    }
    if (mqtt_get_type(buffer) != MQTT_MSG_TYPE_PUBLISH ||
            !mqtt_has_valid_msg_hdr(buffer, actual)) {
        return false;
    }
    int fixed = 0;
    if (mqtt_get_total_length(buffer, actual, &fixed) != declared || fixed < 2 ||
            !mqtt_header_complete(buffer, actual)) {
        return false;
    }
    const uint16_t id = mqtt_get_id(buffer, actual);
    return mqtt_get_qos(buffer) == 0 ? id == 0U : id != 0U;
}

static esp_err_t deliver_publish(esp_mqtt_client_handle_t client)
{
    uint8_t *msg_buf = client->mqtt_state.in_buffer;
    const int capacity_signed = client->mqtt_state.in_buffer_length;
    size_t msg_read_len = client->mqtt_state.in_buffer_read_len;
    const size_t msg_total_len = client->mqtt_state.message_length;
    size_t msg_topic_len = msg_read_len;
    size_t msg_data_len = msg_read_len;
    size_t msg_data_offset = 0;
    size_t saved_msg_topic_len = 0;
    char *saved_msg_topic = NULL;
    char *msg_topic = NULL;
    char *msg_data = NULL;

    if (msg_buf == NULL || capacity_signed <= 0 || msg_read_len < 2U) {
        return ESP_FAIL;
    }
    const size_t capacity = (size_t)capacity_signed;
    if (msg_read_len > capacity || msg_read_len > msg_total_len ||
            msg_total_len > (size_t)INT_MAX ||
            msg_read_len != (msg_total_len < capacity ? msg_total_len : capacity)) {
        return ESP_FAIL;
    }

    if (client->mqtt_state.connection.information.protocol_ver == MQTT_PROTOCOL_V_5) {
#ifdef MQTT_PROTOCOL_5
        if (esp_mqtt5_get_publish_data(client, msg_buf, msg_read_len, &msg_topic, &msg_topic_len, &msg_data, &msg_data_len) != ESP_OK) {
            ESP_LOGE(TAG, "%s: esp_mqtt5_get_publish_data() failed", __func__);
            return ESP_FAIL;
        }
#else
        return ESP_FAIL;
#endif
    } else {
        if (!luma_qualification_publish_receive_ready(client)) {
            ESP_LOGE(TAG, "%s: rejected incoherent MQTT 3.x PUBLISH prefix", __func__);
            return ESP_FAIL;
        }
        msg_topic = mqtt_get_publish_topic(msg_buf, &msg_topic_len);
        if (msg_topic == NULL || msg_topic_len == 0U) {
            ESP_LOGE(TAG, "%s: mqtt_get_publish_topic() failed", __func__);
            return ESP_FAIL;
        }
        // A valid empty payload prefix has a non-NULL, non-dereferenced pointer.
        msg_data = mqtt_get_publish_data(msg_buf, &msg_data_len);
        if (msg_data == NULL) {
            ESP_LOGE(TAG, "%s: mqtt_get_publish_data() failed", __func__);
            return ESP_FAIL;
        }
    }

    // No signed underflow/overflow in offsets or callback lengths.
    if (msg_topic_len > msg_read_len || msg_data_len > msg_read_len ||
            (msg_topic_len != 0U && msg_topic == NULL) ||
            (msg_data_len != 0U && msg_data == NULL)) {
        return ESP_FAIL;
    }
    const size_t total_data_len = msg_data_len + (msg_total_len - msg_read_len);

#ifdef CONFIG_MQTT_TOPIC_PRESENT_ALL_DATA_EVENTS
    // Preserve the exact topic byte window before any fragment overwrites it.
    // Allocate only on the existing optional fragmented-topic path.
    if (msg_read_len < msg_total_len && msg_topic_len != 0U) {
        saved_msg_topic = malloc(msg_topic_len + 1U);
        if (saved_msg_topic == NULL) {
            return ESP_ERR_NO_MEM;
        }
        memcpy(saved_msg_topic, msg_topic, msg_topic_len);
        saved_msg_topic[msg_topic_len] = '\0';
        saved_msg_topic_len = msg_topic_len;
    }
#endif

    client->event.retain = mqtt_get_retain(msg_buf);
    if (client->mqtt_state.connection.information.protocol_ver == MQTT_PROTOCOL_V_5) {
#ifdef MQTT_PROTOCOL_5
        client->event.msg_id = mqtt5_get_id(msg_buf, msg_read_len);
#endif
    } else {
        client->event.msg_id = mqtt_get_id(msg_buf, msg_read_len);
    }
    client->event.qos = mqtt_get_qos(msg_buf);
    client->event.dup = mqtt_get_dup(msg_buf);
    client->event.total_data_len = (int)total_data_len;

    esp_err_t result = ESP_OK;
    for (;;) {
        if (msg_data_offset > total_data_len ||
                msg_data_len > total_data_len - msg_data_offset) {
            result = ESP_FAIL;
            break;
        }

        client->event.event_id = MQTT_EVENT_DATA;
        client->event.data = msg_data_len > 0 ? msg_data : NULL;
        client->event.data_len = (int)msg_data_len;
        client->event.current_data_offset = (int)msg_data_offset;
        client->event.topic = msg_topic;
        client->event.topic_len = (int)msg_topic_len;
        esp_mqtt_dispatch_event(client);
        msg_data_offset += msg_data_len;

        if (msg_read_len == msg_total_len) {
            if (msg_data_offset != total_data_len) {
                result = ESP_FAIL;
            }
            break;
        }

        // Bound every request by actual capacity and declared remaining bytes.
        // The transport owns the request-size write contract; a bad reported
        // count can be rejected but cannot undo an already-invalid write.
        const size_t remaining = msg_total_len - msg_read_len;
        const size_t requested = remaining < capacity ? remaining : capacity;
        msg_data = (char *)msg_buf;
        msg_topic = saved_msg_topic;
        msg_topic_len = saved_msg_topic_len;
        const int ret = esp_transport_read(client->transport, msg_data,
                                           (int)requested, client->config->network_timeout_ms);
        if (ret <= 0) {
            // Incomplete fragment sequence cannot reach success/ACK/reset.
            (void)esp_mqtt_handle_transport_read_error(ret, client, true);
            result = ESP_FAIL;
            break;
        }
        if ((size_t)ret > requested) {
            esp_mqtt_client_dispatch_transport_error(client);
            result = ESP_FAIL;
            break;
        }
        msg_data_len = (size_t)ret;
        msg_read_len += msg_data_len;
    }
    free(saved_msg_topic);
    return result;
}
