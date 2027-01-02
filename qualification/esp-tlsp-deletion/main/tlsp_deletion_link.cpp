#include "tlsp_deletion_link.hpp"

using namespace luma::qualification;

extern "C" [[gnu::used]] const std::uint32_t luma_tlsp_deletion_target_layout[12] = {
    0x4c544c53u, 1u,
    static_cast<std::uint32_t>(tlsp_candidate_slot), static_cast<std::uint32_t>(tlsp_user_slots),
    static_cast<std::uint32_t>(tlsp_backing_slots), CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS,
    sizeof(TaskHandle_t), sizeof(BaseType_t), sizeof(int), sizeof(void*), sizeof(TlsDeleteCallbackFunction_t),
    configNUMBER_OF_CORES,
};

// Compile/link only; never executed. The hypothetical caller would need an
// already valid, retained task/context and exclusive task-specific slot ownership.
// Read-before-write does not reserve a slot, synchronize or identify a generation.
extern "C" [[gnu::noinline]] void* luma_tlsp_deletion_link_probe(TaskHandle_t task, void* context) noexcept {
    if (task == nullptr || context == nullptr) {
        return nullptr;
    }
    if (pvTaskGetThreadLocalStoragePointer(task, tlsp_candidate_slot) != nullptr) {
        return nullptr;
    }
    vTaskSetThreadLocalStoragePointerAndDelCallback(task, tlsp_candidate_slot, context,
                                                  &luma_tlsp_deletion_callback_witness);
    return pvTaskGetThreadLocalStoragePointer(task, tlsp_candidate_slot);
}
