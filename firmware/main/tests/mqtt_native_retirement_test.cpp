#include "mqtt_native_retirement.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <type_traits>

namespace {
using namespace luma::app;
using luma::contracts::Status;
using luma::network::PublicationTicket;
using luma::platform::CallbackFence;
using Gate=MqttNativeRetirement<8>;
static_assert(!std::is_copy_constructible_v<Gate> && !std::is_move_constructible_v<Gate>);
std::uint32_t checks=0;
void expect(bool condition, const char* label, int line) noexcept {
    ++checks;
    if (!condition) {
        std::fprintf(stderr,"check %u line %d: %s\n",static_cast<unsigned>(checks),line,label);
        std::exit(2);
    }
}
#define CHECK(expression) expect((expression),#expression,__LINE__)

struct Fixture final {
    int client{};
    MqttCallbackIdentity identity{&client,42};
    MqttCallbackSession<8> session{identity};
    CallbackFence fence{};
    Gate gate{session,fence};
    Fixture() noexcept {
        CHECK(session.open_local()==Status::ok);
        CHECK(fence.open()==Status::ok);
    }
    void begin(std::uint64_t now=100, std::uint64_t deadline=150) noexcept {
        CHECK(gate.begin(identity,now,deadline)==Status::ok);
        CHECK(session.retired() && fence.drained());
        CHECK(!gate.release_ready() && !gate.quarantined());
    }
    MqttRetireWork issue(MqttRetireStep expected,std::uint64_t now) noexcept {
        auto result=gate.poll(now);
        CHECK(result.ok());
        const auto ticket=*result.get();
        CHECK(ticket.session==identity.session && ticket.step==expected);
        CHECK(gate.poll(now).status()==Status::busy);
        return ticket;
    }
    void success(MqttRetireWork ticket,std::uint64_t now) noexcept {
        CHECK(gate.complete({ticket,Status::ok},now)==Status::ok);
        CHECK(!gate.release_ready());
    }
    MqttRetireWork until_unregister() noexcept {
        begin();auto stop=issue(MqttRetireStep::stop,101);success(stop,102);
        return issue(MqttRetireStep::unregister_handler,103);
    }
    MqttRetireWork until_callback_detach() noexcept {
        const auto unreg=until_unregister();success(unreg,104);
        CHECK(gate.poll(105).status()==Status::busy);
        return unreg;
    }
    MqttRetireWork until_destroy() noexcept {
        const auto unreg=until_callback_detach();
        CHECK(gate.confirm_native_detach({unreg,true,true,true},106)==Status::ok);
        return issue(MqttRetireStep::destroy,107);
    }
    void quarantine(Status expected,std::uint64_t now) noexcept {
        CHECK(gate.quarantined() && !gate.release_ready());
        CHECK(session.retired() && fence.drained());
        CHECK(gate.poll(now).status()==expected);
        CHECK(gate.complete({{identity.session,MqttRetireStep::destroy},Status::ok},now)==expected);
        CHECK(gate.confirm_native_detach({{identity.session,MqttRetireStep::unregister_handler},true,true,true},now)==expected);
        CHECK(gate.confirm_worker_detach({{identity.session,MqttRetireStep::destroy},true},now)==expected);
        CHECK(gate.begin(identity,now,now+10)==expected);
        CHECK(!gate.release_ready());
    }
};

void normal() noexcept {
    Fixture f;
    CHECK(f.gate.poll(90).status()==Status::conflict);
    auto destroy=f.until_destroy();
    CHECK(f.gate.begin(f.identity,108,150)==Status::conflict);
    unsigned invoked=0;
    CHECK(f.fence.deliver([&]() noexcept {++invoked;return Status::ok;})==Status::conflict && invoked==0);
    f.success(destroy,109);
    CHECK(f.gate.poll(110).status()==Status::busy);
    CHECK(f.gate.confirm_worker_detach({destroy,true},111)==Status::ok);
    CHECK(f.gate.release_ready() && !f.gate.quarantined());
    CHECK(f.gate.poll(111).status()==Status::conflict);
    CHECK(f.gate.begin(f.identity,111,150)==Status::conflict);
    // Contradictory late completion before actual release revokes readiness.
    CHECK(f.gate.complete({destroy,Status::ok},111)==Status::driver_fault);
    f.quarantine(Status::driver_fault,112);
}

void active_drains() noexcept {
    { // Native rejected/admitted fence still executing, not a release receipt.
        Fixture f;
        CHECK(f.fence.deliver([&]() noexcept {
            CHECK(f.gate.begin(f.identity,100,150)==Status::ok);
            CHECK(!f.fence.drained());
            CHECK(f.gate.poll(100).status()==Status::busy);
            return Status::ok;
        })==Status::ok);
        CHECK(f.fence.drained() && f.session.local_retired_idle());
        (void)f.issue(MqttRetireStep::stop,101);
    }
    { // Existing exact callback session retirement interrupts real submit seam.
        Fixture f;
        const auto result=f.session.submit_publish(PublicationTicket{f.identity.session,1},[&]() noexcept {
            CHECK(f.gate.begin(f.identity,100,150)==Status::ok);
            CHECK(!f.session.local_retired_idle() && f.fence.drained());
            CHECK(f.gate.poll(100).status()==Status::busy);
            return 7;
        });
        CHECK(!result.ok() && f.session.local_retired_idle() && !f.session.pending());
        (void)f.issue(MqttRetireStep::stop,101);
    }
}

void timing() noexcept {
    { Fixture f; CHECK(f.gate.begin(f.identity,100,100)==Status::timeout);f.quarantine(Status::timeout,100); }
    { Fixture f; f.begin(); CHECK(f.gate.poll(150).status()==Status::timeout);f.quarantine(Status::timeout,151); }
    { Fixture f; f.begin(); auto stop=f.issue(MqttRetireStep::stop,101);
      CHECK(f.gate.complete({stop,Status::ok},150)==Status::timeout);f.quarantine(Status::timeout,151); }
    { Fixture f; auto unreg=f.until_unregister();
      CHECK(f.gate.complete({unreg,Status::ok},151)==Status::timeout);f.quarantine(Status::timeout,152); }
    { Fixture f; auto unreg=f.until_callback_detach();
      CHECK(f.gate.confirm_native_detach({unreg,true,true,true},150)==Status::timeout);f.quarantine(Status::timeout,151); }
    { Fixture f; auto destroy=f.until_destroy();
      CHECK(f.gate.complete({destroy,Status::ok},149)==Status::ok);
      CHECK(f.gate.confirm_worker_detach({destroy,true},150)==Status::timeout);f.quarantine(Status::timeout,151); }
    { Fixture f; f.begin(); (void)f.issue(MqttRetireStep::stop,105);
      CHECK(f.gate.poll(104).status()==Status::driver_fault);f.quarantine(Status::driver_fault,151); }
    { Fixture f; f.begin(UINT64_MAX-2,UINT64_MAX);
      auto stop=f.issue(MqttRetireStep::stop,UINT64_MAX-1);
      CHECK(f.gate.complete({stop,Status::ok},UINT64_MAX)==Status::timeout);f.quarantine(Status::timeout,1); }
}

void invalid_receipts() noexcept {
    { Fixture f; CHECK(f.gate.begin({},100,150)==Status::driver_fault);f.quarantine(Status::driver_fault,101); }
    { Fixture f; CHECK(f.gate.begin({&f.client,43},100,150)==Status::driver_fault);f.quarantine(Status::driver_fault,101); }
    { Fixture f; f.begin(); auto stop=f.issue(MqttRetireStep::stop,101);
      CHECK(f.gate.complete({stop,Status::driver_fault},102)==Status::driver_fault);f.quarantine(Status::driver_fault,103); }
    { Fixture f; f.begin(); auto stop=f.issue(MqttRetireStep::stop,101);stop.session++;
      CHECK(f.gate.complete({stop,Status::ok},102)==Status::driver_fault);f.quarantine(Status::driver_fault,103); }
    { Fixture f; f.begin(); (void)f.issue(MqttRetireStep::stop,101);
      CHECK(f.gate.complete({{f.identity.session,MqttRetireStep::destroy},Status::ok},102)==Status::driver_fault);f.quarantine(Status::driver_fault,103); }
    { Fixture f; f.begin(); auto stop=f.issue(MqttRetireStep::stop,101);f.success(stop,102);
      CHECK(f.gate.complete({stop,Status::ok},103)==Status::driver_fault);f.quarantine(Status::driver_fault,104); }
    { Fixture f; auto unreg=f.until_unregister();
      CHECK(f.gate.complete({unreg,Status::busy},104)==Status::driver_fault);f.quarantine(Status::driver_fault,105); }
    { Fixture f; auto unreg=f.until_unregister();
      CHECK(f.gate.confirm_native_detach({unreg,true,true,true},104)==Status::driver_fault);f.quarantine(Status::driver_fault,105); }
    for (unsigned i=0;i<4;++i) {
        Fixture f; auto unreg=f.until_callback_detach();
        if (i==3) ++unreg.session;
        CHECK(f.gate.confirm_native_detach({unreg,i!=0,i!=1,i!=2},106)==Status::driver_fault);
        f.quarantine(Status::driver_fault,107);
    }
    { Fixture f; auto destroy=f.until_destroy();
      CHECK(f.gate.complete({destroy,Status::invalid},108)==Status::driver_fault);f.quarantine(Status::driver_fault,109); }
    { Fixture f; auto destroy=f.until_destroy();
      CHECK(f.gate.confirm_worker_detach({destroy,true},108)==Status::driver_fault);f.quarantine(Status::driver_fault,109); }
    { Fixture f; auto destroy=f.until_destroy();f.success(destroy,108);
      CHECK(f.gate.confirm_worker_detach({destroy,false},109)==Status::driver_fault);f.quarantine(Status::driver_fault,110); }
    { Fixture f; auto destroy=f.until_destroy();f.success(destroy,108);++destroy.session;
      CHECK(f.gate.confirm_worker_detach({destroy,true},109)==Status::driver_fault);f.quarantine(Status::driver_fault,110); }
}
} // namespace

int main() {
    normal();active_drains();timing();invalid_receipts();
    std::printf("%u inert MQTT native retirement checks; gate=%zu B host, no worker/SDK execution\n",
        static_cast<unsigned>(checks),sizeof(Gate));
}
