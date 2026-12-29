// Isolated non-product ESP32 link witness. This function is NEVER called by
// app_main; only its address and layout record are retained. Do not flash.
#include "sdkconfig.h"
#include "dsps_fft2r.h"
#include "esp_dsp_table_owner.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

#if !defined(ESP_PLATFORM) || !defined(__XTENSA__) || !defined(CONFIG_IDF_TARGET_ESP32) || \
    !defined(LUMA_DSP_LINK_QUALIFICATION_ONLY) || !defined(LUMA_DSP_OWNER_LINK_QUALIFICATION)
#error "Explicit ESP32 DSP table owner link witness only"
#endif
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(__cpp_rtti) || defined(__GXX_RTTI)
#error "C++ exceptions and RTTI must be disabled"
#endif
static_assert(__cplusplus==202002L);
static_assert(CONFIG_DSP_MAX_FFT_SIZE==512 && dsps_fft2r_sc16_ae32_enabled==1);

// Internal pinned candidate symbol; observed in actual ANSI source, not an
// approved public SDK/native ABI or an entitlement to read concurrent state.
extern "C" std::uint8_t dsps_fft2r_sc16_mem_allocated;

namespace {
using namespace luma::app;
using luma::contracts::Status;
using Owner=EspDspTableOwner;
static_assert(Owner::size==512 && Owner::data_elements==1024 && Owner::alignment==16);
static_assert(sizeof(std::int16_t)==2 && sizeof(void*)==4 && alignof(Owner)==16);

EspDspTableState observe() noexcept {
    const bool live=dsps_fft2r_sc16_initialized!=0;
    return {live?dsps_fft_w_table_sc16:nullptr,live?dsps_fft_w_table_sc16_size:0,
            live,dsps_fft2r_sc16_mem_allocated!=0};
}
bool initialize(std::int16_t* table,int n) noexcept {
    return dsps_fft2r_init_sc16(table,n)==ESP_OK;
}
bool transform(std::int16_t* data,int n,std::int16_t* table) noexcept {
    return dsps_fft2r_sc16_ae32_(data,n,table)==ESP_OK &&
           dsps_bit_rev_sc16_ansi(data,n)==ESP_OK;
}
void deinitialize() noexcept {dsps_fft2r_deinit_sc16();}
}

// Exact first-party native object layout, never a measured resource budget.
extern "C" {
extern const std::uint32_t luma_dsp_owner_target_layout[7]={
    0x4c44534fU,1U,static_cast<std::uint32_t>(sizeof(Owner)),
    static_cast<std::uint32_t>(alignof(Owner)),
    static_cast<std::uint32_t>(Owner::size*sizeof(std::int16_t)),
    static_cast<std::uint32_t>(Owner::data_elements*sizeof(std::int16_t)),
    static_cast<std::uint32_t>(sizeof(void*))
};
}

extern "C" [[gnu::noinline]] std::uint32_t luma_dsp_owner_link_probe() noexcept {
    // Compile/link the real portable gate with exact actual vendor symbols.
    // This hypothetical zero workspace has no native timing/stack admission.
    auto& owner=Owner::instance();
    auto lease=owner.open(EspDspTableOps{observe,initialize,transform,deinitialize});
    if(!lease.ok()) return static_cast<std::uint32_t>(lease.status());
    alignas(Owner::alignment) std::array<std::int16_t,Owner::data_elements> workspace{};
    const auto s=owner.transform(*lease.get(),workspace);
    if(s!=Status::ok) return static_cast<std::uint32_t>(s);
    return static_cast<std::uint32_t>(owner.retire(*lease.get()));
}
