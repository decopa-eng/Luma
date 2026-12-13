#pragma once

#include "luma/contracts/geometry.hpp"

namespace luma::domain {

// Local physical pixel -> logical sample. Grouping first, then reverse,
// then mirror (center folded). Partial final group is legal. No gaps or
// overlaps are introduced within one segment; multi-segment policy external.
class StripMapping final {
public:
    [[nodiscard]] static constexpr auto create(contracts::Geometry geometry, std::uint32_t capacity,
        std::uint32_t start, std::uint32_t count, std::uint32_t group, bool reverse, bool mirror) noexcept;
    [[nodiscard]] constexpr std::uint32_t physical_start() const noexcept { return start_; }
    [[nodiscard]] constexpr std::uint32_t physical_count() const noexcept { return count_; }
    [[nodiscard]] constexpr std::uint32_t logical_count() const noexcept {
        return mirror_ ? groups_ / 2U + groups_ % 2U : groups_;
    }
    [[nodiscard]] constexpr contracts::Result<std::uint32_t> logical_at(std::uint32_t physical) const noexcept {
        using R = contracts::Result<std::uint32_t>;
        if (physical < start_ || physical - start_ >= count_) return R::failure(contracts::Status::invalid);
        auto index = (physical - start_) / group_;
        if (reverse_) index = groups_ - 1U - index;
        if (mirror_ && index > groups_ - 1U - index) index = groups_ - 1U - index;
        return R::success(std::uint32_t{index});
    }
private:
    constexpr StripMapping(std::uint32_t start, std::uint32_t count, std::uint32_t group,
        bool reverse, bool mirror) noexcept : start_(start), count_(count), group_(group),
        groups_(count / group + (count % group != 0 ? 1U : 0U)), reverse_(reverse), mirror_(mirror) {}
    std::uint32_t start_, count_, group_, groups_;
    bool reverse_, mirror_;
};
constexpr auto StripMapping::create(contracts::Geometry geometry, std::uint32_t capacity,
        std::uint32_t start, std::uint32_t count, std::uint32_t group, bool reverse, bool mirror) noexcept {
    using R = contracts::Result<StripMapping>;
    const auto status = contracts::validate_segment(geometry,capacity,start,count);
    if (status != contracts::Status::ok) return R::failure(status);
    if (group == 0 || group > count) return R::failure(contracts::Status::invalid);
    return R::success(StripMapping(start,count,group,reverse,mirror));
}

} // namespace luma::domain
