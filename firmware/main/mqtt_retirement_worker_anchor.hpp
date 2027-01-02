#pragma once

#include "mqtt_retirement_executor.hpp"
#include <atomic>
#include <cstdint>
#include <utility>

namespace luma::app {

class MqttRetirementWorkerAnchor;

// Session-owned context, retained until the independent gate releases it.
// This owns the exact matching mailbox and executor, not the SDK registration
// or its pointed-to binding; that separate lifetime must also be retained.
// All public calls are owner-only. Only the anchor's worker-scoped private
// call can execute one operation. A context can attach to only one anchor.
class MqttRetirementWorkerSession final {
    using Status=contracts::Status;
    using CompletionResult=contracts::Result<MqttRetireCompletion>;
public:
    explicit MqttRetirementWorkerSession(MqttRetirementOperations operations) noexcept
        :session_(operations.session),mailbox_(session_),executor_(mailbox_,operations) {}
    MqttRetirementWorkerSession(const MqttRetirementWorkerSession&)=delete;
    MqttRetirementWorkerSession& operator=(const MqttRetirementWorkerSession&)=delete;

    [[nodiscard]] Status offer(MqttRetireWork work) noexcept {
        return attached_?mailbox_.offer(work):Status::conflict;
    }
    [[nodiscard]] CompletionResult take() noexcept {
        if (!attached_) return CompletionResult::failure(Status::conflict);
        auto receipt=mailbox_.take();
        if (receipt.ok() && receipt.get()->status==Status::ok &&
            receipt.get()->work==MqttRetireWork{session_,MqttRetireStep::destroy})
            destroy_taken_=true;
        return receipt;
    }
    void close() noexcept { mailbox_.close(); }
    [[nodiscard]] bool closed() const noexcept { return mailbox_.closed(); }
    [[nodiscard]] bool completion_resident() const noexcept { return mailbox_.completion_resident(); }

private:
    friend class MqttRetirementWorkerAnchor;
    const std::uint64_t session_;
    MqttRetirementMailbox mailbox_;
    MqttRetirementExecutor executor_;
    bool attached_{};      // serialized owner, never reset
    bool destroy_taken_{}; // serialized owner, exact successful destroy VALUE
};

// Permanent, externally retained single-owner/single-worker anchor. It must
// outlive every worker entry (including task wait/park); never a session-stack
// object, join, scheduler, hardware action or proof of FreeRTOS task deletion.
// A worker has only a scoped session borrow per service call. After the owner
// has accepted a successful destroy completion in the INDEPENDENT gate,
// the owner requests detach; a later worker service clears the only stored
// session pointer and publishes a scalar release-ordered terminal state.
// The owner observes that terminal state to obtain a one-shot exact receipt;
// the gate independently decides release eligibility/deadline. No slot reuse,
// no forced task deletion and no cancellation of a claimed native call.
// At timeout or ambiguity owner quarantine closes the attached mailbox before
// latching the anchor; context/registration/worker/resource charge stay retained.
class MqttRetirementWorkerAnchor final {
    using Status=contracts::Status;
    using DetachResult=contracts::Result<MqttWorkerDetachReceipt>;
    static constexpr std::uint32_t stage_mask=7U;
    static constexpr std::uint32_t empty=0U,attaching=1U,ready=2U,borrowed=3U,
        detaching=4U,detached=5U,receipt_taken=6U;
    static constexpr std::uint32_t detach_bit=8U,fault_bit=16U;
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
public:
    explicit MqttRetirementWorkerAnchor(std::uint64_t session) noexcept:session_(session) {}
    MqttRetirementWorkerAnchor(const MqttRetirementWorkerAnchor&)=delete;
    MqttRetirementWorkerAnchor& operator=(const MqttRetirementWorkerAnchor&)=delete;

    // Owner only. Publish the complete retained context before worker access.
    [[nodiscard]] Status attach(MqttRetirementWorkerSession& context) noexcept {
        auto expected=empty;
        if (!state_.compare_exchange_strong(expected,attaching,std::memory_order_acq_rel))
            return blocked(expected);
        if (!session_ || context.session_!=session_ || context.attached_ || context.closed())
            return fault();
        context.attached_=true;
        context_=&context;
        const auto old=state_.fetch_xor(attaching^ready,std::memory_order_release);
        return old&fault_bit?Status::driver_fault:Status::ok;
    }

    // Worker only. No autonomous native-operation chaining. A successful
    // borrowed CAS excludes reentry, even if an operation synchronously
    // invokes service_one. Native calls may block indefinitely. The detach
    // branch is a separate service invocation, after the borrowed helper
    // returned; it uses no graph pointer except clearing the anchor slot.
    [[nodiscard]] Status service_one() noexcept {
        auto expected=state_.load(std::memory_order_acquire);
        if (expected==ready) {
            if (!state_.compare_exchange_strong(expected,borrowed,std::memory_order_acq_rel))
                return blocked(expected);
            const auto result=execute_scoped();
            const auto old=state_.fetch_xor(borrowed^ready,std::memory_order_release);
            return old&fault_bit?Status::driver_fault:result;
        }
        if (expected==(ready|detach_bit)) {
            if (!state_.compare_exchange_strong(expected,detaching|detach_bit,std::memory_order_acq_rel))
                return blocked(expected);
            context_=nullptr;
            // Clear the pointer before publishing. From this transition on,
            // future service calls cannot access any session memory.
            const auto old=state_.fetch_xor(detaching^detached,std::memory_order_release);
            return old&fault_bit?Status::driver_fault:Status::ok;
        }
        return blocked(expected);
    }

    // Owner only. The real gate must currently admit the exact destroy
    // ticket at this time, after gate.complete accepted successful destroy.
    // Local checks also require the successfully taken destroy VALUE and
    // closed mailbox. No task/SDK/producer-detach attestation is generated.
    template<std::size_t MaxPackets>
    [[nodiscard]] Status request_detach(MqttNativeRetirement<MaxPackets>& gate,
                                        MqttRetireWork destroy,
                                        std::uint64_t now) noexcept {
        const auto before=state_.load(std::memory_order_acquire);
        if (before&fault_bit) return Status::driver_fault;
        if ((before&detach_bit) || ((before&stage_mask)!=ready && (before&stage_mask)!=borrowed))
            return blocked(before);
        // Before the detach flag is published the worker cannot clear this
        // pointer. Context owner and worker only read it concurrently.
        if (destroy!=destroy_work() || !context_ || !context_->destroy_taken_ || !context_->closed())
            return fault();
        // This checks the same absolute deadline and exact live gate phase,
        // but does not advance the gate or issue a detachment receipt.
        const auto admission=gate.admit_worker_detach_request(destroy,now);
        if (admission!=Status::ok) {
            quarantine();
            return admission;
        }
        // May race the worker's borrowed->ready transition, but never erase
        // it or another flag. The worker must service the detach separately.
        const auto old=state_.fetch_or(detach_bit,std::memory_order_acq_rel);
        return old&fault_bit?Status::driver_fault:Status::ok;
    }

    // Independent owner observer, not called from worker or vendor callback.
    // The acquire observes the worker's terminal publication after the
    // scoped operation returned and context slot was cleared. A foreign or
    // malformed receipt request fails closed; exactly one value can escape.
    // It is only evidence of logical session-borrow detachment, not that a
    // native task/stack/TCB has been reclaimed or that the SDK producer quit.
    [[nodiscard]] DetachResult observe_detach(MqttRetireWork destroy) noexcept {
        auto expected=state_.load(std::memory_order_acquire);
        if (expected&fault_bit) return DetachResult::failure(Status::driver_fault);
        if ((expected&stage_mask)==receipt_taken) return DetachResult::failure(Status::conflict);
        if (destroy!=destroy_work()) return DetachResult::failure(fault());
        if (expected!=(detached|detach_bit)) return DetachResult::failure(blocked(expected));
        if (context_!=nullptr) return DetachResult::failure(fault());
        if (!state_.compare_exchange_strong(expected,receipt_taken|detach_bit,std::memory_order_acq_rel))
            return DetachResult::failure(blocked(expected));
        return DetachResult::success(MqttWorkerDetachReceipt{destroy,true});
    }

    // Owner only. Close exact attached context BEFORE latching the anchor.
    // With no detach bit the worker cannot clear this pointer; after detach
    // request the mailbox was already checked closed, and never read it here.
    // A rejected attach has no published context and cannot close a foreign
    // one. This excludes new local claims but cannot cancel a claim that won.
    // No receipt can be harvested after quarantine, even if a worker returns.
    void quarantine() noexcept {
        const auto before=state_.load(std::memory_order_acquire);
        const auto stage=before&stage_mask;
        if (!(before&detach_bit) && (stage==ready || stage==borrowed) && context_)
            context_->close();
        state_.fetch_or(fault_bit,std::memory_order_acq_rel);
    }
    [[nodiscard]] bool quarantined() const noexcept {
        return (state_.load(std::memory_order_acquire)&fault_bit)!=0U;
    }

private:
    [[nodiscard]] MqttRetireWork destroy_work() const noexcept {
        return {session_,MqttRetireStep::destroy};
    }
    [[nodiscard]] Status execute_scoped() noexcept {
        // Borrow ends on return; no pointer value is passed back or retained
        // by the worker outside this helper. The actual context owns executor.
        auto* const local=context_;
        if (local) return local->executor_.execute_one();
        // Worker-only impossible-state fault cannot call owner mailbox methods.
        state_.fetch_or(fault_bit,std::memory_order_acq_rel);
        return Status::driver_fault;
    }
    [[nodiscard]] static Status blocked(std::uint32_t word) noexcept {
        if (word&fault_bit) return Status::driver_fault;
        if ((word&stage_mask)==receipt_taken || (word&stage_mask)==detached ||
            (word&stage_mask)==empty) return Status::conflict;
        return Status::busy;
    }
    [[nodiscard]] Status fault() noexcept {
        quarantine();
        return Status::driver_fault;
    }
    const std::uint64_t session_;
    MqttRetirementWorkerSession* context_{}; // owner writes once; worker clears before publication
    std::atomic<std::uint32_t> state_{empty};
};

} // namespace luma::app
