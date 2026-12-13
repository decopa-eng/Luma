#pragma once

#include "audio_start_grant.hpp"
#include <limits>

namespace luma::app {

// Exact scope of a trusted local start event, not network input or a proof.
struct LocalConsentScope {
    std::uint64_t local_session{}, event_sequence{}, expected_generation{};
    AudioCaptureToken token;
    resources::ReservationHandle lease;
    std::uint32_t mask{};
    resources::ResourceCredits minimum{};
    std::uint64_t expires_us{};
};

[[nodiscard]] constexpr bool same_lease(resources::ReservationHandle a,resources::ReservationHandle b) noexcept {
    return a.incarnation==b.incarnation && a.sequence==b.sequence && a.slot==b.slot;
}

// One serialized owner, unique lifetime per runtime; verifier is bound at
// composition, not chosen by a requester. Verifier must authenticate the exact
// local event AND scope and recheck live session permission. Its methods are
// bounded, noexcept, non-reentrant. No wall-clock or client-supplied time.
// Claims remain caller-owned until native binding; expiry/revoke is NOT release.
template<class Verifier>
class LocalConsentAuthority final {
    using Status=contracts::Status;
    using R=contracts::Result<AudioStartGrant>;
public:
    LocalConsentAuthority(Verifier& verifier,std::uint64_t epoch,std::uint64_t max_ttl,
                          std::uint64_t origin,std::uint64_t generation=0) noexcept
        : verifier_(verifier),epoch_(epoch),max_ttl_(max_ttl),last_(origin),generation_(generation) {}
    LocalConsentAuthority(const LocalConsentAuthority&)=delete;
    LocalConsentAuthority& operator=(const LocalConsentAuthority&)=delete;
    [[nodiscard]] std::uint64_t generation() const noexcept { return generation_; }
    template<class Proof>
    [[nodiscard]] R issue(const Proof& proof,LocalConsentScope s,std::uint64_t now) noexcept {
        static_assert(noexcept(verifier_.verify_local_consent(proof,s)));
        if (!clock(now)) return R::failure(Status::conflict);
        if (sealed_ || generation_==max) return R::failure(Status::resource_limit);
        if (!epoch_ || !max_ttl_ || !s.local_session || !s.event_sequence ||
            s.token.runtime_epoch!=epoch_ || s.token.capture_epoch<=epoch_ ||
            s.lease.incarnation!=epoch_ || !s.lease.sequence || !s.mask ||
            !s.minimum.bytes || !s.minimum.cycles || s.expires_us<=now || s.expires_us-now>max_ttl_)
            return R::failure(Status::invalid);
        if (!verifier_.verify_local_consent(proof,s)) return R::failure(Status::unauthorized);
        // Event sequences are global to this trusted local runtime verifier,
        // not per session; reconnect must not reset the high-water mark.
        if (s.expected_generation!=generation_ || s.event_sequence<=last_event_ || s.token.capture_epoch<=last_capture_)
            return R::failure(Status::conflict);
        if (scope_) return R::failure(Status::busy);
        last_event_=s.event_sequence; last_capture_=s.token.capture_epoch;
        ++generation_; scope_=s;
        return R::success(AudioStartGrant{s.token,s.lease,generation_,s.expires_us});
    }
    // Exact pending grant/mask/credits only. Consume BEFORE calling the
    // existing runtime start path, including failed starts. Scheduler checks
    // its own live time/protection; verifier is checked again after start.
    template<class Scheduler>
    [[nodiscard]] Status start_capture(Scheduler& scheduler,AudioStartGrant g,std::uint32_t mask,
                                      resources::ResourceCredits minimum,std::uint64_t now) noexcept {
        static_assert(noexcept(scheduler.start_capture(g,mask,minimum,true)));
        static_assert(noexcept(scheduler.stop_capture(g.token)));
        static_assert(noexcept(verifier_.still_authorized(*scope_)));
        if (!clock(now)) return Status::conflict;
        if (sealed_ || !scope_ || active_) return Status::unauthorized;
        const auto s=*scope_;
        if (g.consent_generation!=generation_ || g.token!=s.token || !same_lease(g.lease,s.lease) ||
            g.expires_us!=s.expires_us || mask!=s.mask || minimum!=s.minimum) return Status::conflict;
        scope_.reset();
        if (!verifier_.still_authorized(s)) return Status::unauthorized;
        const auto started=scheduler.start_capture(g,mask,minimum,true);
        if (started!=Status::ok) return started;
        if (!verifier_.still_authorized(s)) {
            (void)invalidate();
            const auto stopped=scheduler.stop_capture(g.token);
            return stopped==Status::ok?Status::unauthorized:stopped;
        }
        scope_=s; active_=true;
        return Status::ok;
    }
    // Owner checks this together with live interlock/consumer eligibility.
    // The grant TTL controls START, not duration of an admitted capture.
    [[nodiscard]] bool active_authorized(AudioCaptureToken token,resources::ReservationHandle lease) noexcept {
        return !sealed_ && active_ && scope_ && token==scope_->token && same_lease(lease,scope_->lease) &&
            verifier_.still_authorized(*scope_);
    }
    // Pump on the owner independently of rendering, including idle/blackout.
    // A lost local session or clock fault must stop, not merely neutralize
    // an effect. Actual native cross-task privacy and stop proof remain required.
    template<class Interlock>
    [[nodiscard]] Status service(Interlock& safety,std::uint64_t now) noexcept {
        if (!clock(now) || (scope_ && (sealed_ || !verifier_.still_authorized(*scope_) ||
            (active_ && !safety.accepts_audio(scope_->token))))) return mute(safety);
        return Status::ok;
    }
    // Dedicated owner safety lane, no renderer, normal queue, clock or grant.
    // The bound interlock must own this exact runtime. Stop request is not ACK.
    template<class Interlock>
    [[nodiscard]] Status mute(Interlock& safety) noexcept {
        static_assert(noexcept(safety.request_audio_stop(epoch_)));
        const auto revoked=invalidate();
        const auto stopped=safety.request_audio_stop(epoch_);
        return stopped==Status::ok?revoked:stopped;
    }
private:
    static constexpr auto max=std::numeric_limits<std::uint64_t>::max();
    [[nodiscard]] Status invalidate() noexcept {
        scope_.reset(); active_=false;
        if (generation_==max) { sealed_=true; return Status::resource_limit; }
        ++generation_; return Status::ok;
    }
    [[nodiscard]] bool clock(std::uint64_t now) noexcept {
        if (now<last_) { if (!active_) scope_.reset(); sealed_=true; return false; }
        last_=now;
        if (!active_ && scope_ && now>=scope_->expires_us) scope_.reset();
        return true;
    }
    Verifier& verifier_;
    const std::uint64_t epoch_,max_ttl_;
    std::uint64_t last_,generation_,last_event_{},last_capture_{};
    std::optional<LocalConsentScope> scope_;
    bool sealed_{},active_{};
};

} // namespace luma::app
