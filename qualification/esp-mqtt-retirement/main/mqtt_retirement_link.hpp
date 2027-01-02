#pragma once
#include "sdkconfig.h"
#include "mqtt_client.h"
#include "mqtt_retirement_executor.hpp"
#include <cstdint>

#if !defined(ESP_PLATFORM) || !defined(__XTENSA__) || !defined(CONFIG_IDF_TARGET_ESP32) || \
    !defined(LUMA_MQTT_RETIREMENT_LINK_QUALIFICATION_ONLY)
#error "Explicit non-product ESP32 MQTT retirement link qualification only"
#endif
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(__cpp_rtti) || defined(__GXX_RTTI)
#error "C++ exceptions/RTTI must be disabled"
#endif
static_assert(__cplusplus==202002L);
namespace luma::qualification {
// Hypothetical retained registration, externally supplied. No registration,
// native running observation, ownership, detach or lifetime proof is created.
struct NativeMqttRegistration final {
    const std::uint64_t session;
    const esp_mqtt_client_handle_t client;
    const esp_event_handler_t handler;
    const esp_mqtt_event_id_t event;
};
}
extern "C" std::uint32_t luma_mqtt_retirement_link_probe(
    luma::app::MqttRetirementMailbox*,luma::qualification::NativeMqttRegistration*) noexcept;
extern "C" const std::uint32_t luma_mqtt_retirement_target_layout[10];
