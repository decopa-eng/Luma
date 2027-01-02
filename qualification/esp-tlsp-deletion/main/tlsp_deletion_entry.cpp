// NON-PRODUCT non-actuating entry: addresses only. Never call the probe.
#include "tlsp_deletion_link.hpp"

extern "C" void app_main() {
    auto* volatile probe = &luma_tlsp_deletion_link_probe;
    const std::uint32_t* volatile layout = luma_tlsp_deletion_target_layout;
    (void)probe;
    (void)layout;
}
