// Isolated ESP32 object witness; no application, link, driver, or target execution.
// Both profiles retain the same digest sink and exact prepared render_each API.
// The existing BasicEffect reference retains all its dynamic BasicInput branches;
// it is NOT a gradient-only or semantically equivalent Ocean implementation.
#if !defined(__XTENSA__) || !defined(LUMA_TARGET_STATIC)
#error This object-only witness requires the exact Xtensa qualification profile
#endif
#if defined(LUMA_PROFILE_BASIC) == defined(LUMA_PROFILE_OCEAN)
#error Select exactly one isolated prepared renderer profile
#endif

#include <cstddef>
#include <cstdint>

#if defined(LUMA_PROFILE_BASIC)
#include "luma/effects/basic_effects.hpp"
using Prepared = luma::effects::PreparedBasicEffect;
constexpr std::uint32_t profile = 1;
#else
// Use only the explicit pinned include directory, not this probe's sibling header.
#include <ocean_dynamics.hpp>
using Prepared = luma::qualification::ocean::PreparedOcean;
constexpr std::uint32_t profile = 2;
#endif

static_assert(sizeof(void*) == 4 && sizeof(std::uint32_t) == 4);

// Explicit known-size little-endian record in a named read-only input section.
// The object extent is NOT live stack, allocator, or a target RAM budget.
extern "C" {
[[gnu::used, gnu::section(".rodata.luma_static_prepared_layout")]]
extern const std::uint32_t luma_static_prepared_layout[10] = {
    0x4c4f4353U, 1U, profile,
    static_cast<std::uint32_t>(sizeof(Prepared)), static_cast<std::uint32_t>(alignof(Prepared)),
    static_cast<std::uint32_t>(sizeof(luma::domain::StripMapping)),
    static_cast<std::uint32_t>(alignof(luma::domain::StripMapping)),
    static_cast<std::uint32_t>(sizeof(luma::domain::Palette)),
    static_cast<std::uint32_t>(alignof(luma::domain::Palette)),
    static_cast<std::uint32_t>(sizeof(void*))
};
}

extern "C" [[gnu::noinline, gnu::used]] std::uint64_t luma_static_frame_digest(
        const Prepared& prepared, std::size_t count, std::uint64_t elapsed_us) noexcept {
    auto hash = 1469598103934665603ULL;
    const auto status = prepared.render_each(count,
        [&](std::uint32_t i, luma::domain::LinearRgb16 color) noexcept {
            hash = (hash * 1099511628211ULL) ^ ((std::uint64_t{color.r} << 32) |
                   (std::uint64_t{color.g} << 16) | color.b) ^ i;
        }, elapsed_us);
    return status == luma::contracts::Status::ok ? hash : 0U;
}
