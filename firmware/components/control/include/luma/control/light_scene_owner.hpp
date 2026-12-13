#pragma once

#include "luma/control/light_intent_owner.hpp"
#include <optional>

namespace luma::control {

// Logical configuration only, not a frame, durable generation or TX evidence.
// request_stamp identifies source intent; applied_revision identifies this commit.
struct AppliedLightScene {
    contracts::ControlStamp request_stamp;
    std::uint8_t effective_brightness;
    contracts::Rgb8 color;
    std::uint64_t applied_revision;
    contracts::EffectSelection effect{};
};

// Prepared value owns no leases or pixels. Resource preparation is external.
class PreparedLightScene final {
public:
    [[nodiscard]] static constexpr auto prepare(LightIntentSnapshot intent,
                                               std::uint8_t effective) noexcept;
private:
    template<contracts::UnsignedInteger Counter>
    requires (sizeof(Counter) <= sizeof(std::uint64_t) && std::numeric_limits<Counter>::max() >= 3)
    friend class LightSceneOwner;
    constexpr PreparedLightScene(LightIntentSnapshot intent, std::uint8_t effective) noexcept
        : intent_(intent), effective_(effective) {}
    LightIntentSnapshot intent_;
    std::uint8_t effective_;
};

constexpr auto PreparedLightScene::prepare(LightIntentSnapshot intent, std::uint8_t effective) noexcept {
    using contracts::Status;
    using R = contracts::Result<PreparedLightScene>;
    if (intent.stamp.epoch == 0 || intent.preferred_brightness == 0 ||
        (intent.protection_latched && intent.requested_on)) return R::failure(Status::invalid);
    if (intent.terminal_fault) return R::failure(Status::driver_fault);
    if (auto s=contracts::validate_effect(intent.effect);s!=Status::ok) return R::failure(s);
    if (effective > intent.preferred_brightness || (!intent.requested_on && effective != 0))
        return R::failure(Status::invalid);
    return R::success(PreparedLightScene(intent, effective));
}

// Single owner task, one runtime epoch. Intent owner must outlive this object.
// Read live intent directly, never accept an adapter-supplied current snapshot.
// Call only at the actual frame boundary
// after the trusted gateway/owner has revalidated permission and resources.
// This class cannot attest either prerequisite, or publish across tasks.
template<contracts::UnsignedInteger Counter = std::uint64_t>
requires (sizeof(Counter) <= sizeof(std::uint64_t) && std::numeric_limits<Counter>::max() >= 3)
class LightSceneOwner final {
public:
    explicit LightSceneOwner(const LightIntentOwner<Counter>& intent) noexcept : intent_(intent) {}
    LightSceneOwner(const LightIntentOwner<Counter>&&) = delete;
    LightSceneOwner(const LightSceneOwner&) = delete;
    LightSceneOwner& operator=(const LightSceneOwner&) = delete;

    [[nodiscard]] contracts::Status commit_at_boundary(const PreparedLightScene& prepared) noexcept {
        const auto current = intent_.snapshot();
        using contracts::Status;
        const auto& old = prepared.intent_;
        if (current.stamp.epoch == 0) return Status::invalid;
        if (current.terminal_fault || exhausted_) return Status::driver_fault;
        const auto fresh = contracts::check_expectation(current.stamp,
            {old.stamp.epoch, old.stamp.off_fence, old.stamp.revision});
        if (fresh != Status::ok) return fresh;
        // Reject inconsistent trusted snapshots even if their stamps match.
        if (current.requested_on != old.requested_on || current.preferred_brightness != old.preferred_brightness ||
            current.color != old.color || current.effect != old.effect || current.protection_latched != old.protection_latched)
            return Status::conflict;
        if (committed_ && (current.stamp.revision < committed_->request_stamp.revision ||
                           current.stamp.off_fence < committed_->request_stamp.off_fence))
            return Status::conflict;
        if (committed_ && current.stamp.revision == committed_->request_stamp.revision &&
            current.stamp.off_fence == committed_->request_stamp.off_fence &&
            prepared.effective_ == committed_->effective_brightness && current.color == committed_->color && current.effect == committed_->effect)
            return Status::ok;
        if (applied_revision_ == std::numeric_limits<Counter>::max()) {
            exhausted_ = true;
            return Status::resource_limit;
        }
        ++applied_revision_;
        committed_ = AppliedLightScene{current.stamp, prepared.effective_, current.color, applied_revision_, current.effect};
        return Status::ok;
    }

    // Historical logical commit, never evidence of present light or TX.
    [[nodiscard]] std::optional<AppliedLightScene> last_committed() const noexcept { return committed_; }

    // A prior admitted scene may remain eligible during ordinary revision
    // changes. OFF/fault/epoch or fence changes immediately veto it. A null
    // result requires blackout handling by the output owner, not physical OFF.
    [[nodiscard]] std::optional<AppliedLightScene> eligible_lit_scene() const noexcept {
        const auto current = intent_.snapshot();
        if (exhausted_ || !committed_ || current.stamp.epoch != committed_->request_stamp.epoch || current.stamp.epoch == 0 ||
            !current.requested_on || current.protection_latched || current.terminal_fault ||
            current.stamp.off_fence != committed_->request_stamp.off_fence ||
            current.stamp.revision < committed_->request_stamp.revision ||
            committed_->effective_brightness == 0) return std::nullopt;
        return committed_;
    }
private:
    const LightIntentOwner<Counter>& intent_;
    std::optional<AppliedLightScene> committed_;
    Counter applied_revision_{};
    bool exhausted_{};
};

} // namespace luma::control
