#include "tlsp_deletion_link.hpp"

static_assert(std::is_convertible_v<decltype(&luma_tlsp_deletion_callback_witness), TlsDeleteCallbackFunction_t>);

// Inert ABI witness: no dereference, notification, allocation or scheduler call.
// The existence of this function is NOT a runtime callback or deletion receipt.
extern "C" [[gnu::noinline]] void luma_tlsp_deletion_callback_witness(int slot, void* opaque) noexcept {
    (void)slot;
    (void)opaque;
}
