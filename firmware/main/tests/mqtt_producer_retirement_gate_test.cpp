#include "mqtt_native_retirement.hpp"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace {
using namespace luma::app;
using luma::contracts::Status;
using luma::platform::CallbackFence;
using Witness=MqttNativeProducerExitWitness;
using ExitStatus=MqttProducerExitStatus;
using Key=MqttProducerExitRegistration;
using Gate=MqttNativeRetirement<8>;
constexpr std::uint64_t session_id=42;
constexpr std::uintptr_t task_token=0x1000U;
constexpr int slot=1;
unsigned checks=0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr,"check %u line %d: %s\n",checks,__LINE__,#x); std::exit(2); } } while(false)

enum class Binding { valid, bad_task, bad_session, not_committed };
Key establish(Witness& w, Binding mode) {
    auto p=w.prepare_install(session_id,task_token,slot,0);
    CHECK(p.has_value());
    Key key=*p;
    if (mode!=Binding::not_committed) {
        CHECK(w.commit_install(key,task_token,slot,key.context)==ExitStatus::ok);
        auto observed=w.observe_binding(session_id);
        CHECK(observed.status==ExitStatus::ok && observed.registration && *observed.registration==key);
    }
    if (mode==Binding::bad_task) ++key.task;
    if (mode==Binding::bad_session) ++key.session;
    return key;
}
struct Fixture {
    int client{};
    MqttCallbackIdentity identity{&client,session_id};
    MqttCallbackSession<8> session{identity};
    CallbackFence fence{};
    Witness witness{session_id,slot,2};
    Key key;
    Gate gate;
    explicit Fixture(Binding mode=Binding::valid):key(establish(witness,mode)),gate(session,fence,witness,key) {
        CHECK(session.open_local()==Status::ok);
        CHECK(fence.open()==Status::ok);
    }
    void begin() {
        CHECK(gate.begin(identity,100,150)==Status::ok);
        CHECK(session.retired() && fence.drained());
    }
    MqttRetireWork issue(MqttRetireStep desired,std::uint64_t now) {
        auto r=gate.poll(now);
        CHECK(r.ok());
        auto t=*r.get();
        CHECK(t.session==session_id && t.step==desired);
        return t;
    }
    void done(MqttRetireWork t,std::uint64_t now) {
        CHECK(gate.complete({t,Status::ok},now)==Status::ok);
    }
    void ack() {
        CHECK(witness.record_delete_callback(slot,key.context)==ExitStatus::ok);
    }
    void denied() {
        CHECK(!gate.release_ready() && gate.quarantined() && witness.quarantined());
    }
    MqttRetireWork to_callback_phase(bool early=false) {
        begin();
        auto stop=issue(MqttRetireStep::stop,101);
        if (early) ack();
        done(stop,102);
        auto unreg=issue(MqttRetireStep::unregister_handler,103);
        done(unreg,104);
        return unreg;
    }
    void release(MqttRetireWork destroy) {
        done(destroy,107);
        CHECK(gate.admit_worker_detach_request(destroy,108)==Status::ok);
        CHECK(gate.confirm_worker_detach({destroy,true},109)==Status::ok);
        CHECK(gate.release_ready());
    }
};

void normal_and_pending() {
    {
        Fixture f;
        auto unreg=f.to_callback_phase(true);
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,true,105)==Status::ok);
        auto destroy=f.issue(MqttRetireStep::destroy,106);
        f.release(destroy);
        // A contradictory late modeled callback must veto readiness.
        CHECK(f.witness.record_delete_callback(slot,f.key.context)==ExitStatus::quarantined);
        f.denied();
        CHECK(f.gate.poll(110).status()==Status::driver_fault);
    }
    {
        Fixture f;
        auto unreg=f.to_callback_phase();
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,true,105)==Status::busy);
        CHECK(f.gate.poll(105).status()==Status::busy && !f.gate.quarantined());
        f.ack();
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,true,105)==Status::ok);
        f.release(f.issue(MqttRetireStep::destroy,106));
    }
}

void reject_mixed_or_missing_proof() {
    {
        Fixture f; auto unreg=f.to_callback_phase(true);
        CHECK(f.gate.confirm_native_detach({unreg,true,true,true},105)==Status::driver_fault);
        f.denied();
    }
    {
        Fixture f; auto unreg=f.to_callback_phase(true);
        CHECK(f.gate.confirm_native_detach_from_producer({session_id+1,unreg.step},true,true,105)==Status::driver_fault);
        f.denied();
    }
    {
        Fixture f; auto unreg=f.to_callback_phase(true);
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,false,true,105)==Status::driver_fault);
        f.denied();
    }
    {
        Fixture f; auto unreg=f.to_callback_phase(true);
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,false,105)==Status::driver_fault);
        f.denied();
    }
    {
        Fixture f; f.begin(); auto stop=f.issue(MqttRetireStep::stop,101); (void)stop; f.ack();
        CHECK(f.gate.confirm_native_detach_from_producer({session_id,MqttRetireStep::unregister_handler},true,true,102)==Status::driver_fault);
        f.denied();
    }
    {
        Fixture f; auto unreg=f.to_callback_phase(true);
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,true,105)==Status::ok);
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,true,105)==Status::driver_fault);
        f.denied();
    }
    {
        int client{}; MqttCallbackIdentity identity{&client,session_id};
        MqttCallbackSession<8> session{identity}; CallbackFence fence; Gate legacy(session,fence);
        CHECK(session.open_local()==Status::ok && fence.open()==Status::ok);
        CHECK(legacy.begin(identity,100,150)==Status::ok);
        auto stop=legacy.poll(101);CHECK(stop.ok());
        CHECK(legacy.complete({*stop.get(),Status::ok},102)==Status::ok);
        auto unreg=legacy.poll(103);CHECK(unreg.ok());
        CHECK(legacy.complete({*unreg.get(),Status::ok},104)==Status::ok);
        CHECK(legacy.confirm_native_detach_from_producer(*unreg.get(),true,true,105)==Status::driver_fault);
        CHECK(legacy.quarantined() && !legacy.release_ready());
    }
}

void active_witness_fault_revokes_local() {
    // A witness may fault BEFORE begin. A query/operation that observes
    // the sticky fault must not make begin skip local revocation forever.
    for (unsigned operation=0; operation<5; ++operation) {
        Fixture f;
        CHECK(!f.session.retired() && f.fence.healthy());
        f.witness.quarantine();
        CHECK(f.gate.quarantined() && !f.gate.release_ready());
        const MqttRetireWork stop{session_id,MqttRetireStep::stop};
        const MqttRetireWork unreg{session_id,MqttRetireStep::unregister_handler};
        const MqttRetireWork destroy{session_id,MqttRetireStep::destroy};
        Status status=Status::invalid;
        switch (operation) {
            case 0: status=f.gate.poll(99).status(); break;
            case 1: status=f.gate.complete({stop,Status::ok},99); break;
            case 2: status=f.gate.confirm_native_detach_from_producer(unreg,true,true,99); break;
            case 3: status=f.gate.admit_worker_detach_request(destroy,99); break;
            case 4: status=f.gate.confirm_worker_detach({destroy,true},99); break;
            default: std::exit(2);
        }
        CHECK(status==Status::driver_fault);
        f.denied();
        CHECK(f.session.retired() && f.session.local_retired_idle());
        CHECK(!f.fence.healthy() && f.fence.drained());
        bool delivered=false;
        CHECK(f.fence.deliver([&]() noexcept {delivered=true;return Status::ok;})==Status::conflict);
        CHECK(!delivered);
        CHECK(f.gate.begin(f.identity,100,150)==Status::driver_fault);
        CHECK(f.session.retired() && f.fence.drained());
    }
}

void exact_arm_and_fault_propagation() {
    for (auto mode:{Binding::bad_task,Binding::not_committed}) {
        Fixture f(mode); f.begin();
        CHECK(f.gate.poll(101).status()==Status::driver_fault);
        f.denied();
    }
    {
        Fixture f(Binding::bad_session);
        CHECK(f.gate.begin(f.identity,100,150)==Status::driver_fault);
        CHECK(f.session.retired() && f.fence.drained());f.denied();
    }
    {
        Fixture f;
        CHECK(f.fence.deliver([&]() noexcept {
            CHECK(f.gate.begin(f.identity,100,150)==Status::ok);
            CHECK(f.gate.poll(101).status()==Status::busy);
            return Status::ok;
        })==Status::ok);
        auto stop=f.issue(MqttRetireStep::stop,102); f.ack();f.done(stop,103);
    }
    {
        Fixture f; f.begin();
        CHECK(f.witness.record_delete_callback(slot,f.key.context)==ExitStatus::quarantined);
        CHECK(f.gate.poll(101).status()==Status::driver_fault);f.denied();
    }
    {
        Fixture f; f.begin(); auto stop=f.issue(MqttRetireStep::stop,101);
        CHECK(f.gate.complete({stop,Status::driver_fault},102)==Status::driver_fault);f.denied();
        CHECK(f.witness.record_delete_callback(slot,f.key.context)==ExitStatus::quarantined);
    }
    {
        Fixture f; auto unreg=f.to_callback_phase();
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,true,149)==Status::busy);
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,true,150)==Status::timeout);
        f.denied();
        CHECK(f.witness.record_delete_callback(slot,f.key.context)==ExitStatus::quarantined);
    }
    {
        Fixture f; auto unreg=f.to_callback_phase(true);
        CHECK(f.gate.confirm_native_detach_from_producer(unreg,true,true,105)==Status::ok);
        CHECK(f.witness.record_delete_callback(slot,f.key.context)==ExitStatus::quarantined);
        CHECK(f.gate.poll(106).status()==Status::driver_fault);f.denied();
    }
}
}
int main() {
    normal_and_pending();
    reject_mixed_or_missing_proof();
    exact_arm_and_fault_propagation();
    active_witness_fault_revokes_local();
    std::printf("%u typed producer retirement gate checks; portable only; SDK NOT RUN\n",checks);
}

