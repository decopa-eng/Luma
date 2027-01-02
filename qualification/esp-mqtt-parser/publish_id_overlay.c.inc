/* EV153: replace only function entry/guard and PUBLISH switch branch.
 * The remaining vendor mqtt_get_id cases are kept byte-for-byte.
 */
uint16_t mqtt_get_id(uint8_t *buffer, size_t length)
{
    if (buffer == NULL || length == 0U) {
        return 0;
    }

    switch (mqtt_get_type(buffer)) {
    case MQTT_MSG_TYPE_PUBLISH: {
        luma_qualification_publish_window_t window;
        return luma_qualification_publish_window(buffer, length, &window) ?
               window.id : 0U;
    }
