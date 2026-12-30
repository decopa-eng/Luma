#pragma once

#include <atomic>
#include <cstdint>
#include <optional>

namespace luma::app {

// Value identity only. Task and callback context are opaque scalar tokens:
// neither is permission to dereference a native object. The session must be
// unique, and the callback context address must never be reused in this boot.
struct MqttProducerExitRegistration final {
    std::uint64_t session{};
    std::uintptr_t task{};
    int slot{};
    std::uintptr_t context{};
    [[nodiscard]] bool operator==(const MqttProducerExitRegistration&) const noexcept = default;
};

// This is only a portable record of the modeled native deletion callback.
// Its real meaning depends on an independently qualified native adapter.
struct MqttProducerExitReceipt final {
    MqttProducerExitRegistration registration{};
};

enum class MqttProducerExitStatus : std::uint8_t {
    ok, pending, consumed, quarantined
};

struct MqttProducerExitObservation final {
    MqttProducerExitStatus status{MqttProducerExitStatus::quarantined};
    std::optional<MqttProducerExitReceipt> receipt{};
};

struct MqttProducerBindingObservation final {
    MqttProducerExitStatus status{MqttProducerExitStatus::quarantined};
    std::optional<MqttProducerExitRegistration> registration{};
};

// Permanently retained, non-reused, one-shot scalar witness. Its storage
// must outlive EVERY possible native callback, including late and rejected
// callbacks; it cannot be session-owned storage or a recyclable slot.
// No MQTT client, callback graph, worker, task control, scheduler, SDK calls,
// wait, cancellation, or resource release. Owner operations are serialized;
// prepare/commit run on the independently identified producer itself; only
// the qualified kernel deletion callback calls record_delete_callback().
// Numeric slot bounds and pointer readback do not prove slot ownership.
class MqttNativeProducerExitWitness final {
    using Registration = MqttProducerExitRegistration;
    using Status = MqttProducerExitStatus;
    static constexpr std::uint32_t empty=0U, preparing=1U, prepared=2U,
        bound=3U, binding_taken=4U, armed=5U, acknowledged=6U, taken=7U,
        fault_bit=8U;
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
public:
    // slot_count is the actual qualified SDK configuration, never a guess.
    // Caller must independently establish positive reservation/exclusivity,
    // including the deletion callback function slot (not publicly readable).
    explicit MqttNativeProducerExitWitness(std::uint64_t session, int slot,
                                           int slot_count) noexcept
        :session_(session),slot_(slot),
         state_(session!=0U && slot_count>=2 && slot>=1 && slot<slot_count
                   ?empty:fault_bit) {}

    MqttNativeProducerExitWitness(const MqttNativeProducerExitWitness&)=delete;
    MqttNativeProducerExitWitness& operator=(const MqttNativeProducerExitWitness&)=delete;

    // Native adapter only, on the positively identified actual producer task,
    // BEFORE installation. The previous pointer MUST be null; that check is
    // only a defensive collision check, NOT proof of absence of a prior
    // deletion callback function. A different entry path is not evidence.
    [[nodiscard]] std::optional<Registration> prepare_install(
        std::uint64_t session, std::uintptr_t actual_task, int index,
        std::uintptr_t previous_pointer_value) noexcept {
        auto expected=empty;
        if (session!=session_ || actual_task==0U || index!=slot_ ||
            previous_pointer_value!=0U || !transition(expected,preparing)) {
            quarantine();
            return std::nullopt;
        }
        registration_={session,actual_task,index,context_value()};
        // Publish the immutable complete identity before it can be read.
        expected=preparing;
        if (!transition(expected,prepared)) {
            quarantine();
            return std::nullopt;
        }
        return registration_;
    }

    // Native adapter only, on the same actual producer task AFTER the exact
    // qualified void setter returned and pointer-only readback completed.
    // The adapter, source and configuration MUST establish the actual exact
    // deletion callback function; the public getter cannot inspect it.
    [[nodiscard]] Status commit_install(Registration installed,
                                        std::uintptr_t actual_task,
                                        int actual_setter_index,
                                        std::uintptr_t pointer_readback) noexcept {
        auto expected=state_.load(std::memory_order_acquire);
        if (expected!=prepared || installed!=registration_ ||
            actual_task!=registration_.task || actual_setter_index!=registration_.slot ||
            pointer_readback!=registration_.context || !transition(expected,bound))
            return fail();
        return Status::ok;
    }

    // Independent owner only. Acquire the one-shot exact identity emitted by
    // the trusted producer after installation. This is not a synchronized
    // read of an SDK object, nor does merely observing startup prove exit.
    [[nodiscard]] MqttProducerBindingObservation observe_binding(std::uint64_t session) noexcept {
        auto expected=state_.load(std::memory_order_acquire);
        if (expected&fault_bit) return {Status::quarantined,{}};
        if (session!=session_) return {fail(),{}};
        if (expected==empty || expected==preparing || expected==prepared)
            return {Status::pending,{}};
        if (expected==binding_taken || expected==armed || expected==acknowledged || expected==taken)
            return {Status::consumed,{}};
        if (expected!=bound || !transition(expected,binding_taken)) return {fail(),{}};
        return {Status::ok,registration_};
    }

    // Independent owner only. PRECONDITION: the external retirement gate
    // has actually admitted the exact stop ticket; this scalar model checks
    // identity and ordering only and cannot authenticate that gate decision.
    // Arm on the exact admitted stop ticket, BEFORE
    // the native stop call can execute. An exact acknowledgement may precede
    // the worker's stop return. An unexpected native deletion before arm is
    // ambiguous and permanently quarantined, not a synthetic receipt.
    [[nodiscard]] Status arm_for_stop(Registration installed,
                                     std::uint64_t stop_session) noexcept {
        auto expected=state_.load(std::memory_order_acquire);
        if (expected!=binding_taken || installed!=registration_ || stop_session!=session_ ||
            !transition(expected,armed)) return fail();
        return Status::ok;
    }

    // Qualified kernel deletion callback only, using the index and value it
    // ACTUALLY receives. In ESP-IDF this runs in cleanup context, not in the
    // deleted task: never query current-task identity here. Permanent unique
    // context and the qualified binding tie these parameters to that task.
    // No blocking, allocation, graph access, logging or SDK call here.
    [[nodiscard]] Status record_delete_callback(int actual_index,
                                                 std::uintptr_t actual_value) noexcept {
        auto expected=state_.load(std::memory_order_acquire);
        if (expected!=armed || actual_index!=registration_.slot ||
            actual_value!=registration_.context || !transition(expected,acknowledged))
            return fail();
        return Status::ok;
    }

    // Independent owner only after arming. This final one-shot observation
    // does NOT establish native stop success, callback/API exclusion, or
    // TCB/stack/heap reclamation. The independent retirement gate must also
    // require all its existing successful operations/exclusions/deadline.
    [[nodiscard]] MqttProducerExitObservation observe(Registration installed) noexcept {
        auto expected=state_.load(std::memory_order_acquire);
        if (expected&fault_bit) return {Status::quarantined,{}};
        if ((expected!=armed && expected!=acknowledged && expected!=taken) ||
            installed!=registration_) return {fail(),{}};
        if (expected==armed) return {Status::pending,{}};
        if (expected==taken) return {Status::consumed,{}};
        if (!transition(expected,taken)) return {fail(),{}};
        return {Status::ok,MqttProducerExitReceipt{registration_}};
    }

    // At deadline, failed native operation, unknown start or any ambiguity.
    // All future observations fail; even late exact callbacks cannot reopen
    // the witness. No receipt already consumed can be retroactively revoked:
    // native gate must check quarantine at admission and own its deadline.
    void quarantine() noexcept {
        state_.fetch_or(fault_bit,std::memory_order_acq_rel);
    }

    [[nodiscard]] bool quarantined() const noexcept {
        return (state_.load(std::memory_order_acquire)&fault_bit)!=0U;
    }

private:
    [[nodiscard]] std::uintptr_t context_value() const noexcept {
        return reinterpret_cast<std::uintptr_t>(this);
    }
    [[nodiscard]] bool transition(std::uint32_t& expected, std::uint32_t desired) noexcept {
        return state_.compare_exchange_strong(expected,desired,std::memory_order_acq_rel,
                                              std::memory_order_acquire);
    }
    [[nodiscard]] Status fail() noexcept {
        quarantine();
        return Status::quarantined;
    }

    const std::uint64_t session_;
    const int slot_;
    Registration registration_{}; // One write before release publication; never reset.
    std::atomic<std::uint32_t> state_;
};

} // namespace luma::app
