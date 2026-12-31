// Isolated non-product ESP32 link witness. This function is NEVER called by
// app_main; only its address and layout record are retained. Do not flash.
#include "sdkconfig.h"
#include "dsps_fft2r.h"
#include "esp_dsp_table_owner.hpp"
#ifdef LUMA_DSP_BRIDGE_LINK_QUALIFICATION
#include "owner_workspace_bridge.hpp"
#ifdef LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION
#include "caller_workspace_storage.hpp"
#endif
#endif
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
#ifdef LUMA_DSP_BRIDGE_LINK_QUALIFICATION
using Bridge=luma::qualification::OwnerWorkspaceBridge512;
using Workspace=luma::audio_dsp::FftWorkspace;
using Component=luma::audio_dsp::ComplexQ15;
static_assert(Bridge::payload_bytes==2048 && alignof(Bridge)==16);
static_assert(sizeof(Workspace)==2048 && sizeof(Component)==4);
#ifdef LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION
using CallerStorage=luma::qualification::CallerWorkspaceStorage512;
static_assert(sizeof(bool)==1 && alignof(CallerStorage)==alignof(Bridge));
static_assert(sizeof(CallerStorage)==((sizeof(Bridge)+sizeof(Workspace)+sizeof(bool)+15U)/16U)*16U);
#endif
#endif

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
#ifdef LUMA_DSP_BRIDGE_LINK_QUALIFICATION
// Extents of the actual compiled first-party types. This does not measure
// simultaneous stack/RAM usage or establish a native resource admission.
extern const std::uint32_t luma_dsp_bridge_target_layout[12]={
    0x4c445342U,1U,static_cast<std::uint32_t>(sizeof(Bridge)),
    static_cast<std::uint32_t>(alignof(Bridge)),
    static_cast<std::uint32_t>(Bridge::payload_bytes),
    static_cast<std::uint32_t>(sizeof(Workspace)),
    static_cast<std::uint32_t>(alignof(Workspace)),
    static_cast<std::uint32_t>(sizeof(Component)),
    static_cast<std::uint32_t>(sizeof(EspDspTableToken)),
    static_cast<std::uint32_t>(sizeof(Owner)),
    static_cast<std::uint32_t>(sizeof(void*)),
    static_cast<std::uint32_t>(sizeof(Bridge)+sizeof(Workspace)+sizeof(Owner))
};
#ifdef LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION
// One distinct caller-owned fixture, zero-initialized with no heap or dynamic
// constructors. It is retained by address, never accessed by app_main.
constinit CallerStorage luma_dsp_resident_bridge_storage{};
extern const std::uint32_t luma_dsp_resident_bridge_target_layout[15]={
    0x4c445352U,1U,static_cast<std::uint32_t>(sizeof(CallerStorage)),
    static_cast<std::uint32_t>(alignof(CallerStorage)),
    static_cast<std::uint32_t>(CallerStorage::bridge_offset()),static_cast<std::uint32_t>(sizeof(Bridge)),
    static_cast<std::uint32_t>(CallerStorage::canonical_offset()),static_cast<std::uint32_t>(sizeof(Workspace)),
    static_cast<std::uint32_t>(CallerStorage::busy_offset()),static_cast<std::uint32_t>(sizeof(bool)),
    static_cast<std::uint32_t>(sizeof(Owner)),static_cast<std::uint32_t>(sizeof(void*)),
    static_cast<std::uint32_t>(sizeof(CallerStorage)+sizeof(Owner)),
    static_cast<std::uint32_t>(sizeof(Bridge)+sizeof(Workspace)),
    static_cast<std::uint32_t>(sizeof(CallerStorage)-CallerStorage::busy_offset()-sizeof(bool))
};
#endif
#endif
}

#ifdef LUMA_DSP_BRIDGE_LINK_QUALIFICATION
#ifdef LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION
extern "C" [[gnu::noinline]] std::uint32_t luma_dsp_resident_bridge_link_probe() noexcept {
    // Hypothetical serialized caller with explicit resident storage. The
    // fixture is never called; app_main only retains addresses.
    auto& caller_storage=luma_dsp_resident_bridge_storage;
    const auto result=caller_storage.run(EspDspTableOps{observe,initialize,transform,deinitialize});
    return result.ok()?*result.get():static_cast<std::uint32_t>(result.status());
}
#else
extern "C" [[gnu::noinline]] std::uint32_t luma_dsp_bridge_link_probe() noexcept {
    // Address-only compile/link witness. No app_main call, actual vendor
    // execution, scheduling, task/stack budget, or microphone permission.
    auto& owner=Owner::instance();
    auto lease=owner.open(EspDspTableOps{observe,initialize,transform,deinitialize});
    if(!lease.ok()) return static_cast<std::uint32_t>(lease.status());
    Bridge bridge(*lease.get());
    Workspace workspace{};
    const auto status=bridge.transform(workspace);
    if(status!=Status::ok) return static_cast<std::uint32_t>(status);
    if(!bridge.scratch_clear()) return static_cast<std::uint32_t>(Status::driver_fault);
    const auto retired=owner.retire(*lease.get());
    if(retired!=Status::ok) return static_cast<std::uint32_t>(retired);
    // Consume every typed output component so the hypothetical transfer
    // cannot simply discard the successful canonical output as unused.
    std::uint32_t checksum=0x4c445342U;
    for(const auto& component:workspace) {
        checksum=(checksum<<1)|(checksum>>31);
        checksum^=static_cast<std::uint16_t>(component.re);
        checksum=(checksum<<1)|(checksum>>31);
        checksum^=static_cast<std::uint16_t>(component.im);
    }
    return checksum;
}
#endif
#else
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
#endif
