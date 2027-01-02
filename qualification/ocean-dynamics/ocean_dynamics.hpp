#pragma once

#include "luma/domain/palette.hpp"
#include "luma/domain/strip_mapping.hpp"

// Isolated 1D qualification candidate. NOT an EffectId, registry member,
// persisted schema, brightness/power controller, driver or product default.
namespace luma::qualification::ocean {

namespace detail {
// Invariants: count >= 1, index < count. Keep baseline UNORM16 endpoints.
[[nodiscard]] constexpr std::uint16_t position(std::uint32_t index,
                                                std::uint32_t count) noexcept {
    if (count == 1U) return 0;
    const auto d = count - 1U;
    return static_cast<std::uint16_t>((std::uint64_t{index} * 65535U + d / 2U) / d);
}

// Phase is cyclic Q0.16, distinct from palette's UNORM16. Valid nonzero
// period <= 90,000,000 us. Reduce absolute elapsed time before multiplying.
[[nodiscard]] constexpr std::uint16_t phase(std::uint64_t elapsed_us,
                                             std::uint32_t period_us) noexcept {
    return static_cast<std::uint16_t>((elapsed_us % period_us) * 65536U / period_us);
}
struct Phases { std::uint16_t a, b, c; };
[[nodiscard]] constexpr Phases at_time(std::uint64_t elapsed_us,
                                      std::uint32_t base_us) noexcept {
    return {phase(elapsed_us, base_us), phase(elapsed_us, base_us * 2U),
            phase(elapsed_us, base_us * 3U)};
}

// Periodic eased triangle: two quadratic ramps with continuous slope at
// their joint and at the crest/trough. The largest product is 16384^2.
// Output is UNORM16, with 65536 saturated to 65535 at the crest.
[[nodiscard]] constexpr std::uint16_t wave(std::uint16_t angle) noexcept {
    const std::uint32_t p = angle;
    const auto d = p <= 32768U ? p : 65536U - p;
    const auto s = d <= 16384U ? d : 32768U - d;
    const auto q = (s * s + 4096U) >> 13U;
    const auto v = d <= 16384U ? q : 65536U - q;
    return static_cast<std::uint16_t>(v > 65535U ? 65535U : v);
}

// A broad swell, a slower counter-moving current and a fine co-moving
// ripple; original fixed spatial harmonics 1:2:3, magnitudes 3:2:1.
// Unsigned modulo arithmetic is intentional; uint16 narrowing wraps phase.
[[nodiscard]] constexpr std::uint16_t weight(std::uint16_t coordinate,
                                              Phases time) noexcept {
    const std::uint32_t x = coordinate;
    const auto a = wave(static_cast<std::uint16_t>(x + time.a));
    const auto b = wave(static_cast<std::uint16_t>(2U * x + 21845U - time.b));
    const auto c = wave(static_cast<std::uint16_t>(3U * x + 43690U + time.c));
    return static_cast<std::uint16_t>((3U * a + 2U * b + c + 3U) / 6U);
}
} // namespace detail

inline constexpr std::uint32_t min_period_ms = 8000U;
inline constexpr std::uint32_t max_period_ms = 30000U;
inline constexpr std::uint32_t default_period_ms = 12000U;

// Example only, from the approved ocean palette vision. Colors decoded
// once in linear light; no device calibration or power admission implied.
[[nodiscard]] constexpr auto example_palette() noexcept {
    const std::array<domain::PaletteStop,3> stops{{
        {0U,domain::decode_srgb({3,15,65})},
        {32768U,domain::decode_srgb({15,100,230})},
        {65535U,domain::decode_srgb({55,230,200})}
    }};
    return domain::Palette::create(stops);
}

class PreparedOcean final {
public:
    [[nodiscard]] static constexpr auto prepare(domain::StripMapping mapping,
        domain::Palette palette, std::uint32_t period_ms = default_period_ms) noexcept;

    // Segment-local sink, exact size checked before output. No heap, I/O,
    // mutable time, frame stepping, implicit global state or borrowed palette.
    template<class Sink>
    constexpr contracts::Status render_each(std::size_t size, Sink&& sink,
                                             std::uint64_t elapsed_us) const noexcept {
        static_assert(noexcept(sink(std::uint32_t{},domain::LinearRgb16{})));
        if (size != mapping_.physical_count()) return contracts::Status::invalid;
        const auto phases = detail::at_time(elapsed_us, period_us_);
        const auto count = mapping_.logical_count();
        mapping_.for_each_run([&](std::uint32_t offset, std::uint32_t length,
                                  std::uint32_t index) noexcept {
            const auto color = palette_.sample(
                detail::weight(detail::position(index, count), phases));
            for (std::uint32_t i = 0; i < length; ++i) sink(offset+i,color);
        });
        return contracts::Status::ok;
    }

    constexpr contracts::Status render(std::span<domain::LinearRgb16> frame,
                                         std::uint64_t elapsed_us) const noexcept {
        return render_each(frame.size(), [&](std::uint32_t offset, domain::LinearRgb16 color) noexcept {
            frame[offset] = color;
        }, elapsed_us);
    }
private:
    constexpr PreparedOcean(domain::StripMapping mapping, domain::Palette palette,
                            std::uint32_t period_us) noexcept
        : mapping_(mapping), palette_(palette), period_us_(period_us) {}
    domain::StripMapping mapping_;
    domain::Palette palette_;
    std::uint32_t period_us_;
};

constexpr auto PreparedOcean::prepare(domain::StripMapping mapping, domain::Palette palette,
                                       std::uint32_t period_ms) noexcept {
    using R = contracts::Result<PreparedOcean>;
    if (period_ms < min_period_ms || period_ms > max_period_ms)
        return R::failure(contracts::Status::invalid);
    return R::success(PreparedOcean(mapping,palette,period_ms * 1000U));
}
} // namespace luma::qualification::ocean
