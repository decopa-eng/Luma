// NON-PRODUCT compile/link witness. Retain only one address; NEVER call.
#include "mqtt_client.h"
extern "C" void app_main() {
    auto* volatile retained = &esp_mqtt_client_start;
    (void)retained;
}
