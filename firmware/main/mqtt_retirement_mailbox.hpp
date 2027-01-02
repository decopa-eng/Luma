#pragma once

#include "mqtt_native_retirement.hpp"
#include "luma/contracts/result.hpp"
#include <atomic>
#include <cstdint>
#include <utility>

namespace luma::app {

// Single owner/single worker one-slot value handoff. No SDK calls, pointers,
// tasks, clocks, mutex, spin, or allocation. One owner serializes offer/take/
// close; one worker serializes claim/complete. Actual worker scheduling,
// registration context native ownership and lifetime detachment remain external.
// Closing atomically excludes an unclaimed ticket, but cannot cancel a claim
// that won the race. Context/charge must remain retained until independent
// worker/native detach proof (mailbox state alone is never that proof).
class MqttRetirementMailbox final {
    using Status=contracts::Status;
    using WorkResult=contracts::Result<MqttRetireWork>;
    using CompletionResult=contracts::Result<MqttRetireCompletion>;
    static constexpr std::uint32_t stage_mask=7U;
    static constexpr std::uint32_t idle=0U, writing=1U, offered=2U, claimed=3U,
                                   completed=4U, reading=5U;
    static constexpr std::uint32_t closed_bit=8U, fault_bit=16U;
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
public:
    explicit MqttRetirementMailbox(std::uint64_t session) noexcept:session_(session) {}
    MqttRetirementMailbox(const MqttRetirementMailbox&)=delete;
    MqttRetirementMailbox& operator=(const MqttRetirementMailbox&)=delete;

    // Owner only. Gate must independently authorize this exact next step.
    [[nodiscard]] Status offer(MqttRetireWork work) noexcept {
        auto expected=idle;
        if (!state_.compare_exchange_strong(expected,writing,std::memory_order_acq_rel))
            return blocked(expected);
        if (!session_ || work.session!=session_ || next_>3U ||
            static_cast<unsigned>(work.step)!=next_) {
            poison();
            return Status::driver_fault;
        }
        work_=work;
        ++next_;
        // Preserve concurrent poison/closed flags; never publish over them.
        const auto old=state_.fetch_xor(writing^offered,std::memory_order_release);
        return flags(old)?blocked(old):Status::ok;
    }

    // Worker only. Exact compare/exchange is the offer-vs-close linearization
    // point. A successful claim creates an external worker obligation even
    // if the owner closes before the worker enters the actual SDK operation.
    [[nodiscard]] WorkResult claim() noexcept {
        auto expected=offered;
        if (!state_.compare_exchange_strong(expected,claimed,std::memory_order_acq_rel))
            return WorkResult::failure(blocked(expected));
        auto copy=work_;
        return WorkResult::success(std::move(copy));
    }

    // Worker only, after the native call returns. A late exact completion may
    // be recorded behind closed flag, but never reopen admission or be taken
    // as release authorization. Native status is a value, not transport status.
    [[nodiscard]] Status complete(MqttRetireCompletion result) noexcept {
        const auto state=state_.load(std::memory_order_acquire);
        if ((state&stage_mask)!=claimed || result.work!=work_) {
            poison();
            return Status::driver_fault;
        }
        completion_=result;
        const auto old=state_.fetch_xor(claimed^completed,std::memory_order_release);
        return flags(old)?blocked(old):Status::ok;
    }

    // Owner only. Copies the exact worker receipt before making slot reusable.
    // A transported failed native result is still a valid value for the gate
    // to quarantine; no subsequent ticket is admitted after failure/destroy.
    [[nodiscard]] CompletionResult take() noexcept {
        auto expected=completed;
        if (!state_.compare_exchange_strong(expected,reading,std::memory_order_acq_rel))
            return CompletionResult::failure(blocked(expected));
        auto copy=completion_;
        const auto old=state_.fetch_xor(reading^idle,std::memory_order_release);
        if (flags(old)) return CompletionResult::failure(blocked(old));
        if (copy.status!=Status::ok || copy.work.step==MqttRetireStep::destroy) close();
        return CompletionResult::success(std::move(copy));
    }

    // Owner only. No wait or cancellation. Atomic OR cannot be lost by peer
    // transitions. Diagnostics do not prove external worker or native detach.
    void close() noexcept {state_.fetch_or(closed_bit,std::memory_order_acq_rel);}
    [[nodiscard]] bool closed() const noexcept {return flags(state_.load(std::memory_order_acquire));}
    [[nodiscard]] bool poisoned() const noexcept {return (state_.load(std::memory_order_acquire)&fault_bit)!=0;}
    [[nodiscard]] bool worker_claimed() const noexcept {
        return (state_.load(std::memory_order_acquire)&stage_mask)==claimed;
    }
    [[nodiscard]] bool completion_resident() const noexcept {
        return (state_.load(std::memory_order_acquire)&stage_mask)==completed;
    }

private:
    [[nodiscard]] static bool flags(std::uint32_t word) noexcept {return (word&(closed_bit|fault_bit))!=0;}
    [[nodiscard]] static Status blocked(std::uint32_t word) noexcept {
        if (word&fault_bit) return Status::driver_fault;
        return (word&closed_bit)?Status::conflict:Status::busy;
    }
    void poison() noexcept {state_.fetch_or(closed_bit|fault_bit,std::memory_order_acq_rel);}
    const std::uint64_t session_;
    MqttRetireWork work_{};
    MqttRetireCompletion completion_{};
    unsigned next_{1U}; // owner only; 1..3, then permanently closed
    std::atomic<std::uint32_t> state_{idle};
};

} // namespace luma::app
