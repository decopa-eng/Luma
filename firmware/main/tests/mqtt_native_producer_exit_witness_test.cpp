#include "mqtt_native_producer_exit_witness.hpp"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <type_traits>

namespace {
using namespace luma::app;
using Witness=MqttNativeProducerExitWitness;
using Key=MqttProducerExitRegistration;
using Status=MqttProducerExitStatus;

#define CHECK(x) do { if (!(x)) { std::cerr << "witness check: " << __FILE__ << ':' << __LINE__ << ": " #x "\n"; std::exit(2); } } while (false)

static_assert(!std::is_copy_constructible_v<Witness>);
static_assert(!std::is_move_constructible_v<Witness>);
static_assert(std::is_trivially_copyable_v<Key>);
static_assert(std::is_trivially_copyable_v<MqttProducerExitReceipt>);

constexpr auto session=101ULL;
constexpr std::uintptr_t task=0x2000U;
constexpr int slot=1;

// Host tests use local scope solely because no native callbacks or SDK
// references exist. The qualified native adapter must use permanent storage.
Key prepare(Witness& w, std::uint64_t s=session, std::uintptr_t t=task) {
    auto key=w.prepare_install(s,t,slot,0U);
    CHECK(key.has_value());
    CHECK(key->session==s && key->task==t && key->slot==slot);
    CHECK(key->context==reinterpret_cast<std::uintptr_t>(&w));
    return *key;
}

Key bind(Witness& w, std::uint64_t s=session, std::uintptr_t t=task) {
    const auto before=w.observe_binding(s);
    CHECK(before.status==Status::pending && !before.registration);
    auto key=prepare(w,s,t);
    const auto during=w.observe_binding(s);
    CHECK(during.status==Status::pending && !during.registration);
    CHECK(w.commit_install(key,t,slot,key.context)==Status::ok);
    const auto committed=w.observe_binding(s);
    CHECK(committed.status==Status::ok && committed.registration && *committed.registration==key);
    const auto again=w.observe_binding(s);
    CHECK(again.status==Status::consumed && !again.registration);
    return *committed.registration;
}

Key arm(Witness& w, std::uint64_t s=session, std::uintptr_t t=task) {
    auto key=bind(w,s,t);
    CHECK(w.arm_for_stop(key,s)==Status::ok);
    return key;
}

void denied(Witness& w, Key key) {
    CHECK(w.quarantined());
    const auto obs=w.observe(key);
    CHECK(obs.status==Status::quarantined && !obs.receipt);
    const auto binding=w.observe_binding(key.session);
    CHECK(binding.status==Status::quarantined && !binding.registration);
    CHECK(w.record_delete_callback(key.slot,key.context)==Status::quarantined);
    CHECK(!w.prepare_install(key.session,key.task,key.slot,0U));
}

void valid_early_ack() {
    Witness w(session,slot,2);
    auto key=arm(w);
    auto obs=w.observe(key);
    CHECK(obs.status==Status::pending && !obs.receipt);

    // Deterministic host schedule: worker could already have observed
    // STOPPED_BIT, while vendor xEventGroupSetBits has not returned yet.
    // No producer witness should exist at that boundary.
    obs=w.observe(key);
    CHECK(obs.status==Status::pending && !obs.receipt);

    // Later independently invoked kernel cleanup callback; stop worker need
    // not have returned yet. Only the modeled producer receipt is retained.
    CHECK(w.record_delete_callback(slot,key.context)==Status::ok);
    obs=w.observe(key);
    CHECK(obs.status==Status::ok && obs.receipt && obs.receipt->registration==key);
    CHECK(!w.quarantined());
    obs=w.observe(key);
    CHECK(obs.status==Status::consumed && !obs.receipt);

    // A duplicate native invocation is ambiguous even after observation.
    CHECK(w.record_delete_callback(slot,key.context)==Status::quarantined);
    denied(w,key);
}

void invalid_configuration_and_bind() {
    for (const int slots: {0,1}) {
        Witness bad(session,slot,slots);
        CHECK(bad.quarantined());
        CHECK(!bad.prepare_install(session,task,slot,0U));
    }
    for (const int index: {-1,0,2,3}) {
        Witness bad(session,index,2);
        CHECK(bad.quarantined());
    }
    Witness zero(0,slot,2);
    CHECK(zero.quarantined());

    Witness stale(session,slot,2);
    CHECK(!stale.prepare_install(session+1,task,slot,0U));
    denied(stale,{session,task,slot,reinterpret_cast<std::uintptr_t>(&stale)});
    Witness no_task(session,slot,2);
    CHECK(!no_task.prepare_install(session,0U,slot,0U));
    CHECK(no_task.quarantined());
    Witness no_slot(session,slot,2);
    CHECK(!no_slot.prepare_install(session,task,slot+1,0U));
    CHECK(no_slot.quarantined());
    Witness occupied(session,slot,2);
    CHECK(!occupied.prepare_install(session,task,slot,0x1234U));
    CHECK(occupied.quarantined());
    Witness duplicate_prepare(session,slot,2);
    auto dp=prepare(duplicate_prepare);
    CHECK(!duplicate_prepare.prepare_install(session,task,slot,0U));
    denied(duplicate_prepare,dp);

    for (int i=0;i<7;++i) {
        Witness bad(session,slot,2);
        auto key=prepare(bad);
        auto installed=key;
        auto actual_task=task;
        auto setter_slot=slot;
        auto readback=key.context;
        switch (i) {
        case 0: ++installed.session; break;
        case 1: ++installed.task; break;
        case 2: ++installed.slot; break;
        case 3: ++installed.context; break;
        case 4: ++actual_task; break;
        case 5: ++setter_slot; break;
        case 6: readback=0U; break;
        }
        CHECK(bad.commit_install(installed,actual_task,setter_slot,readback)==Status::quarantined);
        denied(bad,key);
    }
    Witness duplicate_commit(session,slot,2);
    auto dc=bind(duplicate_commit);
    CHECK(duplicate_commit.commit_install(dc,task,slot,dc.context)==Status::quarantined);
    denied(duplicate_commit,dc);
    Witness no_prepare(session,slot,2);
    auto np=Key{session,task,slot,reinterpret_cast<std::uintptr_t>(&no_prepare)};
    CHECK(no_prepare.commit_install(np,task,slot,np.context)==Status::quarantined);
    denied(no_prepare,np);
    Witness not_transferred(session,slot,2);
    auto nt=prepare(not_transferred);
    CHECK(not_transferred.commit_install(nt,task,slot,nt.context)==Status::ok);
    CHECK(not_transferred.arm_for_stop(nt,session)==Status::quarantined);
    denied(not_transferred,nt);
    Witness wrong_session(session,slot,2);
    auto ws=prepare(wrong_session);
    CHECK(wrong_session.commit_install(ws,task,slot,ws.context)==Status::ok);
    CHECK(wrong_session.observe_binding(session+1).status==Status::quarantined);
    denied(wrong_session,ws);
}

void no_reuse_and_foreign_registration() {
    // Distinct anchors remain live simultaneously. Even a reused task number
    // and same slot do not allow a stale registration from another session.
    Witness old(session,slot,2), newer(session+1,slot,2);
    auto previous=arm(old);
    auto current=bind(newer,session+1);
    CHECK(previous.context!=current.context && previous.task==current.task);
    CHECK(newer.arm_for_stop(previous,session+1)==Status::quarantined);
    denied(newer,current);
    CHECK(old.record_delete_callback(slot,previous.context)==Status::ok);
    CHECK(old.observe(previous).status==Status::ok);
    CHECK(!old.prepare_install(session+1,task,slot,0U));
    denied(old,previous);

    Witness wrong_commit(session,slot,2), foreign(session+1,slot,2);
    auto wc=prepare(wrong_commit), fc=prepare(foreign,session+1);
    CHECK(wrong_commit.commit_install(fc,task,slot,wc.context)==Status::quarantined);
    denied(wrong_commit,wc);
    Witness bad_ticket(session,slot,2);
    auto bt=bind(bad_ticket);
    CHECK(bad_ticket.arm_for_stop(bt,session+1)==Status::quarantined);
    denied(bad_ticket,bt);
    Witness duplicate_arm(session,slot,2);
    auto da=arm(duplicate_arm);
    CHECK(duplicate_arm.arm_for_stop(da,session)==Status::quarantined);
    denied(duplicate_arm,da);
}

void no_premature_or_foreign_callback() {
    Witness empty(session,slot,2);
    auto ek=Key{session,task,slot,reinterpret_cast<std::uintptr_t>(&empty)};
    CHECK(empty.record_delete_callback(slot,ek.context)==Status::quarantined);
    denied(empty,ek);

    Witness prepared(session,slot,2);
    auto pk=prepare(prepared);
    CHECK(prepared.record_delete_callback(slot,pk.context)==Status::quarantined);
    CHECK(prepared.commit_install(pk,task,slot,pk.context)==Status::quarantined);
    denied(prepared,pk);

    Witness bound(session,slot,2);
    auto bk=bind(bound);
    CHECK(bound.record_delete_callback(slot,bk.context)==Status::quarantined);
    CHECK(bound.arm_for_stop(bk,session)==Status::quarantined);
    denied(bound,bk);

    Witness wrong_index(session,slot,2);
    auto wi=arm(wrong_index);
    CHECK(wrong_index.record_delete_callback(slot+1,wi.context)==Status::quarantined);
    denied(wrong_index,wi);
    Witness wrong_value(session,slot,2), other(session+1,slot,2);
    auto wv=arm(wrong_value), ot=arm(other,session+1);
    CHECK(wrong_value.record_delete_callback(slot,ot.context)==Status::quarantined);
    denied(wrong_value,wv);
    // This test checks a wrong actual value supplied to one known anchor;
    // it does not simulate a corrupted native pointer dispatching to another.
    CHECK(other.observe(ot).status==Status::pending);
    Witness duplicate(session,slot,2);
    auto dk=arm(duplicate);
    CHECK(duplicate.record_delete_callback(slot,dk.context)==Status::ok);
    CHECK(duplicate.record_delete_callback(slot,dk.context)==Status::quarantined);
    denied(duplicate,dk);

    Witness wrong_observer(session,slot,2);
    auto wo=arm(wrong_observer);
    CHECK(wrong_observer.record_delete_callback(slot,wo.context)==Status::ok);
    auto bad=wo; ++bad.task;
    auto obs=wrong_observer.observe(bad);
    CHECK(obs.status==Status::quarantined && !obs.receipt);
    denied(wrong_observer,wo);
    Witness observe_before_arm(session,slot,2);
    auto oba=bind(observe_before_arm);
    auto first=observe_before_arm.observe(oba);
    CHECK(first.status==Status::quarantined && !first.receipt);
    denied(observe_before_arm,oba);
}

void deadline_and_stop_failure() {
    Witness timeout(session,slot,2);
    auto tk=arm(timeout);
    CHECK(timeout.observe(tk).status==Status::pending);
    timeout.quarantine(); // caller enforces independent absolute deadline
    denied(timeout,tk); // exact late callback cannot resurrect witness

    Witness stop_failure(session,slot,2);
    auto fk=arm(stop_failure);
    CHECK(stop_failure.record_delete_callback(slot,fk.context)==Status::ok);
    // A kernel callback may arrive before worker stop returns failure.
    stop_failure.quarantine();
    denied(stop_failure,fk);

    Witness unknown_start(session,slot,2);
    unknown_start.quarantine();
    auto uk=Key{session,task,slot,reinterpret_cast<std::uintptr_t>(&unknown_start)};
    denied(unknown_start,uk);
}

void cross_thread_publication_and_quarantine() {
    Witness w(session,slot,2);
    // Producer cannot exit its thread until owner has consumed its committed
    // binding; no producer->owner join or rendezvous publishes the identity.
    std::atomic<bool> binding_seen{false};
    std::thread producer([&] {
        auto prepared=prepare(w);
        CHECK(w.commit_install(prepared,task,slot,prepared.context)==Status::ok);
        while (!binding_seen.load(std::memory_order_acquire)) std::this_thread::yield();
    });
    MqttProducerBindingObservation binding;
    do {
        binding=w.observe_binding(session);
        if (binding.status==Status::pending) std::this_thread::yield();
    } while (binding.status==Status::pending);
    CHECK(binding.status==Status::ok && binding.registration);
    auto key=*binding.registration;
    CHECK(key.session==session && key.task==task && key.slot==slot &&
          key.context==reinterpret_cast<std::uintptr_t>(&w));
    binding_seen.store(true,std::memory_order_release);
    producer.join();
    CHECK(w.arm_for_stop(key,session)==Status::ok);

    // Cleanup likewise cannot exit until the owner has acquired its receipt.
    // The rendezvous only runs owner->cleanup, AFTER witness observation.
    std::atomic<bool> exit_seen{false};
    std::thread cleanup([&] {
        CHECK(w.record_delete_callback(slot,key.context)==Status::ok);
        while (!exit_seen.load(std::memory_order_acquire)) std::this_thread::yield();
    });
    MqttProducerExitObservation obs;
    do {
        obs=w.observe(key);
        if (obs.status==Status::pending) std::this_thread::yield();
    } while (obs.status==Status::pending);
    CHECK(obs.status==Status::ok && obs.receipt && obs.receipt->registration==key);
    exit_seen.store(true,std::memory_order_release);
    cleanup.join();

    // Either publication or quarantine may win its CAS first. After both
    // complete, no receipt may be harvested. No timing assumptions.
    Witness r(session+1,slot,2);
    auto rk=arm(r,session+1);
    std::atomic<bool> go{false};
    std::thread late([&] {
        while (!go.load(std::memory_order_acquire)) std::this_thread::yield();
        auto result=r.record_delete_callback(slot,rk.context);
        CHECK(result==Status::ok || result==Status::quarantined);
    });
    go.store(true,std::memory_order_release);
    r.quarantine();
    late.join();
    denied(r,rk);
}
} // namespace

int main() {
    valid_early_ack();
    invalid_configuration_and_bind();
    no_reuse_and_foreign_registration();
    no_premature_or_foreign_callback();
    deadline_and_stop_failure();
    cross_thread_publication_and_quarantine();
    std::cout << "MQTT portable producer-exit witness tests passed\n";
}
