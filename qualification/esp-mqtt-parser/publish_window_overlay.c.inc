/* EV153: isolated direct MQTT 3.1.1 PUBLISH window candidate.
 * Requires the EV150 canonical fixed-length helper overlay. Every extent
 * supplied here is ACTUAL readable bytes, never buffer capacity or a
 * declared length. No transport, task, callback, allocation or ownership.
 */
typedef struct {
    size_t topic_offset;
    size_t topic_length;
    size_t data_offset;
    size_t data_length;
    uint16_t id;
} luma_qualification_publish_window_t;

static bool luma_qualification_publish_window(uint8_t *buffer, size_t extent,
                                             luma_qualification_publish_window_t *window)
{
    if (buffer == NULL || window == NULL || extent < 2U ||
            mqtt_get_type(buffer) != MQTT_MSG_TYPE_PUBLISH ||
            !mqtt_has_valid_msg_hdr(buffer, extent)) {
        return false;
    }

    int fixed_signed = 0;
    const size_t total = mqtt_get_total_length(buffer, extent, &fixed_signed);
    if (fixed_signed < 2) {
        return false;
    }
    const size_t fixed = (size_t)fixed_signed;
    const size_t limit = total < extent ? total : extent;
    if (fixed > limit || limit - fixed < 2U) {
        return false;
    }

    const size_t topic_length = (size_t)buffer[fixed] * 256U +
                                (size_t)buffer[fixed + 1U];
    const size_t topic_offset = fixed + 2U;
    if (topic_length == 0U || topic_length > limit - topic_offset) {
        return false;
    }

    size_t data_offset = topic_offset + topic_length;
    uint16_t id = 0;
    if (mqtt_get_qos(buffer) != 0) {
        if (limit - data_offset < 2U) {
            return false;
        }
        id = (uint16_t)((uint16_t)buffer[data_offset] * 256U +
                        (uint16_t)buffer[data_offset + 1U]);
        if (id == 0U) {
            return false;
        }
        data_offset += 2U;
    }

    /* Complete variable header, body may remain fragmented. An empty
     * prefix is valid; the returned data pointer is then not dereferenced.
     */
    *window = (luma_qualification_publish_window_t){
        topic_offset, topic_length, data_offset, limit - data_offset, id
    };
    return true;
}

bool mqtt_header_complete(uint8_t *buffer, size_t buffer_length)
{
    luma_qualification_publish_window_t window;
    return luma_qualification_publish_window(buffer, buffer_length, &window);
}

char *mqtt_get_publish_topic(uint8_t *buffer, size_t *length)
{
    if (length == NULL) {
        return NULL;
    }
    const size_t extent = *length;
    *length = 0;
    luma_qualification_publish_window_t window;
    if (!luma_qualification_publish_window(buffer, extent, &window)) {
        return NULL;
    }
    *length = window.topic_length;
    return (char *)(buffer + window.topic_offset);
}

char *mqtt_get_publish_data(uint8_t *buffer, size_t *length)
{
    if (length == NULL) {
        return NULL;
    }
    const size_t extent = *length;
    *length = 0;
    luma_qualification_publish_window_t window;
    if (!luma_qualification_publish_window(buffer, extent, &window)) {
        return NULL;
    }
    *length = window.data_length;
    return (char *)(buffer + window.data_offset);
}
