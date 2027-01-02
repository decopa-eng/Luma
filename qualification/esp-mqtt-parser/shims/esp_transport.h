#pragma once
/* Declaration shape only, not an ABI assertion.
 * Pinned SDK components/tcp_transport/include/esp_transport.h
 * blob c8c14e25a7fb89b61ff82fbf5289268ed9641473.
 */
#include <stdbool.h>
typedef struct esp_transport_item_t *esp_transport_handle_t;
typedef struct esp_transport_keepalive {
    bool keep_alive_enable;
    int keep_alive_idle;
    int keep_alive_interval;
    int keep_alive_count;
} esp_transport_keep_alive_t;

