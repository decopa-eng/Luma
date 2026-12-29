#include "mqtt_retirement_mailbox.hpp"
#include <atomic>
#include <barrier>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <semaphore>
#include <thread>
#include <type_traits>

namespace {
using namespace luma::app;
using luma::contracts::Status;
using luma::platform::CallbackFence;
static_assert(!std::is_copy_constructible_v<MqttRetirementMailbox> && !std::is_move_constructible_v<MqttRetirementMailbox>);
std::atomic<unsigned> checks{0};
void expect(bool ok,const char* label,int line) noexcept {
    const auto number=checks.fetch_add(1,std::memory_order_relaxed)+1U;
    if(!ok){std::fprintf(stderr,"check %u line %d: %s\n",number,line,label);std::exit(2);}
}
#define CHECK(expression) expect((expression),#expression,__LINE__)

MqttRetireWork ticket(std::uint64_t session,MqttRetireStep step=MqttRetireStep::stop) noexcept {
    return {session,step};
}

void direct_controls() noexcept {
    {
        MqttRetirementMailbox m(1);
        CHECK(m.claim().status()==Status::busy && m.take().status()==Status::busy);
        CHECK(m.offer(ticket(1))==Status::ok);
        CHECK(m.offer(ticket(1))==Status::busy && m.take().status()==Status::busy);
        auto claimed=m.claim();
        CHECK(claimed.ok() && *claimed.get()==ticket(1));
        CHECK(m.worker_claimed() && m.claim().status()==Status::busy && m.take().status()==Status::busy);
        CHECK(m.complete({ticket(1),Status::ok})==Status::ok);
        CHECK(!m.worker_claimed() && m.completion_resident());
        CHECK(m.offer(ticket(1,MqttRetireStep::unregister_handler))==Status::busy);
        auto returned=m.take();
        CHECK(returned.ok() && returned.get()->work==ticket(1) && returned.get()->status==Status::ok);
        CHECK(!m.completion_resident() && m.take().status()==Status::busy);
        CHECK(m.offer(ticket(1))==Status::driver_fault && m.poisoned() && m.closed());
        CHECK(m.claim().status()==Status::driver_fault);
    }
    {
        MqttRetirementMailbox m(2);
        CHECK(m.offer(ticket(3))==Status::driver_fault && m.closed());
        CHECK(m.claim().status()==Status::driver_fault);
    }
    {
        MqttRetirementMailbox m(0);
        CHECK(m.offer(ticket(0))==Status::driver_fault && m.poisoned());
    }
    {
        MqttRetirementMailbox m(4);
        CHECK(m.offer(ticket(4,MqttRetireStep::destroy))==Status::driver_fault);
        CHECK(m.poisoned() && m.claim().status()==Status::driver_fault);
    }
    {
        MqttRetirementMailbox m(5);
        CHECK(m.offer(ticket(5))==Status::ok);
        m.close();
        CHECK(m.claim().status()==Status::conflict);
        CHECK(!m.worker_claimed() && !m.completion_resident() && m.closed() && !m.poisoned());
        CHECK(m.offer(ticket(5,MqttRetireStep::unregister_handler))==Status::conflict);
    }
    {
        MqttRetirementMailbox m(6);
        CHECK(m.offer(ticket(6))==Status::ok && m.claim().ok());
        m.close();
        CHECK(m.closed() && m.worker_claimed());
        CHECK(m.complete({ticket(6),Status::ok})==Status::conflict);
        CHECK(m.closed() && !m.worker_claimed() && m.completion_resident());
        CHECK(m.take().status()==Status::conflict && m.completion_resident());
        CHECK(m.offer(ticket(6,MqttRetireStep::unregister_handler))==Status::conflict);
    }
    {
        MqttRetirementMailbox m(7);
        CHECK(m.offer(ticket(7))==Status::ok && m.claim().ok());
        CHECK(m.complete({ticket(8),Status::ok})==Status::driver_fault);
        CHECK(m.poisoned() && m.worker_claimed() && m.take().status()==Status::driver_fault);
    }
    {
        MqttRetirementMailbox m(8);
        CHECK(m.offer(ticket(8))==Status::ok && m.claim().ok());
        CHECK(m.complete({ticket(8),Status::driver_fault})==Status::ok);
        auto result=m.take();
        CHECK(result.ok() && result.get()->status==Status::driver_fault && m.closed());
        CHECK(m.offer(ticket(8,MqttRetireStep::unregister_handler))==Status::conflict);
    }
    {
        MqttRetirementMailbox m(9);
        CHECK(m.complete({ticket(9),Status::ok})==Status::driver_fault);
        CHECK(m.closed() && m.poisoned() && m.offer(ticket(9))==Status::driver_fault);
    }
    {
        MqttRetirementMailbox m(10);
        CHECK(m.offer(ticket(10))==Status::ok && m.claim().ok());
        CHECK(m.complete({ticket(10),Status::ok})==Status::ok);
        CHECK(m.complete({ticket(10),Status::ok})==Status::driver_fault);
        CHECK(m.closed() && m.poisoned() && m.take().status()==Status::driver_fault);
    }
}

// Actual cross-thread host handoff and actual first-party local retirement
// gate, synthetic native completion and callback detach evidence. std::thread
// join proves only this host worker returned, not native SDK detachment.
void successful_worker(std::uint64_t epoch) {
    int client{};
    MqttCallbackIdentity identity{&client,epoch};
    MqttCallbackSession<8> session(identity);
    CallbackFence fence;
    MqttNativeRetirement<8> gate(session,fence);
    MqttRetirementMailbox mailbox(epoch);
    CHECK(session.open_local()==Status::ok && fence.open()==Status::ok);
    CHECK(gate.begin(identity,100,150)==Status::ok);
    std::binary_semaphore work_ready(0),completion_ready(0);
    std::thread worker([&]() noexcept {
        for(unsigned i=1;i<=3;++i) {
            work_ready.acquire();
            auto claim=mailbox.claim();
            CHECK(claim.ok() && claim.get()->session==epoch &&
                  static_cast<unsigned>(claim.get()->step)==i);
            CHECK(mailbox.complete({*claim.get(),Status::ok})==Status::ok);
            completion_ready.release();
        }
    });
    std::uint64_t now=101;
    MqttRetireWork destroy{};
    for(unsigned i=1;i<=3;++i) {
        auto work=gate.poll(now++);
        CHECK(work.ok() && static_cast<unsigned>(work.get()->step)==i);
        CHECK(mailbox.offer(*work.get())==Status::ok);
        CHECK(gate.poll(now++).status()==Status::busy);
        work_ready.release();
        completion_ready.acquire();
        auto completion=mailbox.take();
        CHECK(completion.ok() && completion.get()->work==*work.get() && completion.get()->status==Status::ok);
        CHECK(gate.complete(*completion.get(),now++)==Status::ok && !gate.release_ready());
        if(i==2) {
            CHECK(gate.poll(now++).status()==Status::busy);
            CHECK(gate.confirm_native_detach({*work.get(),true,true,true},now++)==Status::ok);
        }
        if(i==3) destroy=*work.get();
    }
    CHECK(mailbox.closed() && !gate.release_ready());
    worker.join();
    CHECK(gate.confirm_worker_detach({destroy,true},now)==Status::ok && gate.release_ready());
    CHECK(mailbox.offer(ticket(epoch))==Status::conflict && !mailbox.poisoned());
}

// Race a real close against worker claim. Claim or close linearizes first;
// either outcome is safe, and close always precedes any late completion.
bool close_race(std::uint64_t epoch) {
    MqttRetirementMailbox mailbox(epoch);
    CHECK(mailbox.offer(ticket(epoch))==Status::ok);
    std::barrier rendezvous(2);
    std::binary_semaphore allow_return(0);
    bool won=false; // worker writes, read only after join
    std::thread worker([&]() noexcept {
        rendezvous.arrive_and_wait();
        auto claim=mailbox.claim();
        won=claim.ok();
        if(won) CHECK(*claim.get()==ticket(epoch));
        else CHECK(claim.status()==Status::conflict);
        allow_return.acquire();
        if(won) CHECK(mailbox.complete({*claim.get(),Status::ok})==Status::conflict);
    });
    rendezvous.arrive_and_wait();
    mailbox.close();
    allow_return.release();
    worker.join();
    CHECK(mailbox.closed() && !mailbox.poisoned() && !mailbox.worker_claimed());
    CHECK(mailbox.completion_resident()==won);
    CHECK(mailbox.take().status()==Status::conflict);
    CHECK(mailbox.claim().status()==Status::conflict);
    return won;
}
// A claimed worker may remain blocked when the owner deadline expires.
// The owner must still quarantine without waiting, and the late worker
// receipt stays resident behind close. No simulated success releases state.
void deadline_while_worker_claimed() {
    int client{};
    constexpr std::uint64_t epoch=9999;
    MqttCallbackIdentity identity{&client,epoch};
    MqttCallbackSession<8> session(identity);
    CallbackFence fence;
    MqttNativeRetirement<8> gate(session,fence);
    MqttRetirementMailbox mailbox(epoch);
    CHECK(session.open_local()==Status::ok && fence.open()==Status::ok);
    CHECK(gate.begin(identity,1,5)==Status::ok);
    auto work=gate.poll(2);
    CHECK(work.ok() && mailbox.offer(*work.get())==Status::ok);
    std::binary_semaphore worker_entered(0), allow_return(0);
    std::thread worker([&]() noexcept {
        const auto claim=mailbox.claim();
        CHECK(claim.ok() && *claim.get()==*work.get());
        worker_entered.release();
        allow_return.acquire();
        CHECK(mailbox.complete({*claim.get(),Status::ok})==Status::conflict);
    });
    worker_entered.acquire();
    CHECK(mailbox.worker_claimed() && gate.poll(4).status()==Status::busy);
    CHECK(gate.poll(5).status()==Status::timeout && gate.quarantined() && !gate.release_ready());
    mailbox.close();
    CHECK(mailbox.closed() && mailbox.take().status()==Status::conflict);
    allow_return.release();
    worker.join();
    CHECK(mailbox.completion_resident() && !mailbox.worker_claimed() && !gate.release_ready());
    CHECK(mailbox.take().status()==Status::conflict && gate.poll(6).status()==Status::timeout);
}
} // namespace

int main() {
    direct_controls();
    deadline_while_worker_claimed();
    constexpr unsigned sessions=128,races=256;
    for(unsigned i=0;i<sessions;++i) successful_worker(1000U+i);
    unsigned wins=0;
    for(unsigned i=0;i<races;++i) if(close_race(2000U+i)) ++wins;
    std::printf("%u retirement mailbox checks; %u actual host worker sessions, %u close/claim races (%u claim won/%u close won); mailbox=%zu B host; native worker/SDK NOT RUN\n",
                checks.load(std::memory_order_relaxed),sessions,races,wins,races-wins,sizeof(MqttRetirementMailbox));
}
