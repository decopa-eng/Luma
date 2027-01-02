#pragma once

#include <luma/contracts/checked_arithmetic.hpp>
#include <luma/contracts/control_stamp.hpp>
#include <luma/contracts/preset_reference.hpp>
#include <cstdint>
#include <limits>
#include <optional>

namespace luma::qualification::timer {

// Qualification-only. Civil serial day/minute come from an external trusted
// resolver; no timezone/epoch mapping or durable history is defined here.
struct CivilObservation {
    std::uint64_t wall_utc_us;
    std::uint64_t serial_day;
    std::uint16_t minute_of_day;
};

struct Rule {
    std::uint16_t minute_of_day;
    contracts::PresetReference reference;
};

// Observed by one trusted owner. None of these fields grants real authority.
struct AdmissionView {
    contracts::ControlStamp stamp;
    std::optional<contracts::PresetReference> live_reference;
    std::uint64_t lease_until_us;
    bool normal_allowed, manual_active, stream_active, manual_off, protected_off;
};

enum class Reason : std::uint8_t {
    invalid_configuration, clock_fault, scope_veto, off_veto,
    invalid_wall, rebaseline, discontinuity, same_minute, repeated,
    not_due, manual_or_stream, lease_veto, reference_veto, candidate
};

// Owned observation only. It is NOT a grant, action, queue or successful
// dispatch. A later real integration must recheck all authority/expiry/fences.
struct Occurrence {
    std::uint64_t serial_day;
    std::uint16_t minute_of_day;
    contracts::PresetReference reference;
    contracts::ControlStamp observed_stamp;
    std::uint64_t observed_us;
};

struct Decision {
    Reason reason;
    std::optional<Occurrence> occurrence{};
};

// One immutable daily rule for one owner lifetime. No copying, storage IO,
// action execution, queue, clock acquisition, allocation, catch-up or retry.
// Strict equality of UTC and monotonic elapsed time is a conservative
// candidate (not a product drift/slew policy). A new lifetime requires an
// external authority/replay policy; never silently recreate on time change.
class DailyTimerCandidate final {
public:
    static constexpr std::uint64_t minute_us = 60'000'000;
    static constexpr std::uint64_t minutes_per_day = 1440;

    explicit constexpr DailyTimerCandidate(Rule rule, contracts::ControlStamp scope,
                                            std::uint64_t origin_us) noexcept
        : rule_(rule), scope_(scope), last_now_(origin_us) {
        if (rule.minute_of_day >= minutes_per_day || !reference_ok(rule.reference) || !scope.epoch)
            terminal_ = Reason::invalid_configuration;
    }
    DailyTimerCandidate(const DailyTimerCandidate&) = delete;
    DailyTimerCandidate& operator=(const DailyTimerCandidate&) = delete;
    DailyTimerCandidate(DailyTimerCandidate&&) = delete;
    DailyTimerCandidate& operator=(DailyTimerCandidate&&) = delete;

    [[nodiscard]] constexpr Decision evaluate(std::uint64_t now_us,
            std::optional<CivilObservation> civil, const AdmissionView& view) noexcept {
        if (terminal_) return {*terminal_};
        if (now_us < last_now_) return lock(Reason::clock_fault);
        last_now_ = now_us;
        if (contracts::check_expectation(view.stamp, {scope_.epoch,scope_.off_fence,std::nullopt}) != contracts::Status::ok)
            return lock(Reason::scope_veto);
        if (view.manual_off || view.protected_off) return lock(Reason::off_veto);
        std::uint64_t local{};
        if (!civil || !serial_minute(*civil,local)) {
            previous_.reset();
            return {Reason::invalid_wall};
        }

        // Retain independent UTC/civil high water even across invalid clocks,
        // correction, DST or a vetoed due slot. No rewind or pending replay.
        const bool fresh = !seen_ || (civil->wall_utc_us > wall_high_ && local > civil_high_);
        if (!seen_ || civil->wall_utc_us > wall_high_) wall_high_ = civil->wall_utc_us;
        if (!seen_ || local > civil_high_) civil_high_ = local;
        seen_ = true;
        const auto before = previous_;
        previous_ = Previous{now_us,civil->wall_utc_us,local};
        if (!before) return {Reason::rebaseline};

        const auto elapsed = now_us - before->mono;
        if (civil->wall_utc_us < before->wall || civil->wall_utc_us-before->wall != elapsed ||
            elapsed > minute_us) return {Reason::discontinuity};
        const auto old_utc = before->wall/minute_us;
        const auto new_utc = civil->wall_utc_us/minute_us;
        if (new_utc == old_utc && local == before->local) return {Reason::same_minute};
        if (!adjacent(old_utc,new_utc) || !adjacent(before->local,local)) return {Reason::discontinuity};
        if (!fresh) return {Reason::repeated};
        if (civil->minute_of_day != rule_.minute_of_day) return {Reason::not_due};
        // A due slot is already consumed by observing it, even if denied.
        if (view.manual_active || view.stream_active) return {Reason::manual_or_stream};
        if (!view.normal_allowed || now_us >= view.lease_until_us) return {Reason::lease_veto};
        if (!view.live_reference || *view.live_reference != rule_.reference) return {Reason::reference_veto};
        return {Reason::candidate,Occurrence{civil->serial_day,civil->minute_of_day,
                                            rule_.reference,view.stamp,now_us}};
    }

private:
    struct Previous { std::uint64_t mono, wall, local; };

    [[nodiscard]] static constexpr bool reference_ok(contracts::PresetReference r) noexcept {
        return r.catalog_epoch && r.generation && r.id && r.id != std::numeric_limits<std::uint32_t>::max();
    }
    [[nodiscard]] static constexpr bool serial_minute(CivilObservation c, std::uint64_t& out) noexcept {
        if (c.minute_of_day >= minutes_per_day) return false;
        std::uint64_t base{};
        return contracts::checked_mul(c.serial_day,minutes_per_day,base) &&
               contracts::checked_add(base,static_cast<std::uint64_t>(c.minute_of_day),out);
    }
    [[nodiscard]] static constexpr bool adjacent(std::uint64_t old, std::uint64_t current) noexcept {
        return current > old && current-old == 1;
    }
    [[nodiscard]] constexpr Decision lock(Reason r) noexcept {
        terminal_ = r;
        previous_.reset();
        return {r};
    }

    const Rule rule_;
    const contracts::ControlStamp scope_;
    std::uint64_t last_now_,wall_high_{},civil_high_{};
    std::optional<Previous> previous_;
    std::optional<Reason> terminal_;
    bool seen_{};
};

} // namespace luma::qualification::timer
