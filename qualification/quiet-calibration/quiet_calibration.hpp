#pragma once

#include "luma/contracts/audio_block.hpp"
#include "luma/contracts/result.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace luma::qualification::quiet {

// Research-only aggregate candidate. These are caller-supplied observations,
// not an authority, driver, microphone permission or product profile.
struct Grant {
    std::uint64_t epoch{}, session{}, expires_us{};
    bool consent{};
};
struct Observation {
    contracts::AudioStamp stamp{};
    std::uint16_t rms{}, peak{}, clipped{};
};
struct Policy {
    std::uint32_t warmup_us{}, window_us{}, max_gap_us{}, max_age_us{};
    std::uint16_t min_count{}, quiet_rms_limit{}, quiet_peak_limit{};
    std::uint16_t max_spread{}, max_half_mean_delta{}, floor_margin{}, floor_limit{};
};
struct Suggestion {
    std::uint64_t epoch{}, session{}, first_end_us{}, last_end_us{};
    std::uint16_t count{}, p20{}, p50{}, p90{}, floor_q15{};
};

enum class Fault : std::uint8_t {
    none, policy, consent, time, observation, gap, clipped, quiet,
    capacity, incomplete, unstable, floor_bound, consumed
};

class Calibration final {
    using Status = contracts::Status;
    using R = contracts::Result<Suggestion>;
public:
    static constexpr std::size_t max_observations = 512;
    explicit Calibration(Policy p, Grant g, std::uint64_t start) noexcept
        : policy_(p), grant_(g), start_(start), last_now_(start) {
        if (!valid_policy(p)) (void)reject(Fault::policy, Status::invalid);
        else if (!valid_grant(g, start)) (void)reject(Fault::consent, Status::unauthorized);
    }
    Calibration(const Calibration&) = delete;
    Calibration& operator=(const Calibration&) = delete;
    Calibration(Calibration&&) = delete;
    Calibration& operator=(Calibration&&) = delete;
    [[nodiscard]] Fault fault() const noexcept { return fault_; }
    [[nodiscard]] bool ready() const noexcept { return ready_ && fault_ == Fault::none; }

    [[nodiscard]] Status observe(const Observation& o, Grant live, std::uint64_t now) noexcept {
        if (fault_ != Fault::none) return status_;
        if (!valid_grant(live, now)) return reject(Fault::consent, Status::unauthorized);
        if (!time_ok(now)) return reject(Fault::time, Status::timeout);
        if (ready_) return reject(Fault::consumed, Status::conflict);
        const auto& s = o.stamp;
        if (s.epoch != grant_.epoch || !s.end_us || s.end_us < start_ ||
            s.first_sample % contracts::audio_hop || s.end_us > now ||
            now - s.end_us >= policy_.max_age_us ||
            o.rms > o.peak || o.peak > 32768 || o.clipped > 512)
            return reject(Fault::observation, Status::invalid);
        if ((!seen_ && s.end_us - start_ > policy_.max_gap_us) ||
            (seen_ && (s.end_us <= last_stamp_.end_us ||
                       s.end_us - last_stamp_.end_us > policy_.max_gap_us ||
                       s.first_sample <= last_stamp_.first_sample ||
                       s.first_sample - last_stamp_.first_sample != contracts::audio_hop)))
            return reject(Fault::gap, Status::conflict);
        last_stamp_ = s;
        seen_ = true;
        last_now_ = now;
        // Startup discard is explicit; no level retained before this point.
        if (s.end_us - start_ < policy_.warmup_us) return Status::ok;
        if (o.clipped) return reject(Fault::clipped, Status::conflict);
        if (o.rms > policy_.quiet_rms_limit || o.peak > policy_.quiet_peak_limit)
            return reject(Fault::quiet, Status::conflict);
        if (count_ == max_observations) return reject(Fault::capacity, Status::resource_limit);
        if (count_ == 0) first_end_ = s.end_us;
        samples_[count_++] = o.rms;
        ready_ = s.end_us - first_end_ >= policy_.window_us;
        return Status::ok;
    }

    [[nodiscard]] R finish(Grant live, std::uint64_t now) noexcept {
        if (fault_ != Fault::none) return R::failure(status_);
        if (!valid_grant(live, now)) return fail(Fault::consent, Status::unauthorized);
        if (!time_ok(now) || (seen_ && (now < last_stamp_.end_us ||
                 now - last_stamp_.end_us >= policy_.max_age_us)))
            return fail(Fault::time, Status::timeout);
        if (!ready_ || count_ < policy_.min_count)
            return fail(Fault::incomplete, Status::conflict);
        const auto p20 = quantile(20), p50 = quantile(50), p90 = quantile(90);
        const auto middle = count_ / 2U;
        std::uint32_t sum_a{}, sum_b{};
        for (std::size_t i = 0; i < count_; ++i)
            if (i < middle) sum_a += samples_[i]; else sum_b += samples_[i];
        const auto a = sum_a / static_cast<std::uint32_t>(middle);
        const auto b = sum_b / static_cast<std::uint32_t>(count_ - middle);
        const auto diff = a > b ? a - b : b - a;
        if (std::uint32_t{p90} - p20 > policy_.max_spread ||
            diff > policy_.max_half_mean_delta)
            return fail(Fault::unstable, Status::conflict);
        const auto floor = std::uint32_t{p90} + policy_.floor_margin;
        if (floor > policy_.floor_limit) return fail(Fault::floor_bound, Status::resource_limit);
        Suggestion out{grant_.epoch, grant_.session, first_end_, last_stamp_.end_us,
                       static_cast<std::uint16_t>(count_), p20, p50, p90,
                       static_cast<std::uint16_t>(floor)};
        // Terminal use. Clear the logical aggregate state; no physical wipe
        // or privacy stop/deletion attestation is implied by this method.
        (void)reject(Fault::consumed, Status::conflict);
        return R::success(std::move(out));
    }

    // Explicit local owner's revocation observation. No driver or permissions.
    void cancel() noexcept { (void)reject(Fault::consent, Status::unauthorized); }

private:
    static bool valid_policy(Policy p) noexcept {
        return p.window_us >= 2000000U && p.window_us <= 5000000U &&
            p.warmup_us <= 5000000U && p.max_gap_us && p.max_gap_us <= p.window_us &&
            p.max_age_us && p.max_age_us <= p.window_us &&
            p.min_count >= 10 && p.min_count <= max_observations &&
            p.quiet_rms_limit <= p.quiet_peak_limit && p.quiet_peak_limit <= 32768 &&
            p.max_spread <= 32768 && p.max_half_mean_delta <= 32768 &&
            p.floor_margin <= 32768 && p.floor_limit <= 32768;
    }
    bool valid_grant(Grant g, std::uint64_t now) const noexcept {
        return g.consent && g.epoch && g.session && g.epoch == grant_.epoch &&
               g.session == grant_.session && g.expires_us == grant_.expires_us &&
               now < g.expires_us;
    }
    bool time_ok(std::uint64_t now) const noexcept {
        const auto budget = std::uint64_t{policy_.warmup_us} + policy_.window_us +
            2U * std::uint64_t{policy_.max_gap_us} + policy_.max_age_us;
        return now >= last_now_ && now >= start_ && now - start_ <= budget;
    }
    // Exact nearest-rank estimates, no sort, no extra window and no heap.
    // Up to 16 bounded scans of <=512 aggregate levels per percentile.
    std::uint16_t quantile(std::uint32_t percent) const noexcept {
        const auto rank = (percent * static_cast<std::uint32_t>(count_) + 99U) / 100U;
        std::uint32_t lo = 0, hi = 32768;
        while (lo < hi) {
            const auto mid = lo + (hi - lo) / 2U;
            std::uint32_t n = 0;
            for (std::size_t i = 0; i < count_; ++i) if (samples_[i] <= mid) ++n;
            if (n >= rank) hi = mid; else lo = mid + 1U;
        }
        return static_cast<std::uint16_t>(lo);
    }
    Status reject(Fault f, Status s) noexcept {
        samples_.fill(0);
        count_ = 0; ready_ = false;
        fault_ = f; status_ = s;
        return s;
    }
    R fail(Fault f, Status s) noexcept { return R::failure(reject(f, s)); }
    const Policy policy_;
    const Grant grant_;
    const std::uint64_t start_;
    std::array<std::uint16_t, max_observations> samples_{};
    contracts::AudioStamp last_stamp_{};
    std::uint64_t first_end_{}, last_now_{};
    std::size_t count_{};
    bool seen_{}, ready_{};
    Fault fault_{Fault::none};
    Status status_{Status::invalid};
};

} // namespace luma::qualification::quiet

