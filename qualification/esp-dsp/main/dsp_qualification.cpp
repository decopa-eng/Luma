// Non-product link witness. No vendor API is called, even if this is booted.
// Do not flash. The production FFT implementation is not modified.
#include "sdkconfig.h"
#include "dsps_fft2r.h"
#include <cstddef>
#include <cstdint>
#include <type_traits>

#if !defined(ESP_PLATFORM) || !defined(__XTENSA__) || !defined(CONFIG_IDF_TARGET_ESP32) || \
    defined(CONFIG_IDF_TARGET_ESP32C3) || !defined(LUMA_DSP_LINK_QUALIFICATION_ONLY)
#error "ESP32 DSP link qualification only"
#endif
static_assert(__cplusplus == 202002L);
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(__cpp_rtti) || defined(__GXX_RTTI)
#error "C++ exceptions and RTTI must be disabled"
#endif
#if !defined(CONFIG_COMPILER_OPTIMIZATION_SIZE) || !defined(CONFIG_LIBC_PICOLIBC) || \
    !defined(CONFIG_DSP_OPTIMIZED) || !defined(CONFIG_DSP_MAX_FFT_SIZE) || \
    CONFIG_DSP_MAX_FFT_SIZE != 512 || dsps_fft2r_sc16_ae32_enabled != 1
#error "Exact 512-point optimized ESP32 DSP qualification profile required"
#endif

namespace {
using Table = esp_err_t (*)(std::int16_t*, int);
using Transform = esp_err_t (*)(std::int16_t*, int, std::int16_t*);
using Deinit = void (*)();
static_assert(std::is_same_v<decltype(&dsps_fft2r_init_sc16), Table>);
static_assert(std::is_same_v<decltype(&dsps_gen_w_r2_sc16), Table>);
static_assert(std::is_same_v<decltype(&dsps_fft2r_deinit_sc16), Deinit>);
static_assert(std::is_same_v<decltype(&dsps_fft2r_sc16_ansi_), Transform>);
static_assert(std::is_same_v<decltype(&dsps_fft2r_sc16_ae32_), Transform>);
static_assert(std::is_same_v<decltype(&dsps_bit_rev_sc16_ansi), Table>);

// Shape/alignment only: no object instantiated or pointer passed to the vendor.
// This is a candidate caller-owned memory contract, not a measured budget.
struct alignas(16) Workspace512 {
    alignas(16) std::int16_t interleaved_complex[2 * 512];
    alignas(16) std::int16_t table[512];
};
static_assert(sizeof(std::int16_t) == 2 && alignof(Workspace512) == 16);
static_assert(sizeof(Workspace512) == 3072 && offsetof(Workspace512, table) == 2048);
}

#ifdef LUMA_DSP_OWNER_LINK_QUALIFICATION
extern "C" const std::uint32_t luma_dsp_owner_target_layout[7];
#ifdef LUMA_DSP_BRIDGE_LINK_QUALIFICATION
#ifdef LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION
namespace luma::qualification { class CallerWorkspaceStorage512; }
extern "C" std::uint32_t luma_dsp_resident_bridge_link_probe() noexcept;
extern "C" const std::uint32_t luma_dsp_resident_bridge_target_layout[15];
extern "C" luma::qualification::CallerWorkspaceStorage512 luma_dsp_resident_bridge_storage;
#else
extern "C" std::uint32_t luma_dsp_bridge_link_probe() noexcept;
#endif
extern "C" const std::uint32_t luma_dsp_bridge_target_layout[12];
#else
extern "C" std::uint32_t luma_dsp_owner_link_probe() noexcept;
#endif
#endif

extern "C" void app_main() {
    // Volatile pointer stores/reads retain actual link references without any
    // indirect call or DSP initialization. Vendor APIs may have mutable globals
    // and allocator paths; linking them is not a runtime permission.
    Table volatile init = &dsps_fft2r_init_sc16;
    Table volatile generate = &dsps_gen_w_r2_sc16;
    Deinit volatile deinit = &dsps_fft2r_deinit_sc16;
    Transform volatile ansi = &dsps_fft2r_sc16_ansi_;
    Transform volatile ae32 = &dsps_fft2r_sc16_ae32_;
    Table volatile reverse = &dsps_bit_rev_sc16_ansi;
    (void)init; (void)generate; (void)deinit;
    (void)ansi; (void)ae32; (void)reverse;
#ifdef LUMA_DSP_OWNER_LINK_QUALIFICATION
    using OwnerProbe = std::uint32_t (*)() noexcept;
    const std::uint32_t* volatile owner_layout = luma_dsp_owner_target_layout;
    (void)owner_layout;
#ifdef LUMA_DSP_BRIDGE_LINK_QUALIFICATION
#ifdef LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION
    OwnerProbe volatile resident_probe = &luma_dsp_resident_bridge_link_probe;
    const std::uint32_t* volatile resident_layout = luma_dsp_resident_bridge_target_layout;
    luma::qualification::CallerWorkspaceStorage512* volatile resident_storage = &luma_dsp_resident_bridge_storage;
    (void)resident_probe; (void)resident_layout; (void)resident_storage;
#else
    OwnerProbe volatile bridge_probe = &luma_dsp_bridge_link_probe;
#endif
    const std::uint32_t* volatile bridge_layout = luma_dsp_bridge_target_layout;
#ifndef LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION
    (void)bridge_probe;
#endif
    (void)bridge_layout;
#else
    OwnerProbe volatile owner_probe = &luma_dsp_owner_link_probe;
    (void)owner_probe;
#endif
#endif
}
