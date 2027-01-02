#pragma once

#include "luma/contracts/tx_lease.hpp"
#include "luma/render/preview_samples.hpp"
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

namespace luma::render {

// Candidate owner-only digital preview, no transport, auth issuance or driver
// call. The caller must already verify completion, live admission, OFF fence
// and subscriber authority. Token fields below are correlation, not grants.
struct PreviewSubscription {
    std::uint64_t epoch{}, generation{};
    constexpr bool operator==(const PreviewSubscription&) const noexcept = default;
};
struct PreviewRecord {
    PreviewSubscription subscriber;
    contracts::TxToken completed;
    std::uint64_t sampled_us{};
    PreviewSamples samples;
};
enum class PreviewOffer : std::uint8_t {
    accepted, no_subscriber, rate_limited, stale, ineligible, invalid, clock_fault
};

class PreviewMailbox final {
    using Status = contracts::Status;
    using R = contracts::Result<PreviewRecord>;
public:
    static constexpr std::uint64_t period_us = 200000;
    PreviewMailbox(std::uint64_t epoch, std::uint32_t slot, std::uint64_t origin) noexcept
        : epoch_(epoch), slot_(slot), last_now_(origin) {}
    PreviewMailbox(const PreviewMailbox&) = delete;
    PreviewMailbox& operator=(const PreviewMailbox&) = delete;
    PreviewMailbox(PreviewMailbox&&) = delete;
    PreviewMailbox& operator=(PreviewMailbox&&) = delete;

    // One initial subscriber. Never reset/reuse an epoch or generation while
    // old messages can exist. External owner issues and authorizes the token.
    [[nodiscard]] Status subscribe(PreviewSubscription sub, std::uint64_t now) noexcept {
        if (!clock(now)) return Status::driver_fault;
        if (sub.epoch != epoch_ || !sub.generation || sub.generation <= subscriber_high_)
            return Status::conflict;
        if (subscriber_) return Status::busy;
        subscriber_high_ = sub.generation;
        subscriber_ = sub;
        pending_.reset();
        return Status::ok;
    }

    [[nodiscard]] Status unsubscribe(PreviewSubscription sub, std::uint64_t now) noexcept {
        if (!clock(now)) return Status::driver_fault;
        if (!subscriber_ || *subscriber_ != sub) return Status::conflict;
        subscriber_.reset();
        pending_.reset();
        return Status::ok;
    }

    // Caller-supplied invalidation on OFF/fault/scene authority loss. The
    // subscriber, sequence high-water and cadence are not reset by a veto.
    // Control samples advance preview time. A preview fault stays local.
    void observe_time(std::uint64_t now) noexcept { (void)clock(now); }
    void invalidate(std::uint64_t now) noexcept {
        (void)clock(now);
        pending_.reset();
    }

    // The completion must be a new trusted same-slot upstream frame record.
    // A failure to sample is intentionally separate from output success.
    // No span escape, callback, heap, IO, transport or per-frame allocation.
    [[nodiscard]] PreviewOffer offer(contracts::TxToken completed, bool eligible,
            std::span<const contracts::FinalRgb8> final_codes,
            std::uint32_t caller_capacity, std::uint64_t now) noexcept {
        if (!clock(now)) return PreviewOffer::clock_fault;
        if (completed.epoch != epoch_ || completed.slot != slot_ || !completed.sequence ||
            completed.sequence <= frame_high_) return PreviewOffer::stale;
        // Do not replay previously seen completion data (even an offer dropped
        // for admission, absent subscriber, pacing or invalid span).
        frame_high_ = completed.sequence;
        if (!eligible) { pending_.reset(); return PreviewOffer::ineligible; }
        if (!subscriber_) return PreviewOffer::no_subscriber;
        // No catch-up/burst and no timing reset on subscriber churn.
        if (emitted_ && now - last_emit_ < period_us) return PreviewOffer::rate_limited;
        auto result = project_strip_preview(final_codes, caller_capacity);
        if (!result.ok()) { pending_.reset(); return PreviewOffer::invalid; }
        pending_.emplace(PreviewRecord{*subscriber_, completed, now, *result.get()});
        last_emit_ = now;
        emitted_ = true;
        return PreviewOffer::accepted;
    }

    // Same owner consumes at most one owned latest record. This is not a
    // cross-task mailbox or a network queue. Slow consumption never blocks
    // control; an old pending record is overwritten only by a new accepted one.
    [[nodiscard]] R take(PreviewSubscription sub, std::uint64_t now,
                         std::uint64_t max_age_us) noexcept {
        if (!clock(now)) return R::failure(Status::driver_fault);
        if (!subscriber_ || *subscriber_ != sub) return R::failure(Status::unauthorized);
        if (!max_age_us) return R::failure(Status::invalid);
        if (!pending_) return R::failure(Status::busy);
        if (now - pending_->sampled_us >= max_age_us) {
            pending_.reset();
            return R::failure(Status::timeout);
        }
        auto copy = *pending_;
        pending_.reset();
        return R::success(std::move(copy));
    }

private:
    bool clock(std::uint64_t now) noexcept {
        if (clock_fault_ || !epoch_ || now < last_now_) {
            clock_fault_ = true;
            pending_.reset();
            subscriber_.reset();
            return false;
        }
        last_now_ = now;
        return true;
    }
    const std::uint64_t epoch_;
    const std::uint32_t slot_;
    std::uint64_t last_now_{}, last_emit_{}, subscriber_high_{}, frame_high_{};
    std::optional<PreviewSubscription> subscriber_;
    std::optional<PreviewRecord> pending_;
    bool emitted_{}, clock_fault_{};
};

} // namespace luma::render

