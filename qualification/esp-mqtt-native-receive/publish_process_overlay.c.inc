    // Receive-ready must describe actual populated bytes, not the declared
    // packet total (which may exceed capacity for an oversized PUBLISH).
    uint8_t *buffer = client->mqtt_state.in_buffer;
    const int capacity_signed = client->mqtt_state.in_buffer_length;
    const size_t actual = client->mqtt_state.in_buffer_read_len;
    const size_t read_len = client->mqtt_state.message_length;
    if (buffer == NULL || capacity_signed <= 0 || actual < 2U ||
            actual > (size_t)capacity_signed || actual > read_len) {
        return ESP_FAIL;
    }

    msg_type = mqtt_get_type(buffer);
    msg_qos = mqtt_get_qos(buffer);
    if (msg_type == MQTT_MSG_TYPE_PUBLISH &&
            client->mqtt_state.connection.information.protocol_ver != MQTT_PROTOCOL_V_5 &&
            !luma_qualification_publish_receive_ready(client)) {
        ESP_LOGE(TAG, "%s: rejected incoherent MQTT 3.x PUBLISH before delivery", __func__);
        return ESP_FAIL;
    }
    if (msg_type != MQTT_MSG_TYPE_PUBLISH && actual != read_len) {
        return ESP_FAIL;
    }
    // Non-PUBLISH identifier inputs are unchanged for complete frames only.
    const size_t id_extent = actual;
    if (client->mqtt_state.connection.information.protocol_ver == MQTT_PROTOCOL_V_5) {
#ifdef MQTT_PROTOCOL_5
        msg_id = mqtt5_get_id(buffer, id_extent);
#endif
    } else {
        msg_id = mqtt_get_id(buffer, id_extent);
    }

