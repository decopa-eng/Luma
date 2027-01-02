#include "mqtt_retirement_worker_anchor.hpp"
#include <array>
#include <atomic>
#include <barrier>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <semaphore>
#include <thread>
#include <type_traits>

namespace {
using namespace luma::app;
using luma::contracts::Status;
using luma::platform::CallbackFence;
static_assert(!std::is_copy_constructible_v<MqttRetirementWorkerAnchor> &&
              !std::is_move_constructible_v<MqttRetirementWorkerAnchor> &&
              !std::is_copy_constructible_v<MqttRetirementWorkerSession> &&
              !std::is_move_constructible_v<MqttRetirementWorkerSession>);
std::atomic<unsigned> checks{};
void expect(bool ok,const char* label,int line) noexcept {
    const auto id=checks.fetch_add(1U,std::memory_order_relaxed)+1U;
    if (!ok) { std::fprintf(stderr,"check %u line %d: %s\n",id,line,label); std::exit(2); }
}
#define CHECK(expression) expect((expression),#expression,__LINE__)

struct Native final {
    std::array<unsigned,3> calls{};
    MqttRetirementWorkerAnchor* reentry{};
    unsigned block_step{};
    unsigned fail_step{};
    std::binary_semaphore* entered{};
    std::binary_semaphore* resume{};
    Status call(unsigned n) noexcept {
        CHECK(n>=1 && n<=3);
        ++calls[n-1];
        if (reentry) {
            const auto result=reentry->service_one();
            CHECK(result==Status::busy || (result==Status::driver_fault && reentry->quarantined()));
        }
        if (block_step==n) {
            CHECK(entered && resume);
            entered->release();
            resume->acquire();
        }
        return fail_step==n?Status::driver_fault:Status::ok;
    }
};
Status stop(void* p) noexcept { return static_cast<Native*>(p)->call(1); }
Status unregister_handler(void* p) noexcept { return static_cast<Native*>(p)->call(2); }
Status destroy(void* p) noexcept { return static_cast<Native*>(p)->call(3); }
MqttRetirementOperations bind(std::uint64_t session,Native& native) noexcept {
    return {session,&native,stop,unregister_handler,destroy};
}
constexpr MqttRetireWork ticket(std::uint64_t session,MqttRetireStep step=MqttRetireStep::stop) noexcept {
    return {session,step};
}

struct Scenario final {
    const std::uint64_t id;
    Native native{};
    MqttCallbackIdentity ident{&native,id};
    MqttCallbackSession<8> local{ident};
    CallbackFence fence{};
    MqttNativeRetirement<8> gate{local,fence};
    MqttRetirementWorkerSession context{bind(id,native)};
    MqttRetirementWorkerAnchor anchor{id};
    std::uint64_t now{1};

    explicit Scenario(std::uint64_t session,std::uint64_t deadline=100) noexcept:id(session) {
        CHECK(local.open_local()==Status::ok && fence.open()==Status::ok);
        CHECK(anchor.attach(context)==Status::ok);
        native.reentry=&anchor;
        CHECK(gate.begin(ident,now++,deadline)==Status::ok);
    }

    // Direct controlled order for negative tests only. All native returns and
    // native callback-detach facts are fixtures, not actual SDK evidence.
    MqttRetireWork step(unsigned count,bool apply=true) noexcept {
        auto work=gate.poll(now++);
        CHECK(work.ok() && static_cast<unsigned>(work.get()->step)==count);
        CHECK(context.offer(*work.get())==Status::ok);
        CHECK(anchor.service_one()==Status::ok);
        auto completion=context.take();
        CHECK(completion.ok() && completion.get()->work==*work.get() &&
              completion.get()->status==Status::ok);
        if (apply) {
            CHECK(gate.complete(*completion.get(),now++)==Status::ok);
            if (count==2)
                CHECK(gate.confirm_native_detach({*work.get(),true,true,true},now++)==Status::ok);
        }
        return *work.get();
    }
    MqttRetireWork through_destroy(bool apply=true) noexcept {
        (void)step(1);(void)step(2);
        return step(3,apply);
    }
};

// Actual host worker stays alive after successful independent receipt and
// actual deletion of the session context. Worker lambda never captures it.
void separate_worker_release() {
    constexpr std::uint64_t epoch=73;
    Native native{};
    MqttCallbackIdentity ident{&native,epoch};
    MqttCallbackSession<8> local(ident);
    CallbackFence fence;
    MqttNativeRetirement<8> gate(local,fence);
    auto context=std::make_unique<MqttRetirementWorkerSession>(bind(epoch,native)); // host-only lifetime fixture
    MqttRetirementWorkerAnchor anchor(epoch);
    native.reentry=&anchor;
    CHECK(context->offer(ticket(epoch))==Status::conflict);
    CHECK(context->take().status()==Status::conflict);
    CHECK(anchor.service_one()==Status::conflict);
    CHECK(anchor.attach(*context)==Status::ok);
    CHECK(anchor.attach(*context)==Status::busy);
    CHECK(local.open_local()==Status::ok && fence.open()==Status::ok);
    CHECK(gate.begin(ident,1,100)==Status::ok);
    std::binary_semaphore wake(0),done(0);
    Status returned=Status::invalid;
    std::thread worker([&anchor,&wake,&done,&returned]() noexcept {
        for (unsigned i=0;i<5;++i) {
            wake.acquire();
            returned=anchor.service_one();
            done.release();
        }
    });
    const auto invoke_worker=[&]() noexcept {
        wake.release();
        done.acquire();
        return returned;
    };
    std::uint64_t now=2;
    MqttRetireWork final{};
    for (unsigned n=1;n<=3;++n) {
        auto work=gate.poll(now++);
        CHECK(work.ok() && static_cast<unsigned>(work.get()->step)==n);
        CHECK(context->offer(*work.get())==Status::ok);
        CHECK(invoke_worker()==Status::ok);
        CHECK(native.calls[n-1]==1);
        auto completion=context->take();
        CHECK(completion.ok() && completion.get()->work==*work.get() &&
              completion.get()->status==Status::ok);
        CHECK(gate.complete(*completion.get(),now++)==Status::ok && !gate.release_ready());
        if (n==2) CHECK(gate.confirm_native_detach({*work.get(),true,true,true},now++)==Status::ok);
        final=*work.get();
    }
    CHECK(context->closed());
    CHECK(anchor.observe_detach(final).status()==Status::busy); // no request/worker ack
    CHECK(anchor.request_detach(gate,final,now++)==Status::ok);
    CHECK(anchor.request_detach(gate,final,now++)==Status::busy); // duplicate request
    CHECK(anchor.observe_detach(final).status()==Status::busy); // owner alone cannot create proof
    CHECK(!gate.release_ready());
    CHECK(invoke_worker()==Status::ok); // separate worker terminal publication
    CHECK(!gate.release_ready());
    auto receipt=anchor.observe_detach(final);
    CHECK(receipt.ok() && receipt.get()->destroy_work==final && receipt.get()->worker_context_detached);
    CHECK(anchor.observe_detach(final).status()==Status::conflict); // one-shot receipt
    CHECK(gate.confirm_worker_detach(*receipt.get(),now++)==Status::ok && gate.release_ready());
    context.reset(); // graph context destroyed while worker stays alive; ASan/UAF fixture
    CHECK(invoke_worker()==Status::conflict); // no graph pointer access after ack
    worker.join();
    CHECK((native.calls==std::array<unsigned,3>{1,1,1}));
    MqttRetirementWorkerSession replacement(bind(epoch,native));
    CHECK(anchor.attach(replacement)==Status::conflict);
}

void direct_controls() {
    {
        Native native{};
        MqttRetirementWorkerSession context(bind(10,native));
        MqttRetirementWorkerAnchor wrong(11),right(10),duplicate(10);
        CHECK(wrong.attach(context)==Status::driver_fault && wrong.quarantined());
        CHECK(right.attach(context)==Status::ok);
        CHECK(duplicate.attach(context)==Status::driver_fault && duplicate.quarantined());
        CHECK(right.service_one()==Status::busy);
        CHECK(!right.quarantined());
        context.close();
        CHECK(right.service_one()==Status::conflict);
        right.quarantine();
        CHECK(right.service_one()==Status::driver_fault);
    }
    {
        Native native{};
        MqttRetirementWorkerSession zero(bind(0,native));
        MqttRetirementWorkerAnchor anchor(0);
        CHECK(anchor.attach(zero)==Status::driver_fault && anchor.quarantined());
    }
    {
        Scenario s(20);
        s.context.close(); // not a successful consumed destroy
        const auto work=ticket(s.id,MqttRetireStep::destroy);
        CHECK(s.anchor.request_detach(s.gate,work,s.now++)==Status::driver_fault);
        CHECK(s.anchor.quarantined() && !s.gate.release_ready());
        CHECK(s.anchor.observe_detach(work).status()==Status::driver_fault);
    }
    {
        Scenario s(21);
        // Actual mailbox delivered successful destroy and closed, but the gate
        // has NOT accepted destroy completion. Must refuse and quarantine.
        const auto work=s.through_destroy(false);
        CHECK(s.context.closed() && !s.gate.release_ready());
        CHECK(s.anchor.request_detach(s.gate,work,s.now++)==Status::driver_fault);
        CHECK(s.gate.quarantined() && s.anchor.quarantined());
        CHECK(s.anchor.service_one()==Status::driver_fault);
        CHECK(s.anchor.observe_detach(work).status()==Status::driver_fault);
    }
    {
        Scenario s(22,100);
        const auto work=s.through_destroy();
        CHECK(s.anchor.request_detach(s.gate,work,100)==Status::timeout); // inclusive deadline
        CHECK(s.gate.quarantined() && s.anchor.quarantined() && !s.gate.release_ready());
        CHECK(s.anchor.observe_detach(work).status()==Status::driver_fault);
    }
    {
        Scenario s(23);
        const auto work=s.through_destroy();
        CHECK(s.anchor.request_detach(s.gate,work,2)==Status::driver_fault); // clock regression
        CHECK(s.gate.quarantined() && s.anchor.quarantined());
    }
    {
        Scenario s(24);
        const auto work=s.through_destroy();
        CHECK(s.anchor.request_detach(s.gate,ticket(999,MqttRetireStep::destroy),s.now++)==Status::driver_fault);
        CHECK(s.anchor.quarantined() && s.anchor.observe_detach(work).status()==Status::driver_fault);
        CHECK(!s.gate.release_ready() && !s.gate.quarantined()); // local foreign work never reaches gate
    }
    {
        Scenario s(25);
        const auto work=s.through_destroy();
        CHECK(s.anchor.request_detach(s.gate,work,s.now++)==Status::ok);
        CHECK(s.anchor.service_one()==Status::ok);
        CHECK(s.anchor.observe_detach(ticket(s.id,MqttRetireStep::stop)).status()==Status::driver_fault);
        CHECK(s.anchor.quarantined() && s.anchor.observe_detach(work).status()==Status::driver_fault);
        CHECK(!s.gate.release_ready());
    }
    {
        Scenario s(26,100);
        const auto work=s.through_destroy();
        CHECK(s.anchor.request_detach(s.gate,work,s.now++)==Status::ok);
        CHECK(s.anchor.service_one()==Status::ok);
        CHECK(s.gate.poll(100).status()==Status::timeout && s.gate.quarantined());
        s.context.close();
        s.anchor.quarantine();
        CHECK(s.anchor.observe_detach(work).status()==Status::driver_fault && !s.gate.release_ready());
    }
    {
        Scenario s(27);
        s.native.fail_step=1;
        auto work=s.gate.poll(s.now++);
        CHECK(work.ok() && s.context.offer(*work.get())==Status::ok);
        CHECK(s.anchor.service_one()==Status::ok);
        auto completion=s.context.take();
        CHECK(completion.ok() && completion.get()->status==Status::driver_fault && s.context.closed());
        CHECK(s.gate.complete(*completion.get(),s.now++)==Status::driver_fault && s.gate.quarantined());
        CHECK(s.anchor.request_detach(s.gate,ticket(s.id,MqttRetireStep::destroy),s.now++)==Status::driver_fault);
        CHECK(s.anchor.quarantined() && !s.gate.release_ready());
    }
    {
        Scenario s(28);
        auto offered=s.gate.poll(s.now++);
        CHECK(offered.ok() && s.context.offer(*offered.get())==Status::ok);
        // An invalid owner observation faults before the worker claims.
        CHECK(s.anchor.observe_detach(ticket(999,MqttRetireStep::destroy)).status()==Status::driver_fault);
        CHECK(s.anchor.quarantined() && s.context.closed());
        CHECK(s.context.offer(*offered.get())==Status::conflict);
        CHECK(s.anchor.service_one()==Status::driver_fault);
        CHECK((s.native.calls==std::array<unsigned,3>{0,0,0}));
    }
    {
        // Deliberately fabricated gate inputs: even a locally admitted gate
        // phase cannot substitute for the anchor's actual consumed destroy.
        Scenario s(32);
        MqttRetireWork final{};
        for (unsigned n=1;n<=3;++n) {
            auto item=s.gate.poll(s.now++);
            CHECK(item.ok() && static_cast<unsigned>(item.get()->step)==n);
            CHECK(s.gate.complete({*item.get(),Status::ok},s.now++)==Status::ok);
            if (n==2) CHECK(s.gate.confirm_native_detach({*item.get(),true,true,true},s.now++)==Status::ok);
            final=*item.get();
        }
        s.context.close();
        CHECK(s.anchor.request_detach(s.gate,final,s.now++)==Status::driver_fault);
        CHECK(s.anchor.quarantined() && !s.gate.release_ready() && !s.gate.quarantined());
        CHECK((s.native.calls==std::array<unsigned,3>{0,0,0}));
    }
}

// True blocked worker, controlled owner expiry and terminal late return.
// Context remains alive until join in host fixture. In native a hung call
// cannot be joined or cancelled; admission remains quarantined.
void blocked_worker_quarantine() {
    Scenario s(29,100);
    std::binary_semaphore entered(0),resume(0);
    s.native.block_step=1;
    s.native.entered=&entered;
    s.native.resume=&resume;
    auto work=s.gate.poll(s.now++);
    CHECK(work.ok() && s.context.offer(*work.get())==Status::ok);
    Status worker_status=Status::invalid;
    std::thread worker([&]() noexcept { worker_status=s.anchor.service_one(); });
    entered.acquire();
    CHECK(s.gate.poll(100).status()==Status::timeout && !s.gate.release_ready());
    s.anchor.quarantine(); // closes exact mailbox before anchor state
    CHECK(s.anchor.quarantined() && s.context.closed());
    CHECK(s.anchor.observe_detach(ticket(s.id,MqttRetireStep::destroy)).status()==Status::driver_fault);
    resume.release();
    worker.join();
    CHECK(worker_status==Status::driver_fault && s.context.completion_resident());
    CHECK(s.context.take().status()==Status::conflict && !s.gate.release_ready());
    CHECK(s.anchor.service_one()==Status::driver_fault);
    CHECK((s.native.calls==std::array<unsigned,3>{1,0,0}));
}

// Actual owner quarantine vs one worker borrow/claim. If claim wins first the
// worker may legally execute once; if close wins, no call is admitted.
// No result can be reharvested in either outcome.
bool quarantine_race() {
    Scenario s(31);
    auto offered=s.gate.poll(s.now++);
    CHECK(offered.ok() && s.context.offer(*offered.get())==Status::ok);
    std::barrier rendezvous(2);
    Status returned=Status::invalid;
    std::thread worker([&]() noexcept {
        rendezvous.arrive_and_wait();
        returned=s.anchor.service_one();
    });
    rendezvous.arrive_and_wait();
    s.anchor.quarantine();
    worker.join();
    CHECK(s.anchor.quarantined() && s.context.closed());
    CHECK(returned==Status::ok || returned==Status::conflict || returned==Status::driver_fault);
    CHECK(s.native.calls[0]<=1 && s.native.calls[1]==0 && s.native.calls[2]==0);
    CHECK(s.context.completion_resident()==(s.native.calls[0]==1));
    CHECK(s.context.take().status()==Status::conflict);
    CHECK(s.anchor.service_one()==Status::driver_fault);
    CHECK(s.anchor.observe_detach(ticket(s.id,MqttRetireStep::destroy)).status()==Status::driver_fault);
    CHECK(!s.gate.release_ready());
    return s.native.calls[0]==1;
}
} // namespace

int main() {
    direct_controls();
    for (unsigned i=0;i<64;++i) separate_worker_release();
    for (unsigned i=0;i<16;++i) blocked_worker_quarantine();
    unsigned claims=0;
    for (unsigned i=0;i<128;++i) if (quarantine_race()) ++claims;
    std::printf("%u retirement worker anchor checks; 64 actual host release sessions, 16 blocked worker quarantines, 128 quarantine races (%u claim won/%u close won); anchor=%zu B context=%zu B host; native SDK/task NOT RUN\n",
                checks.load(std::memory_order_relaxed),claims,128U-claims,
                sizeof(MqttRetirementWorkerAnchor),sizeof(MqttRetirementWorkerSession));
}
