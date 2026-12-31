#pragma once

#include "luma/contracts/geometry.hpp"

namespace luma::domain {

// Frame-local cursor used only for adjacent logical runs. Initial index is
// either zero or the final endpoint. Call advance/retreat only within the
// admitted logical range. For D>0, maintain the exact quotient/remainder of
// (index*65535 + D/2) / D. The residue update uses compare/subtract before
// addition so even D near UINT32_MAX never overflows uint32_t.
namespace detail {
class AdjacentUnorm16 final {
public:
    constexpr AdjacentUnorm16(std::uint32_t denominator,bool high_endpoint) noexcept
        : step_(denominator?65535U/denominator:0U),
          residue_(denominator?65535U%denominator:0U),
          gap_(denominator-residue_),remainder_(denominator/2U),
          value_(denominator && high_endpoint?65535U:0U) {}
    [[nodiscard]] constexpr std::uint16_t value() const noexcept {
        return static_cast<std::uint16_t>(value_);
    }
    constexpr void advance() noexcept {
        value_+=step_;
        if (remainder_>=gap_) {remainder_-=gap_;++value_;}
        else remainder_+=residue_;
    }
    constexpr void retreat() noexcept {
        value_-=step_;
        if (remainder_<residue_) {remainder_+=gap_;--value_;}
        else remainder_-=residue_;
    }
private:
    std::uint32_t step_,residue_,gap_,remainder_,value_;
};
} // namespace detail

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
        return R::success(fold((physical - start_) / group_));
    }
    // Visit each physical group exactly once in ascending physical order.
    // The sink receives local offset, length and mapped logical sample.
    // All lengths are positive, including a partial final group. No per-pixel
    // division, extra buffers, or allocation. Sink is synchronous/non-reentrant.
    template<class Sink>
    constexpr void for_each_run(Sink&& sink) const noexcept {
        static_assert(noexcept(sink(std::uint32_t{},std::uint32_t{},std::uint32_t{})));
        // Most strips use one LED per logical pixel. Constant length allows
        // the caller's inner fill loop to collapse without a per-pixel branch.
        if (group_==1U) {
            for (std::uint32_t offset=0;offset<count_;++offset) sink(offset,1U,fold(offset));
            return;
        }
        std::uint32_t offset=0;
        std::uint32_t index=0;
        while (offset<count_) {
            const auto remaining=count_-offset;
            const auto length=group_<remaining?group_:remaining;
            sink(offset,length,fold(index));
            offset+=length;
            ++index;
        }
    }
    // Normalized UNORM16 coordinates for the same runs. fold(0) is either
    // endpoint and adjacent folded indices differ by at most one, including
    // the repeated center of an even mirrored group count. Thus division
    // and remainder are computed only at cursor initialization; every run
    // thereafter is an exact adjacent update, not approximate fixed step.
    template<class Sink>
    constexpr void for_each_normalized_run(Sink&& sink) const noexcept {
        static_assert(noexcept(sink(std::uint32_t{},std::uint32_t{},std::uint16_t{})));
        auto prior=fold(0);
        detail::AdjacentUnorm16 position(logical_count()-1U,prior!=0U);
        for_each_run([&](std::uint32_t offset,std::uint32_t length,std::uint32_t index) noexcept {
            if (index>prior) position.advance();
            else if (index<prior) position.retreat();
            prior=index;
            sink(offset,length,position.value());
        });
    }
private:
    [[nodiscard]] constexpr std::uint32_t fold(std::uint32_t index) const noexcept {
        if (reverse_) index = groups_ - 1U - index;
        if (mirror_ && index > groups_ - 1U - index) index = groups_ - 1U - index;
        return index;
    }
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
