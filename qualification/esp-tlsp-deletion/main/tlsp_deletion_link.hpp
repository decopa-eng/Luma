#pragma once
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include <cstdint>
#include <type_traits>

#if !defined(ESP_PLATFORM) || !defined(__XTENSA__) || !defined(CONFIG_IDF_TARGET_ESP32) || \
    !defined(LUMA_TLSP_DELETION_LINK_QUALIFICATION_ONLY)
#error "Explicit non-product ESP32 TLSP deletion link qualification only"
#endif
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(__cpp_rtti) || defined(__GXX_RTTI)
#error "C++ exceptions/RTTI must be disabled"
#endif
#if CONFIG_FREERTOS_SMP || CONFIG_FREERTOS_UNICORE
#error "This candidate covers only pinned legacy dual-core ESP32 FreeRTOS"
#endif
#if !CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS || !configTHREAD_LOCAL_STORAGE_DELETE_CALLBACKS
#error "TLSP deletion callback configuration required"
#endif
static_assert(__cplusplus == 202002L);
static_assert(configNUMBER_OF_CORES == 2);

namespace luma::qualification {
// Candidate-only slot allocation. SDK pthread TLS owns slot zero.
// This does NOT reserve slot 1 in any product build or task ownership schema.
inline constexpr BaseType_t tlsp_candidate_slot = 1;
inline constexpr int tlsp_user_slots = CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS;
inline constexpr int tlsp_backing_slots = configNUM_THREAD_LOCAL_STORAGE_POINTERS;
static_assert(tlsp_user_slots >= 2 && tlsp_user_slots <= 256);
static_assert(tlsp_candidate_slot > 0 && tlsp_candidate_slot < tlsp_user_slots);
static_assert(tlsp_backing_slots == tlsp_user_slots * 2);

using SetAndCallback = void (*)(TaskHandle_t, BaseType_t, void*, TlsDeleteCallbackFunction_t);
using GetPointer = void* (*)(TaskHandle_t, BaseType_t);
static_assert(std::is_same_v<TlsDeleteCallbackFunction_t, void (*)(int, void*)>);
static_assert(std::is_same_v<decltype(&vTaskSetThreadLocalStoragePointerAndDelCallback), SetAndCallback>);
static_assert(std::is_same_v<decltype(&pvTaskGetThreadLocalStoragePointer), GetPointer>);
static_assert(std::is_signed_v<BaseType_t>);
static_assert(sizeof(TaskHandle_t) == 4 && sizeof(BaseType_t) == 4 && sizeof(int) == 4 &&
              sizeof(void*) == 4 && sizeof(TlsDeleteCallbackFunction_t) == 4);
}

extern "C" void luma_tlsp_deletion_callback_witness(int, void*) noexcept;
extern "C" void* luma_tlsp_deletion_link_probe(TaskHandle_t, void*) noexcept;
extern "C" const std::uint32_t luma_tlsp_deletion_target_layout[12];
