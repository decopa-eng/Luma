#pragma once

#include "mqtt_callback_session.hpp"
#include "mqtt_native_producer_exit_witness.hpp"
#include "luma/platform/callback_fence.hpp"
#include "luma/contracts/result.hpp"
#include <cstddef>
#include <cstdint>

namespace luma::app {

enum class MqttRetireStep : std::uint8_t { stop=1, unregister_handler=2, destroy=3 };

// Immutable session and single-issued step. The trusted worker binds this
// ticket to its own retained native client and registration, not a mutable
// current client pointer. Worker cannot proceed autonomously to another step.
struct MqttRetireWork final {
    std::uint64_t session{};
    MqttRetireStep step{};
    [[nodiscard]] bool operator==(const MqttRetireWork&) const noexcept = default;
};
struct MqttRetireCompletion final {
    MqttRetireWork work{};
    contracts::Status status{contracts::Status::invalid}; // native API returned, translated by worker
};
struct MqttNativeDetachReceipt final {
    MqttRetireWork unregister_work{};
    bool all_callback_invocations_returned{};
    bool native_producers_excluded{};
    bool other_api_callers_excluded{};
};
struct MqttWorkerDetachReceipt final {
    MqttRetireWork destroy_work{};
    bool worker_context_detached{};
};

// One-shot, externally serialized retirement admission; never waits, invokes
// a vendor API, starts a task, releases a graph, or frees storage. Native
// operations may block indefinitely (notably pinned esp_mqtt_client_stop).
// A separately scheduled worker with task/context ownership must issue and
// attest each operation; owner polls its deadline without waiting for worker.
// Trusted independent detach receipts are required -- local fence drain or
// return of a vendor API alone is not proof of all invocations returning.
// The references, callback registration, worker and resource charge survive
// until explicit release_ready(), or permanently quarantine on ambiguity.
template<std::size_t MaxPackets>
class MqttNativeRetirement final {
    using Status=contracts::Status;
    using WorkResult=contracts::Result<MqttRetireWork>;
    enum class State : std::uint8_t {
        active, stop_ready, stop_pending, unregister_ready, unregister_pending,
        callback_detach, destroy_ready, destroy_pending, worker_detach,
        release_ready, quarantined
    };
public:
    MqttNativeRetirement(MqttCallbackSession<MaxPackets>& session,
                         platform::CallbackFence& fence) noexcept
        :session_(session),fence_(fence),identity_(session.identity()) {}
    // Explicit typed candidate route. The permanent witness and its exact
    // owner-observed immutable registration outlive this gate; caller must
    // independently authenticate native installation and callback provenance.
    MqttNativeRetirement(MqttCallbackSession<MaxPackets>& session,
                         platform::CallbackFence& fence,
                         MqttNativeProducerExitWitness& producer,
                         MqttProducerExitRegistration registration) noexcept
        :session_(session),fence_(fence),identity_(session.identity()),
         producer_witness_(&producer),producer_registration_(registration) {}
    MqttNativeRetirement(const MqttNativeRetirement&)=delete;
    MqttNativeRetirement& operator=(const MqttNativeRetirement&)=delete;

    // 'observed_running' is supplied ONLY after trusted observation of the
    // running task/registration (e.g. authentic BEFORE_CONNECT); esp_mqtt_start
    // returning success is not such an observation. No-start/unknown-start
    // disposal requires separate proof, not speculative stop or destroy.
    [[nodiscard]] Status begin(MqttCallbackIdentity observed_running, std::uint64_t now,
                               std::uint64_t deadline) noexcept {
        if (state_!=State::active) {
            const auto s=check_time(now);
            return s==Status::ok?Status::conflict:s;
        }
        // Revoke local effects even when native retirement cannot be admitted.
        revoke_local();
        if (!identity_.client || !identity_.session || observed_running!=identity_)
            return quarantine(Status::driver_fault);
        if (producer_witness_ && (producer_registration_.session!=identity_.session ||
                                  producer_witness_->quarantined()))
            return quarantine(Status::driver_fault);
        if (deadline<=now) return quarantine(Status::timeout);
        last_=now;deadline_=deadline;
        state_=State::stop_ready;
        return Status::ok;
    }

    // Nonblocking owner poll. Exactly one ticket ever issued for each phase.
    // Every call during retirement checks the single absolute deadline,
    // including pending worker operations and external detach waits.
    [[nodiscard]] WorkResult poll(std::uint64_t now) noexcept {
        const auto s=check_time(now);
        if (s!=Status::ok) return WorkResult::failure(s);
        if (!local_drained()) return WorkResult::failure(Status::busy);
        switch (state_) {
        case State::stop_ready:
            // No stop ticket leaves the owner until the exact installed
            // witness has been armed in this exact gate phase/deadline.
            if (producer_witness_ &&
                producer_witness_->arm_for_stop(producer_registration_,identity_.session)!=MqttProducerExitStatus::ok)
                return WorkResult::failure(quarantine(Status::driver_fault));
            return issue(MqttRetireStep::stop,State::stop_pending);
        case State::unregister_ready:
            return issue(MqttRetireStep::unregister_handler,State::unregister_pending);
        case State::destroy_ready:
            return issue(MqttRetireStep::destroy,State::destroy_pending);
        default: return WorkResult::failure(Status::busy);
        }
    }

    [[nodiscard]] Status complete(MqttRetireCompletion result, std::uint64_t now) noexcept {
        if (state_==State::release_ready) return quarantine(Status::driver_fault);
        const auto s=check_time(now);
        if (s!=Status::ok) return s;
        if (result.status!=Status::ok || result.work.session!=identity_.session)
            return quarantine(Status::driver_fault);
        if (state_==State::stop_pending && result.work.step==MqttRetireStep::stop) {
            state_=State::unregister_ready;return Status::ok;
        }
        if (state_==State::unregister_pending && result.work.step==MqttRetireStep::unregister_handler) {
            state_=State::callback_detach;return Status::ok;
        }
        if (state_==State::destroy_pending && result.work.step==MqttRetireStep::destroy) {
            state_=State::worker_detach;return Status::ok;
        }
        return quarantine(Status::driver_fault);
    }

    // Independent trusted observer confirms that even rejected SDK callback
    // invocations returned, and other event producers/API users are excluded.
    // These fields carry an external assertion; the gate cannot generate or
    // prove it using the vendor unregister return or local fence alone.
    [[nodiscard]] Status confirm_native_detach(MqttNativeDetachReceipt receipt,
                                               std::uint64_t now) noexcept {
        if (state_==State::release_ready) return quarantine(Status::driver_fault);
        const auto s=check_time(now);
        if (s!=Status::ok) return s;
        if (producer_witness_ || state_!=State::callback_detach ||
            receipt.unregister_work!=work(MqttRetireStep::unregister_handler) ||
            !receipt.all_callback_invocations_returned || !receipt.native_producers_excluded ||
            !receipt.other_api_callers_excluded || !local_drained())
            return quarantine(Status::driver_fault);
        state_=State::destroy_ready;
        return Status::ok;
    }

    // The typed producer route cannot use the generic native-producer
    // assertion above. Still require independent callback/API exclusion
    // and successful stop + unregister + local drain. A modeled producer
    // ack may arrive before stop returns; it is consumed only here.
    [[nodiscard]] Status confirm_native_detach_from_producer(
        MqttRetireWork unregister_work, bool callbacks_returned, bool api_callers_excluded,
        std::uint64_t now) noexcept {
        if (state_==State::release_ready) return quarantine(Status::driver_fault);
        const auto s=check_time(now);
        if (s!=Status::ok) return s;
        if (!producer_witness_ || State::callback_detach!=state_ ||
            unregister_work!=work(MqttRetireStep::unregister_handler) ||
            !callbacks_returned || !api_callers_excluded || !local_drained())
            return quarantine(Status::driver_fault);
        const auto observation=producer_witness_->observe(producer_registration_);
        if (observation.status==MqttProducerExitStatus::pending) return Status::busy;
        if (observation.status!=MqttProducerExitStatus::ok || !observation.receipt ||
            observation.receipt->registration!=producer_registration_ ||
            producer_witness_->quarantined())
            return quarantine(Status::driver_fault);
        state_=State::destroy_ready;
        return Status::ok;
    }

    // Owner-only admission for requesting a worker-side logical context
    // detach. Same single deadline, exact destroy ticket and gate phase;
    // this neither advances the phase nor creates a detach receipt.
    [[nodiscard]] Status admit_worker_detach_request(MqttRetireWork destroy,
                                                    std::uint64_t now) noexcept {
        const auto s=check_time(now);
        if (s!=Status::ok) return s;
        if (state_!=State::worker_detach || destroy!=work(MqttRetireStep::destroy) ||
            !local_drained())
            return quarantine(Status::driver_fault);
        return Status::ok;
    }

    // Destroy success is still not worker-context detachment. The independent
    // receipt must attest the worker no longer references registration/graph.
    [[nodiscard]] Status confirm_worker_detach(MqttWorkerDetachReceipt receipt,
                                               std::uint64_t now) noexcept {
        if (state_==State::release_ready) return quarantine(Status::driver_fault);
        const auto s=check_time(now);
        if (s!=Status::ok) return s;
        if (state_!=State::worker_detach || receipt.destroy_work!=work(MqttRetireStep::destroy) ||
            !receipt.worker_context_detached || !local_drained())
            return quarantine(Status::driver_fault);
        state_=State::release_ready;
        return Status::ok;
    }

    [[nodiscard]] bool release_ready() const noexcept {
        return state_==State::release_ready && (!producer_witness_ || !producer_witness_->quarantined());
    }
    // Snapshot only: a fault while active does not itself mutate the local
    // owner state. Every subsequent owner operation revokes it on quarantine.
    [[nodiscard]] bool quarantined() const noexcept {
        return state_==State::quarantined || (producer_witness_ && producer_witness_->quarantined());
    }

private:
    // Idempotent owner-side revocation, including a sticky witness failure
    // first observed by an owner operation while the gate is still active.
    void revoke_local() noexcept {
        session_.retire_local();
        fence_.close();
    }
    [[nodiscard]] bool local_drained() const noexcept {
        return session_.local_retired_idle() && fence_.drained();
    }
    [[nodiscard]] MqttRetireWork work(MqttRetireStep step) const noexcept {
        return {identity_.session,step};
    }
    [[nodiscard]] WorkResult issue(MqttRetireStep step, State pending) noexcept {
        state_=pending;
        return WorkResult::success(work(step));
    }
    [[nodiscard]] Status quarantine(Status error) noexcept {
        revoke_local();
        if (producer_witness_) producer_witness_->quarantine();
        state_=State::quarantined;error_=error;
        return error;
    }
    [[nodiscard]] Status terminal_or_conflict() const noexcept {
        return state_==State::quarantined?error_:Status::conflict;
    }
    [[nodiscard]] Status check_time(std::uint64_t now) noexcept {
        if (state_!=State::quarantined && producer_witness_ && producer_witness_->quarantined())
            return quarantine(Status::driver_fault);
        if (state_==State::active || state_==State::release_ready || state_==State::quarantined)
            return terminal_or_conflict();
        if (now<last_) return quarantine(Status::driver_fault);
        if (now>=deadline_) return quarantine(Status::timeout);
        last_=now;
        return Status::ok;
    }
    MqttCallbackSession<MaxPackets>& session_;
    platform::CallbackFence& fence_;
    const MqttCallbackIdentity identity_;
    MqttNativeProducerExitWitness* const producer_witness_{};
    const MqttProducerExitRegistration producer_registration_{};
    std::uint64_t last_{},deadline_{};
    State state_{State::active};
    Status error_{Status::driver_fault};
};

} // namespace luma::app

