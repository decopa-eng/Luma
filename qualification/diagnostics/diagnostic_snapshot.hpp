#pragma once

#include <luma/contracts/checked_arithmetic.hpp>
#include <luma/contracts/result.hpp>
#include <luma/render/frame_pacer.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace luma::qualification::diagnostics {

// Qualification-only, typed in-process diagnostic values. These are not
// stable wire codes. No journal/string/payload/identifier or pointer input.
enum class PacingValidity : std::uint8_t {
    never_observed, fresh, source_unavailable, stale, inconsistent,
    source_fault, clock_fault, invalid_configuration
};
enum class Reason : std::uint8_t {
    none,
    driver_fault, deadline_miss, resource_limit, admission_conflict,
    pacing_unavailable, pacing_inconsistent, pacing_fault, clock_reversal,
    invalid_configuration
};
struct PacingCounters {
    std::uint64_t opportunities{}, completed{}, missed{};
    bool pending{};
    constexpr bool operator==(const PacingCounters&) const noexcept = default;
};
struct PacingView {
    PacingValidity validity{PacingValidity::never_observed};
    // Meaningful only when validity==fresh. Other states carry canonical zero
    // fields, not proof that no frames occurred. Counts are logical pacing,
    // not physical TX, FPS, jitter or driver/capture measurements.
    PacingCounters counters{};
};
template<std::size_t Capacity, contracts::UnsignedInteger OmittedCounter = std::uint32_t>
requires (Capacity > 0 && Capacity <= 64)
struct Snapshot {
    PacingView pacing{};
    // Chronological oldest to newest; unused entries remain Reason::none.
    std::array<Reason, Capacity> recent{};
    std::size_t event_count{};
    OmittedCounter omitted{};
    bool omitted_saturated{}; // true only once exact count no longer fits
};

// One owner, one source lifetime. Callers must synchronously obtain stats
// from the same live FramePacer; no borrowed view or task synchronization.
// A new source would require a new object + external lifecycle proof.
// All times are trusted owner monotonic observations, never exported.
template<std::size_t Capacity, contracts::UnsignedInteger OmittedCounter = std::uint32_t>
requires (Capacity > 0 && Capacity <= 64)
class DiagnosticOwner final {
    using Status = contracts::Status;
public:
    using View = Snapshot<Capacity, OmittedCounter>;
    explicit constexpr DiagnosticOwner(std::uint64_t origin_us,
                                       std::uint64_t max_age_us) noexcept
        : max_age_us_(max_age_us), last_now_(origin_us) {
        if (max_age_us_ == 0) {
            state_ = PacingValidity::invalid_configuration;
            append(Reason::invalid_configuration);
        }
    }
    DiagnosticOwner(const DiagnosticOwner&) = delete;
    DiagnosticOwner& operator=(const DiagnosticOwner&) = delete;
    DiagnosticOwner(DiagnosticOwner&&) = delete;
    DiagnosticOwner& operator=(DiagnosticOwner&&) = delete;

    // Adapter-side reasons must be explicitly selected by trusted owner
    // code. Internal diagnostic faults cannot be injected via this API.
    [[nodiscard]] constexpr Status record(Reason reason, std::uint64_t now_us) noexcept {
        switch (reason) {
        case Reason::driver_fault: case Reason::deadline_miss:
        case Reason::resource_limit: case Reason::admission_conflict:
            break;
        default: return Status::invalid;
        }
        if (!observe_clock(now_us)) return Status::driver_fault;
        append(reason);
        return Status::ok;
    }

    [[nodiscard]] constexpr PacingValidity sample_pacing(
            std::optional<render::PacingStats> observed, std::uint64_t now_us) noexcept {
        if (!observe_clock(now_us)) return PacingValidity::clock_fault;
        if (!max_age_us_) return PacingValidity::invalid_configuration;
        if (state_ == PacingValidity::source_fault) return state_;
        if (!observed) {
            transition(PacingValidity::source_unavailable,Reason::pacing_unavailable);
            return state_;
        }
        const auto s = *observed;
        // Subtraction only after checked ordering; never add untrusted u64
        // counters, which could wrap while appearing self-consistent.
        if (!coherent(s) || (high_ &&
                (s.opportunities < high_->opportunities ||
                 s.completed < high_->completed || s.missed < high_->missed))) {
            transition(PacingValidity::inconsistent,Reason::pacing_inconsistent);
            return state_;
        }
        high_ = s;
        if (s.faulted) {
            transition(PacingValidity::source_fault,Reason::pacing_fault);
            return state_;
        }
        state_ = PacingValidity::fresh;
        observed_us_ = now_us;
        return state_;
    }

    [[nodiscard]] constexpr View snapshot(std::uint64_t now_us) noexcept {
        // Observe time even without any source; a bad clock is sticky and
        // cannot make an old observation appear fresh again.
        (void)observe_clock(now_us);
        View out{};
        out.pacing.validity = state_;
        if (state_ == PacingValidity::fresh) {
            if (now_us - observed_us_ >= max_age_us_) {
                out.pacing.validity = PacingValidity::stale;
            } else {
                out.pacing.counters = {high_->opportunities,high_->completed,
                                       high_->missed,high_->pending};
            }
        }
        for (std::size_t i=0;i<used_;++i) out.recent[i] = events_[(first_+i)%Capacity];
        out.event_count = used_;
        out.omitted = omitted_;
        out.omitted_saturated = omitted_saturated_;
        return out;
    }
private:
    [[nodiscard]] static constexpr bool coherent(render::PacingStats s) noexcept {
        if (s.completed > s.opportunities) return false;
        const auto remaining = s.opportunities - s.completed;
        if (s.pending && remaining == 0) return false;
        if (s.faulted && s.pending) return false;
        return s.missed == remaining - (s.pending ? 1U : 0U);
    }
    constexpr void append(Reason reason) noexcept {
        if (used_ == Capacity) {
            events_[first_] = reason;
            first_ = (first_+1)%Capacity;
            if (omitted_ == std::numeric_limits<OmittedCounter>::max()) {
                omitted_saturated_ = true;
            } else {
                ++omitted_;
            }
        } else {
            events_[(first_+used_)%Capacity] = reason;
            ++used_;
        }
    }
    constexpr void transition(PacingValidity state, Reason reason) noexcept {
        // Repeated unavailable/fault polling is not a stream of new events.
        if (state_ != state) append(reason);
        state_ = state;
    }
    [[nodiscard]] constexpr bool observe_clock(std::uint64_t now_us) noexcept {
        if (state_ == PacingValidity::clock_fault) return false;
        if (now_us < last_now_) {
            transition(PacingValidity::clock_fault,Reason::clock_reversal);
            return false;
        }
        last_now_ = now_us;
        return true;
    }
    const std::uint64_t max_age_us_;
    std::uint64_t last_now_, observed_us_{};
    PacingValidity state_{PacingValidity::never_observed};
    std::optional<render::PacingStats> high_;
    std::array<Reason,Capacity> events_{};
    std::size_t first_{}, used_{};
    OmittedCounter omitted_{};
    bool omitted_saturated_{};
};

} // namespace luma::qualification::diagnostics
