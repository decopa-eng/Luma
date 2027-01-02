#pragma once
#include <cstdint>

namespace luma::qualification::automation {
// Inert host candidate, not a scheduler, timezone resolver, durable clock or
// authorization gateway. Exactly one immutable, already-configured daily
// minute. Civil ordinal/minute and continuity are synthetic trusted inputs;
// no interpretation of UTC, calendar validity, offset, DST or NTP quality.
enum class WallQuality : std::uint8_t { unavailable, resolved };
enum class Continuity : std::uint8_t { not_proven, proven };
enum class FixtureVeto : std::uint8_t { absent, off_or_manual, other_or_unknown };
struct WallObservation {
    std::uint64_t monotonic_tick;
    std::uint32_t civil_day_ordinal;
    std::uint16_t minute_of_day;
    WallQuality quality;
    Continuity continuity;
    FixtureVeto veto;
};
// Reasons only: no action, event ID, command, lease or reusable capability.
enum class ObservationReason : std::uint8_t {
    invalid_rule, malformed, clock_unavailable, baseline, continuity_break,
    past_or_repeated, not_due, due_but_vetoed, due_observed, monotonic_fault
};
// Conservative default-skip witness, not adopted product behavior. Single
// serialized fixture caller; no reset/reconfigure/copy or persistent history.
// Reconstructing an object starts a new history, NOT safe reboot semantics.
class DailyWallObservation final {
public:
    static constexpr std::uint16_t minutes_per_day = 1440U;
    explicit constexpr DailyWallObservation(std::uint16_t configured_minute) noexcept
        : configured_minute_(configured_minute) {}
    DailyWallObservation(const DailyWallObservation&) = delete;
    DailyWallObservation& operator=(const DailyWallObservation&) = delete;
    DailyWallObservation(DailyWallObservation&&) = delete;
    DailyWallObservation& operator=(DailyWallObservation&&) = delete;
    [[nodiscard]] constexpr ObservationReason observe(WallObservation sample) noexcept {
        if (configured_minute_ >= minutes_per_day) return ObservationReason::invalid_rule;
        if (terminal_ || (have_monotonic_ && sample.monotonic_tick < monotonic_floor_)) {
            terminal_ = true;
            return ObservationReason::monotonic_fault;
        }
        // Even invalid-wall or malformed observations advance this floor;
        // they must never be used to rewind the monotonic sample order.
        const bool progressed = have_monotonic_ && sample.monotonic_tick > monotonic_floor_;
        monotonic_floor_ = sample.monotonic_tick;
        have_monotonic_ = true;
        if ((sample.quality != WallQuality::unavailable && sample.quality != WallQuality::resolved) ||
            (sample.continuity != Continuity::not_proven && sample.continuity != Continuity::proven) ||
            (sample.veto != FixtureVeto::absent && sample.veto != FixtureVeto::off_or_manual &&
             sample.veto != FixtureVeto::other_or_unknown)) {
            previous_resolved_ = false;
            return ObservationReason::malformed;
        }
        if (sample.quality == WallQuality::unavailable) {
            previous_resolved_ = false;
            return ObservationReason::clock_unavailable; // no civil fields interpreted
        }
        if (sample.minute_of_day >= minutes_per_day) {
            previous_resolved_ = false;
            return ObservationReason::malformed;
        }
        // UINT32_MAX * 1440 + 1439 fits uint64_t.
        const auto civil = static_cast<std::uint64_t>(sample.civil_day_ordinal) * minutes_per_day + sample.minute_of_day;
        const bool initial_or_recovered = !previous_resolved_;
        const bool past = have_civil_ && civil <= civil_high_water_;
        const bool next_minute = previous_resolved_ && civil == previous_civil_ + 1U;
        // Update history BEFORE returning any reason, including due veto.
        // Due during a gap/recovery/veto is not queued or retried. Later
        // wall correction cannot replay <= greatest civil ordinal observed.
        previous_civil_ = civil;
        previous_resolved_ = true;
        if (!have_civil_ || civil > civil_high_water_) civil_high_water_ = civil;
        have_civil_ = true;
        if (past) return ObservationReason::past_or_repeated;
        if (initial_or_recovered) return ObservationReason::baseline;
        // Only an observed adjacent civil-minute transition with external
        // continuity and strict monotonic progress can be due. Polling gaps
        // even landing on the due minute are skipped; this conservative
        // sampling rule is a candidate, NOT an approved polling policy.
        if (!progressed || !next_minute || sample.continuity != Continuity::proven)
            return ObservationReason::continuity_break;
        if (sample.minute_of_day != configured_minute_) return ObservationReason::not_due;
        return sample.veto == FixtureVeto::absent ? ObservationReason::due_observed : ObservationReason::due_but_vetoed;
    }
private:
    std::uint64_t monotonic_floor_{};
    std::uint64_t previous_civil_{};
    std::uint64_t civil_high_water_{};
    const std::uint16_t configured_minute_;
    bool have_monotonic_{};
    bool previous_resolved_{};
    bool have_civil_{};
    bool terminal_{};
};
} // namespace luma::qualification::automation
