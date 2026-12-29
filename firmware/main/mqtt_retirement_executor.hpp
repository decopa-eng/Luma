#pragma once

#include "mqtt_retirement_mailbox.hpp"
#include <cstdint>

namespace luma::app {

// Trusted immutable binding to one retained native registration/context.
// Functions may block indefinitely. They must translate exact native API
// outcomes, never call this service from the SDK callback, and never perform
// a different operation. The gate alone authorizes each subsequent step.
struct MqttRetirementOperations final {
    using Call=contracts::Status(*)(void*) noexcept;
    std::uint64_t session{};
    void* context{};
    Call stop{};
    Call unregister_handler{};
    Call destroy{};
};

// Single worker-side executor; not a task, scheduler, detach receipt,
// lifetime manager, or deadline authority. One invocation claims AT MOST one
// exact ticket; no implicit chaining or retry. The worker and its immutable
// binding remain retained even after destroy returns, until independently
// proven detached. The owner never calls this from its scheduling loop.
class MqttRetirementExecutor final {
    using Status=contracts::Status;
public:
    MqttRetirementExecutor(MqttRetirementMailbox& mailbox,
                           MqttRetirementOperations operations) noexcept
        :mailbox_(mailbox),operations_(operations) {}
    MqttRetirementExecutor(const MqttRetirementExecutor&)=delete;
    MqttRetirementExecutor& operator=(const MqttRetirementExecutor&)=delete;

    // Worker only; native failures are transported as completion VALUES.
    // Return is the mailbox transport status, not a native status or detach.
    // A claimed ticket winning against close remains an obligation; the
    // gate/owner may still quarantine while the call is blocked.
    [[nodiscard]] Status execute_one() noexcept {
        if (executing_) return Status::busy; // synchronous reentry, not another worker
        auto claimed=mailbox_.claim();
        if (!claimed.ok()) return claimed.status();
        const auto work=*claimed.get();
        executing_=true;
        const auto result=invoke(work);
        executing_=false;
        return mailbox_.complete({work,result});
    }

private:
    [[nodiscard]] Status invoke(MqttRetireWork work) const noexcept {
        if (!work.session || work.session!=operations_.session || !operations_.context ||
            !operations_.stop || !operations_.unregister_handler || !operations_.destroy)
            return Status::driver_fault;
        switch(work.step) {
        case MqttRetireStep::stop: return operations_.stop(operations_.context);
        case MqttRetireStep::unregister_handler: return operations_.unregister_handler(operations_.context);
        case MqttRetireStep::destroy: return operations_.destroy(operations_.context);
        }
        return Status::driver_fault;
    }
    MqttRetirementMailbox& mailbox_;
    const MqttRetirementOperations operations_;
    bool executing_{}; // only one worker may access the executor; never shared diagnostics
};

} // namespace luma::app
