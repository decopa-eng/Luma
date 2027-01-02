#pragma once

#include "luma/contracts/final_rgb8.hpp"
#include "luma/contracts/result.hpp"
#include <array>
#include <cstdint>
#include <span>
#include <utility>

namespace luma::render {

// P0 digital-preview size candidate (F16/A15); not a wire format or rate.
// Native placement, scheduling/admission and optical meaning are separate.
inline constexpr std::uint32_t preview_sample_count = 32;
using PreviewSamples = std::array<contracts::FinalRgb8, preview_sample_count>;

namespace detail {
// Candidate endpoint-preserving floor rule. Only called with a nonzero pixel
// count and sample < 32. Split before multiplying to keep every term within
// uint32_t even for a strip length of UINT32_MAX; no target wide divide.
[[nodiscard]] constexpr std::uint32_t preview_index_unchecked(
        std::uint32_t pixels, std::uint32_t sample) noexcept {
    constexpr auto intervals = preview_sample_count - 1U;
    const auto last = pixels - 1U;
    return (last / intervals) * sample + ((last % intervals) * sample) / intervals;
}
} // namespace detail

// Pure index for independent candidate-oracle tests; it grants no admission.
[[nodiscard]] constexpr contracts::Result<std::uint32_t> preview_sample_index(
        std::uint32_t pixels, std::uint32_t sample) noexcept {
    using R = contracts::Result<std::uint32_t>;
    if (pixels == 0 || sample >= preview_sample_count)
        return R::failure(contracts::Status::invalid);
    return R::success(detail::preview_index_unchecked(pixels, sample));
}

// Synchronous projection of an already-valid 1D span of final duty bytes.
// No retained source view, heap, full-frame copy, emission, IO or side effect.
// Each result owns exactly 32 samples; short strips repeat positions, floor
// spacing preserves endpoints. No sRGB/optical conversion is implied.
// Caller supplies a bounded existing span and a numeric admitted capacity;
// this function does not itself verify authorization, time, TX or resources.
[[nodiscard]] constexpr contracts::Result<PreviewSamples> project_strip_preview(
        std::span<const contracts::FinalRgb8> codes, std::uint32_t admitted_capacity) noexcept {
    using R = contracts::Result<PreviewSamples>;
    using contracts::Status;
    if (codes.empty() || admitted_capacity == 0) return R::failure(Status::invalid);
    if (codes.size() > admitted_capacity) return R::failure(Status::resource_limit);
    const auto pixels = static_cast<std::uint32_t>(codes.size());
    PreviewSamples result{};
    for (std::uint32_t sample = 0; sample < preview_sample_count; ++sample)
        result[sample] = codes[detail::preview_index_unchecked(pixels, sample)];
    return R::success(std::move(result));
}

} // namespace luma::render

