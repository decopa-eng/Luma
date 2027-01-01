#if !defined(LUMA_NVS_ADDRESS_QUALIFICATION_ONLY) || LUMA_NVS_ADDRESS_QUALIFICATION_ONLY != 1
#error "Non-product, non-executed NVS address qualification only"
#endif
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <nvs.h>

static_assert(__cplusplus == 202002L);
static_assert(std::is_same_v<nvs_handle_t, std::uint32_t>);
static_assert(sizeof(std::size_t) == 4);
static_assert(sizeof(esp_err_t) == 4);
static_assert(sizeof(void*) == 4);
static_assert(std::is_same_v<decltype(&nvs_open),
    esp_err_t (*)(const char*, nvs_open_mode_t, nvs_handle_t*)>);
static_assert(std::is_same_v<decltype(&nvs_get_blob),
    esp_err_t (*)(nvs_handle_t, const char*, void*, std::size_t*)>);
static_assert(std::is_same_v<decltype(&nvs_set_blob),
    esp_err_t (*)(nvs_handle_t, const char*, const void*, std::size_t)>);
static_assert(std::is_same_v<decltype(&nvs_commit),
    esp_err_t (*)(nvs_handle_t)>);
static_assert(std::is_same_v<decltype(&nvs_close),
    void (*)(nvs_handle_t)>);

// No API call, key, namespace, partition identifier, initialization, storage
// access, handle ownership, device or data. Only retain typed addresses in
// the isolated compile/link witness. Never execute or flash this app.
extern "C" void app_main() noexcept {
    asm volatile("" : : "r"(&nvs_open) : "memory");
    asm volatile("" : : "r"(&nvs_get_blob) : "memory");
    asm volatile("" : : "r"(&nvs_set_blob) : "memory");
    asm volatile("" : : "r"(&nvs_commit) : "memory");
    asm volatile("" : : "r"(&nvs_close) : "memory");
}

