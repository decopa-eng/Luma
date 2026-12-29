// NON-PRODUCT, non-actuating entry. Retain only two addresses; NEVER call.
#include "mqtt_retirement_link.hpp"
extern "C" void app_main() {
    auto* volatile probe=&luma_mqtt_retirement_link_probe;
    const std::uint32_t* volatile layout=luma_mqtt_retirement_target_layout;
    (void)probe;
    (void)layout;
}
