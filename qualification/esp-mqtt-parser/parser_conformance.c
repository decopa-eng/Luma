/*
 * Isolated MQTT 3.1.1 helper conformance fixture. No transport, broker,
 * event-loop, client instance, SDK task, peripheral, or native API is used.
 * Compile the complete pinned vendor mqtt_msg.c translation unit separately.
 */
#include "mqtt_msg.h"
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(CHAR_BIT == 8, "octets required");
_Static_assert(sizeof(int) == 4, "32-bit host int required");
_Static_assert(sizeof(uint32_t) == 4, "fixed-width oracle required");
enum { MAX_LENGTH_BYTES = 4, TEST_BODY_BUDGET = 1024, PACKET_CAPACITY = 32 };

typedef enum {
    ORACLE_CANONICAL,
    ORACLE_INCOMPLETE,
    ORACLE_NONCANONICAL,
    ORACLE_OVER_WIDTH
} oracle_state_t;

typedef struct {
    oracle_state_t state;
    uint32_t remaining;
    size_t fixed;
} oracle_result_t;

static const char *oracle_name(oracle_state_t state)
{
    switch (state) {
    case ORACLE_CANONICAL: return "canonical";
    case ORACLE_INCOMPLETE: return "incomplete";
    case ORACLE_NONCANONICAL: return "noncanonical";
    case ORACLE_OVER_WIDTH: return "over_width";
    }
    return "unexpected";
}

/* Independent bounded variable-byte integer oracle. No vendor calls, no
 * signed shift or untrusted declared-payload allocation. Header-only input
 * is intentional: canonicality and body budget are distinct from whether
 * the body has actually arrived; this fixture is not a packet receiver.
 */
static oracle_result_t checked_header(const uint8_t *bytes, size_t extent)
{
    uint32_t value = 0, multiplier = 1;
    for (size_t i = 1; i <= MAX_LENGTH_BYTES; ++i) {
        if (i >= extent) return (oracle_result_t){ORACLE_INCOMPLETE, 0, 0};
        const uint32_t digit = (uint32_t)(bytes[i] & 127u);
        value += digit * multiplier;
        if (!(bytes[i] & 128u)) {
            if (i > 1 && !digit) return (oracle_result_t){ORACLE_NONCANONICAL, 0, 0};
            return (oracle_result_t){ORACLE_CANONICAL, value, i + 1};
        }
        if (i == MAX_LENGTH_BYTES) return (oracle_result_t){ORACLE_OVER_WIDTH, 0, 0};
        multiplier *= 128u;
    }
    return (oracle_result_t){ORACLE_OVER_WIDTH, 0, 0};
}

/* Valid canonical header builder. No body allocation or receive behavior. */
static size_t encode_header(uint8_t *bytes, uint8_t type, uint32_t remaining)
{
    size_t n = 0;
    bytes[n++] = type;
    do {
        uint8_t digit = (uint8_t)(remaining % 128u);
        remaining /= 128u;
        if (remaining) digit |= 128u;
        bytes[n++] = digit;
    } while (remaining && n <= MAX_LENGTH_BYTES);
    return n;
}

static int check_header(const char *name)
{
    uint8_t bytes[1 + MAX_LENGTH_BYTES + 1] = {0};
    size_t extent = 0;
    oracle_state_t expected = ORACLE_CANONICAL;
    static const struct { const char *name; uint32_t value; } canonical[] = {
        {"header-zero", 0u}, {"header-127", 127u}, {"header-128", 128u},
        {"header-budget", TEST_BODY_BUDGET}, {"header-policy-limit", TEST_BODY_BUDGET + 1u},
        {"header-16383", 16383u}, {"header-16384", 16384u},
        {"header-2097151", 2097151u}, {"header-2097152", 2097152u},
        {"header-protocol-max", 268435455u},
    };
    for (size_t i = 0; i < sizeof canonical / sizeof canonical[0]; ++i) {
        if (!strcmp(name, canonical[i].name)) {
            extent = encode_header(bytes, 0x30u, canonical[i].value);
            break;
        }
    }
    if (!extent && !strcmp(name, "header-incomplete-empty")) {
        bytes[0] = 0x30u; extent = 1; expected = ORACLE_INCOMPLETE;
    }
    if (!extent && !strcmp(name, "header-incomplete-group")) {
        extent = encode_header(bytes, 0x30u, 1u);
        bytes[extent - 1] |= 128u; expected = ORACLE_INCOMPLETE;
    }
    if (!extent && !strcmp(name, "header-noncanonical")) {
        extent = encode_header(bytes, 0x30u, 1u);
        bytes[extent - 1] |= 128u; bytes[extent++] = 0u;
        expected = ORACLE_NONCANONICAL;
    }
    if (!extent && !strcmp(name, "header-over-width")) {
        /* Bounded out-of-contract width category. The oracle rejects before
         * decoding an extra group. Direct helper observation runs alone in a
         * subprocess; this is not a receiver or network packet test.
         */
        bytes[0] = 0x30u;
        for (size_t i = 1; i <= MAX_LENGTH_BYTES + 1; ++i)
            bytes[i] = (uint8_t)(127u | (i <= MAX_LENGTH_BYTES ? 128u : 0u));
        extent = sizeof bytes;
        expected = ORACLE_OVER_WIDTH;
    }
    if (!extent) return 2;

    const oracle_result_t oracle = checked_header(bytes, extent);
    const bool protocol_ok = oracle.state == ORACLE_CANONICAL;
    const bool policy_ok = protocol_ok && oracle.remaining <= TEST_BODY_BUDGET;
    printf("{\"kind\":\"header\",\"case\":\"%s\",\"oracle\":\"%s\",\"policy\":\"%s\","
           "\"fixed\":%zu,\"remaining\":%lu,\"extent\":%zu}\n",
           name, oracle_name(oracle.state), policy_ok ? "admit" : "reject",
           oracle.fixed, (unsigned long)oracle.remaining, extent);
    fflush(stdout);
    if (oracle.state != expected) return 3;
    /* Every observation is isolated. For rejected oracle cases the helper's
     * numeric return is NOT described as successful packet acceptance. An
     * independent policy gate must reject such a result before use.
     */
    int fixed = -1;
    const size_t vendor_total = mqtt_get_total_length(bytes, extent, &fixed);
    const bool match = protocol_ok && fixed >= 0 && (size_t)fixed == oracle.fixed &&
                       vendor_total == oracle.fixed + (size_t)oracle.remaining;
    printf("{\"kind\":\"vendor_header\",\"case\":\"%s\",\"numeric_total\":%zu,"
           "\"fixed\":%d,\"canonical_match\":%s}\n",
           name, vendor_total, fixed, match ? "true" : "false");
    if (protocol_ok && !match) return 4;
    return 0;
}

/* Require exact pointer identity and proved extents before comparing bytes.
 * No comparison of unrelated pointer ordering, no untrusted span creation.
 */
static bool window_equal(const char *actual, size_t actual_len,
                         const uint8_t *packet, size_t extent,
                         size_t offset, const char *expected, size_t expected_len)
{
    if (offset > extent || expected_len > extent - offset || actual_len != expected_len) return false;
    if (!expected_len) return actual == NULL || actual == (const char *)packet + offset;
    return actual == (const char *)packet + offset && memcmp(actual, expected, expected_len) == 0;
}

static int check_publish(const char *name)
{
    const bool qos1 = !strcmp(name, "publish-qos1");
    const bool empty = !strcmp(name, "publish-empty");
    const bool partial = !strcmp(name, "publish-partial-prefix");
    if (!qos1 && !empty && !partial && strcmp(name, "publish-qos0")) return 2;
    const char topic[] = "demo";
    const char data[] = "xy";
    const size_t topic_size = sizeof topic - 1, prefix = empty ? 0 : sizeof data - 1;
    const uint32_t remaining = (uint32_t)(2 + topic_size + (qos1 ? 2 : 0) +
                                     (partial ? prefix + 2 : prefix));
    uint8_t packet[PACKET_CAPACITY] = {0};
    size_t extent = encode_header(packet, qos1 ? 0x32u : 0x30u, remaining);
    packet[extent++] = 0;
    packet[extent++] = (uint8_t)topic_size;
    const size_t topic_offset = extent;
    memcpy(packet + extent, topic, topic_size); extent += topic_size;
    if (qos1) { packet[extent++] = 0; packet[extent++] = 7; }
    const size_t data_offset = extent;
    memcpy(packet + extent, data, prefix); extent += prefix;
    size_t topic_len = extent, data_len = extent;
    const char *actual_topic = mqtt_get_publish_topic(packet, &topic_len);
    const char *actual_data = mqtt_get_publish_data(packet, &data_len);
    const bool topic_ok = window_equal(actual_topic, topic_len, packet, extent, topic_offset, topic, topic_size);
    const bool data_ok = window_equal(actual_data, data_len, packet, extent, data_offset, data, prefix);
    const bool complete = mqtt_header_complete(packet, extent);
    const uint16_t id = mqtt_get_id(packet, extent);
    const bool id_ok = id == (qos1 ? 7u : 0u);
    printf("{\"kind\":\"publish\",\"case\":\"%s\",\"topic_extent_ok\":%s,"
           "\"payload_extent_ok\":%s,\"header_complete\":%s,\"id_ok\":%s}\n",
           name, topic_ok ? "true" : "false", data_ok ? "true" : "false",
           complete ? "true" : "false", id_ok ? "true" : "false");
    return topic_ok && data_ok && complete && id_ok ? 0 : 5;
}

static int check_suback(const char *name)
{
    uint8_t code;
    if (!strcmp(name, "suback-grant-0")) code = 0;
    else if (!strcmp(name, "suback-grant-1")) code = 1;
    else if (!strcmp(name, "suback-grant-2")) code = 2;
    else if (!strcmp(name, "suback-denied")) code = 128u;
    else return 2;
    /* Exactly one-topic MQTT 3.1.1 SUBACK; not a multi-topic or MQTT5 test. */
    uint8_t packet[5] = {0x90u, 3, 0, 7, code};
    size_t length = sizeof packet;
    const char *payload = mqtt_get_suback_data(packet, &length);
    const bool extent_ok = payload == (const char *)packet + 4 && length == 1;
    const bool code_ok = extent_ok && (uint8_t)payload[0] == code;
    const bool id_ok = mqtt_get_id(packet, sizeof packet) == 7u;
    printf("{\"kind\":\"suback\",\"case\":\"%s\",\"extent_ok\":%s,"
           "\"return_code_ok\":%s,\"id_ok\":%s}\n",
           name, extent_ok ? "true" : "false", code_ok ? "true" : "false",
           id_ok ? "true" : "false");
    return extent_ok && code_ok && id_ok ? 0 : 6;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    if (!strncmp(argv[1], "header-", 7)) return check_header(argv[1]);
    if (!strncmp(argv[1], "publish-", 8)) return check_publish(argv[1]);
    if (!strncmp(argv[1], "suback-", 7)) return check_suback(argv[1]);
    return 2;
}

