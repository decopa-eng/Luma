// Hypothetical adapter compile/link witness only. Never executed by app_main.
#include "mqtt_retirement_link.hpp"

namespace {
using luma::app::MqttRetirementMailbox;
using luma::app::MqttRetirementExecutor;
using luma::app::MqttRetirementOperations;
using luma::contracts::Status;
using luma::qualification::NativeMqttRegistration;
Status converted(esp_err_t status) noexcept {
    return status==ESP_OK?Status::ok:Status::driver_fault;
}
Status stop(void* raw) noexcept {
    const auto& binding=*static_cast<const NativeMqttRegistration*>(raw);
    return converted(esp_mqtt_client_stop(binding.client));
}
Status unregister_handler(void* raw) noexcept {
    const auto& binding=*static_cast<const NativeMqttRegistration*>(raw);
    return converted(esp_mqtt_client_unregister_event(binding.client,binding.event,binding.handler));
}
Status destroy(void* raw) noexcept {
    const auto& binding=*static_cast<const NativeMqttRegistration*>(raw);
    return converted(esp_mqtt_client_destroy(binding.client));
}
}
static_assert(sizeof(void*)==4);
static_assert(sizeof(esp_event_handler_t)==4);

extern "C" {
extern const std::uint32_t luma_mqtt_retirement_target_layout[10]={
    0x4c4d5154U,1U,
    static_cast<std::uint32_t>(sizeof(MqttRetirementMailbox)),static_cast<std::uint32_t>(alignof(MqttRetirementMailbox)),
    static_cast<std::uint32_t>(sizeof(MqttRetirementExecutor)),static_cast<std::uint32_t>(alignof(MqttRetirementExecutor)),
    static_cast<std::uint32_t>(sizeof(MqttRetirementOperations)),static_cast<std::uint32_t>(sizeof(NativeMqttRegistration)),
    static_cast<std::uint32_t>(sizeof(void*)),static_cast<std::uint32_t>(sizeof(esp_event_handler_t))
};
}
extern "C" [[gnu::noinline]] std::uint32_t luma_mqtt_retirement_link_probe(
    MqttRetirementMailbox* mailbox,NativeMqttRegistration* binding) noexcept {
    // Actual portable executor uses an exact previously authorized mailbox
    // ticket; all inputs are hypothetical. No constructor/start/registration.
    // This does not approve context/task lifetime, SDK runtime or callbacks.
    if(!mailbox || !binding || !binding->session || !binding->client || !binding->handler ||
       binding->event!=MQTT_EVENT_ANY) return static_cast<std::uint32_t>(Status::invalid);
    MqttRetirementExecutor executor(*mailbox,{
        binding->session,binding,stop,unregister_handler,destroy});
    return static_cast<std::uint32_t>(executor.execute_one());
}
