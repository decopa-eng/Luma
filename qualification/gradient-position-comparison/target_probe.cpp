// Static object witness only: no executable entry, driver, or hardware I/O.
#include "luma/effects/basic_effects.hpp"
#ifdef LUMA_TARGET_STATIC
#ifndef __XTENSA__
#error This isolated object comparison requires the Xtensa compiler
#endif
#endif

extern "C" [[gnu::noinline]] std::uint64_t luma_static_gradient_positions(
        const luma::domain::StripMapping& map) noexcept {
    auto h=1469598103934665603ULL;
    const auto sink=[&](std::uint32_t offset,std::uint32_t length,std::uint16_t position) noexcept {
        h=(h*1099511628211ULL)^offset^length^position;
    };
#ifdef LUMA_CANDIDATE
    map.for_each_normalized_run(sink);
#else
    const auto count=map.logical_count();
    map.for_each_run([&](std::uint32_t offset,std::uint32_t length,std::uint32_t index) noexcept {
        const auto position=count==1 ? std::uint16_t{0} : static_cast<std::uint16_t>(
            (std::uint64_t{index}*65535U+(count-1U)/2U)/(count-1U));
        sink(offset,length,position);
    });
#endif
    return h;
}

// Retain the actual prepared renderer, not just the mathematical kernel.
extern "C" [[gnu::noinline]] std::uint64_t luma_static_prepared_gradient(
        const luma::effects::PreparedBasicEffect& effect,std::size_t count) noexcept {
    auto h=1469598103934665603ULL;
    const auto status=effect.render_each(count,[&](std::size_t i,luma::domain::LinearRgb16 c) noexcept {
        h=(h*1099511628211ULL)^((std::uint64_t{c.r}<<32)|(std::uint64_t{c.g}<<16)|c.b)^i;
    });
    return status==luma::contracts::Status::ok?h:0U;
}
