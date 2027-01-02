/* Isolated qualification-only replacement for the fixed-header length helper.
 * Not vendor adoption and not a standalone MQTT client receive-path remedy.
 * Return zero and clear the fixed-header extent for an incomplete or rejected
 * header; valid canonical length may include body bytes not in this prefix.
 */
size_t mqtt_get_total_length(const uint8_t *buffer, size_t length, int *fixed_size_len)
{
    if (fixed_size_len != NULL) {
        *fixed_size_len = 0;
    }
    if (buffer == NULL || length < 2) {
        return 0;
    }
    uint32_t remaining = 0;
    for (size_t group = 0; group < 4 && group + 1 < length; ++group) {
        const uint8_t octet = buffer[group + 1];
        const uint32_t value = (uint32_t)(octet & 0x7fU);
        remaining |= value << (7U * (unsigned)group);
        if ((octet & 0x80U) == 0) {
            if (group != 0 && value == 0) {
                return 0;
            }
            const size_t fixed = group + 2;
            if (fixed_size_len != NULL) {
                *fixed_size_len = (int)fixed;
            }
            return fixed + (size_t)remaining;
        }
    }
    return 0;
}
