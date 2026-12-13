#pragma once

#include "luma/resources/exclusive_lease.hpp"

namespace luma::app {

struct AudioCaptureToken {
    std::uint64_t runtime_epoch{}, capture_epoch{};
    constexpr bool operator==(const AudioCaptureToken&) const noexcept = default;
};

// Owner-task only. Native must independently hold cutoff, stop/delete DMA,
// unregister all producers, and verify external resource/worker quiescence.
// This is a logical interlock, not authorization for physical flash or IO.
template<class Issuer,class Native>
class MaintenanceInterlock final {
    using Status=contracts::Status;
    using Handle=resources::ReservationHandle;
public:
    MaintenanceInterlock(Issuer& issuer,Native& native,std::uint64_t epoch) noexcept
        : issuer_(issuer),native_(native),epoch_(epoch),audio_{epoch,0} {}
    MaintenanceInterlock(const MaintenanceInterlock&)=delete;
    MaintenanceInterlock& operator=(const MaintenanceInterlock&)=delete;
    template<class Port>
    [[nodiscard]] bool matches(std::uint64_t epoch,const Port& port) const noexcept {
        return epoch && epoch==epoch_ && port.matches(issuer_,epoch);
    }
    [[nodiscard]] bool healthy() const noexcept { return !fault_ && !issuer_.sealed(); }
    [[nodiscard]] Status activate_scope(std::uint64_t epoch) noexcept {
        if (!valid(epoch) || activated_ || !healthy() || cutoff_requested_) return Status::conflict;
        activated_=true; return Status::ok;
    }
    // One capture lifetime per maintenance composition. A distinct fresh
    // binding epoch is supplied by the trusted epoch issuer. No PCM stored.
    [[nodiscard]] Status start_audio(Handle h,std::uint32_t mask,resources::ResourceCredits minimum,
                                     std::uint64_t capture_epoch,bool consent) noexcept {
        if (!consent) return Status::unauthorized;
        if (!activated_ || cutoff_requested_ || capture_epoch<=epoch_ || audio_bound_ || stopping_ || issuer_.sealed() || fault_) return Status::conflict;
        const auto required=native_.minimum_audio_credits();
        if (!required.ok()) return required.status();
        if (minimum.bytes<required.get()->bytes || minimum.cycles<required.get()->cycles) return Status::resource_limit;
        if (auto s=issuer_.bind(h,mask,minimum,capture_epoch);s!=Status::ok) return s;
        audio_={epoch_,capture_epoch}; audio_handle_=h; audio_bound_=true;
        const auto s=issuer_.use(h,[this]() noexcept { return native_.start_audio(audio_); });
        if (s!=Status::ok) { fault_=true; (void)request_audio_stop(epoch_); }
        return s;
    }
    [[nodiscard]] bool accepts_audio(AudioCaptureToken token) const noexcept {
        return audio_bound_ && !stopping_ && !fault_ && token==audio_ && issuer_.usable(audio_handle_);
    }
    // Serialized owner check for a specific consumer binding, not a token alone.
    [[nodiscard]] bool audio_binding_matches(AudioCaptureToken token,Handle lease,const Native& port) const noexcept {
        return &native_==&port && audio_bound_ && token==audio_ && lease.incarnation==audio_handle_.incarnation &&
            lease.sequence==audio_handle_.sequence && lease.slot==audio_handle_.slot;
    }
    [[nodiscard]] bool accepts_audio(AudioCaptureToken token,Handle lease,const Native& port) const noexcept {
        return audio_binding_matches(token,lease,port) && accepts_audio(token);
    }
    [[nodiscard]] Status request_cutoff(std::uint64_t epoch) noexcept {
        if (!valid(epoch)) return Status::conflict;
        cutoff_requested_=true; return native_.request_cutoff(epoch);
    }
    [[nodiscard]] Status block_new_leases(std::uint64_t epoch) noexcept {
        if (!valid(epoch)) return Status::conflict;
        return issuer_.seal();
    }
    [[nodiscard]] Status request_audio_stop(std::uint64_t epoch) noexcept {
        if (!valid(epoch)) return Status::conflict;
        if (stopping_) return stop_status_;
        stopping_=true; // invalidate samples before any stop request
        if (audio_bound_ && issuer_.revoke(audio_handle_)!=Status::ok) fault_=true;
        stop_status_=native_.request_audio_stop(audio_); // capture_epoch=0 asks for absence proof
        if (stop_status_!=Status::ok) fault_=true;
        return stop_status_;
    }
    [[nodiscard]] Status verify_cutoff(std::uint64_t epoch) noexcept {
        if (!valid(epoch) || !cutoff_requested_) return Status::conflict;
        return native_.verify_cutoff(epoch);
    }
    [[nodiscard]] Status verify_audio_stopped(std::uint64_t epoch) noexcept {
        if (!valid(epoch) || !stopping_) return Status::conflict;
        if (auto s=native_.verify_audio_stopped(audio_);s!=Status::ok) return s;
        if (auto s=native_.verify_audio_released(audio_);s!=Status::ok) return s;
        if (audio_bound_) {
            const auto s=issuer_.release(audio_handle_,[this]() noexcept {
                if (auto proof=native_.verify_audio_stopped(audio_);proof!=Status::ok) return proof;
                return native_.verify_audio_released(audio_);
            });
            if (s!=Status::ok) return s;
            audio_bound_=false;
        }
        return Status::ok;
    }
    [[nodiscard]] Status verify_quiescent(std::uint64_t epoch) noexcept {
        if (!valid(epoch) || fault_ || active_ || !issuer_.quiescent()) return Status::busy;
        return native_.verify_quiescent(epoch);
    }
    [[nodiscard]] Status enter_scope(std::uint64_t epoch) noexcept {
        if (!valid(epoch) || !activated_ || opened_ || !proofs()) return Status::conflict;
        opened_=true; return Status::ok;
    }
    // Synchronous, bounded, non-reentrant worker chunk. No async start or
    // retained callback permitted. Reentrant entry/finish is rejected.
    template<class Work>
    [[nodiscard]] Status run_worker(std::uint64_t epoch,Work&& work) noexcept {
        static_assert(noexcept(work()));
        if (!valid(epoch) || !opened_ || finished_ || active_ || !proofs() || native_.verify_worker_idle(epoch)!=Status::ok) return Status::conflict;
        active_=true;
        const auto result=work();
        active_=false;
        if (result!=Status::ok || !proofs() || native_.verify_worker_idle(epoch)!=Status::ok) { fault_=true; return Status::driver_fault; }
        return Status::ok;
    }
    [[nodiscard]] Status finish_scope(std::uint64_t epoch) noexcept {
        if (!valid(epoch) || !opened_ || finished_ || active_ || !proofs()) return Status::conflict;
        if (auto s=native_.verify_worker_idle(epoch);s!=Status::ok) return s;
        finished_=true; return Status::ok;
    }
private:
    [[nodiscard]] bool valid(std::uint64_t e) const noexcept { return e && e==epoch_; }
    [[nodiscard]] bool proofs() noexcept {
        return verify_cutoff(epoch_)==Status::ok && verify_audio_stopped(epoch_)==Status::ok && verify_quiescent(epoch_)==Status::ok;
    }
    Issuer& issuer_; Native& native_;
    const std::uint64_t epoch_;
    AudioCaptureToken audio_;
    Handle audio_handle_{};
    Status stop_status_{Status::invalid};
    bool activated_{},audio_bound_{},stopping_{},cutoff_requested_{},fault_{},opened_{},active_{},finished_{};
};

} // namespace luma::app
