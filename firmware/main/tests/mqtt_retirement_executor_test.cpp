#include "mqtt_retirement_executor.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include <semaphore>
#include <thread>

namespace {
using namespace luma::app;
using luma::contracts::Status;
using luma::platform::CallbackFence;
static_assert(!std::is_copy_constructible_v<MqttRetirementExecutor> &&
              !std::is_move_constructible_v<MqttRetirementExecutor>);
unsigned checks{};
void expect(bool ok,const char* label,int line) noexcept {
    ++checks;
    if(!ok){std::fprintf(stderr,"check %u line %d: %s\n",checks,line,label);std::exit(2);}
}
#define CHECK(expression) expect((expression),#expression,__LINE__)

struct NativeContext final {
    std::array<unsigned,3> calls{};
    Status result{Status::ok};
    MqttRetirementExecutor* reenter{};
    std::binary_semaphore* entered{};
    std::binary_semaphore* resume{};
    bool called{};
    Status on(unsigned step) noexcept {
        CHECK(step>=1U && step<=3U);
        ++calls[step-1U];
        called=true;
        if(reenter) CHECK(reenter->execute_one()==Status::busy);
        if(entered && resume) {entered->release(); resume->acquire();}
        return result;
    }
};
Status stop(void* context) noexcept {return static_cast<NativeContext*>(context)->on(1);}
Status unregister_handler(void* context) noexcept {return static_cast<NativeContext*>(context)->on(2);}
Status destroy(void* context) noexcept {return static_cast<NativeContext*>(context)->on(3);}
MqttRetirementOperations bind(std::uint64_t session,NativeContext& native) noexcept {
    return {session,&native,&stop,&unregister_handler,&destroy};
}
constexpr MqttRetireWork work(std::uint64_t session,MqttRetireStep step=MqttRetireStep::stop) noexcept {
    return {session,step};
}

void gate_happy_path() {
    NativeContext native{};
    constexpr std::uint64_t epoch=123;
    MqttCallbackIdentity identity{&native,epoch};
    MqttCallbackSession<8> session(identity);
    CallbackFence fence;
    MqttNativeRetirement<8> gate(session,fence);
    MqttRetirementMailbox mailbox(epoch);
    MqttRetirementExecutor executor(mailbox,bind(epoch,native));
    native.reenter=&executor;
    CHECK(executor.execute_one()==Status::busy && !native.called);
    CHECK(session.open_local()==Status::ok && fence.open()==Status::ok);
    CHECK(gate.begin(identity,100,150)==Status::ok);
    std::uint64_t now=101;
    MqttRetireWork final{};
    for(unsigned step=1;step<=3;++step) {
        auto ticket=gate.poll(now++);
        CHECK(ticket.ok() && static_cast<unsigned>(ticket.get()->step)==step);
        CHECK(mailbox.offer(*ticket.get())==Status::ok);
        CHECK(executor.execute_one()==Status::ok);
        CHECK(native.calls[step-1]==1U);
        CHECK(executor.execute_one()==Status::busy);
        const auto completion=mailbox.take();
        CHECK(completion.ok() && completion.get()->work==*ticket.get() && completion.get()->status==Status::ok);
        CHECK(gate.complete(*completion.get(),now++)==Status::ok && !gate.release_ready());
        if(step==2) {
            CHECK(gate.poll(now++).status()==Status::busy);
            CHECK(executor.execute_one()==Status::busy);
            CHECK(gate.confirm_native_detach({*ticket.get(),true,true,true},now++)==Status::ok);
        }
        final=*ticket.get();
    }
    CHECK((native.calls==std::array<unsigned,3>{1,1,1}));
    CHECK(mailbox.closed() && executor.execute_one()==Status::conflict && !gate.release_ready());
    // Deliberately do NOT synthesize worker-detach proof from executor return.
    CHECK(gate.poll(now).status()==Status::busy && final.step==MqttRetireStep::destroy);
}

void bad_bindings() {
    // All binding fields are checked before the FIRST operation; no partial
    // start with a registration unable to execute later teardown steps.
    for(unsigned defect=0;defect<6;++defect) {
        NativeContext native{};
        MqttRetirementMailbox mailbox(7);
        auto ops=bind(7,native);
        switch(defect) {
        case 0: ops.session=0;break;
        case 1: ops.session=8;break;
        case 2: ops.context=nullptr;break;
        case 3: ops.stop=nullptr;break;
        case 4: ops.unregister_handler=nullptr;break;
        case 5: ops.destroy=nullptr;break;
        }
        MqttRetirementExecutor executor(mailbox,ops);
        CHECK(mailbox.offer(work(7))==Status::ok);
        CHECK(executor.execute_one()==Status::ok && !native.called);
        auto completion=mailbox.take();
        CHECK(completion.ok() && completion.get()->status==Status::driver_fault &&
              completion.get()->work==work(7) && mailbox.closed());
        CHECK(executor.execute_one()==Status::conflict && !native.called);
    }
}

void failed_native_each_step() {
    for(unsigned fail=1;fail<=3;++fail) {
        NativeContext native{};
        MqttCallbackIdentity identity{&native,55};
        MqttCallbackSession<8> session(identity);
        CallbackFence fence;
        MqttNativeRetirement<8> gate(session,fence);
        MqttRetirementMailbox mailbox(55);
        MqttRetirementExecutor executor(mailbox,bind(55,native));
        CHECK(session.open_local()==Status::ok && fence.open()==Status::ok);
        CHECK(gate.begin(identity,0,50)==Status::ok);
        std::uint64_t now=1;
        for(unsigned step=1;step<=fail;++step) {
            auto next=gate.poll(now++);
            CHECK(next.ok() && static_cast<unsigned>(next.get()->step)==step);
            native.result=step==fail?Status::driver_fault:Status::ok;
            CHECK(mailbox.offer(*next.get())==Status::ok);
            CHECK(executor.execute_one()==Status::ok); // transport, not SDK status
            auto returned=mailbox.take();
            CHECK(returned.ok() && returned.get()->status==native.result && returned.get()->work==*next.get());
            CHECK(gate.complete(*returned.get(),now++)==native.result);
            CHECK(!gate.release_ready());
            if(step==2 && step!=fail)
                CHECK(gate.confirm_native_detach({*next.get(),true,true,true},now++)==Status::ok);
        }
        CHECK(mailbox.closed() && gate.quarantined() && executor.execute_one()==Status::conflict);
        for(unsigned step=1;step<=3;++step) CHECK(native.calls[step-1]==(step<=fail?1U:0U));
        CHECK(gate.poll(now).status()==Status::driver_fault);
    }
}
void closed_paths() {
    {
        NativeContext native{};
        MqttRetirementMailbox mailbox(1);
        MqttRetirementExecutor executor(mailbox,bind(1,native));
        CHECK(mailbox.offer(work(1))==Status::ok);
        mailbox.close();
        CHECK(executor.execute_one()==Status::conflict && !native.called);
    }
    // Actual separate worker and owner close while the injected operation
    // is blocked; no late successful receipt is delivered.
    {
        NativeContext native{};
        MqttRetirementMailbox mailbox(2);
        MqttRetirementExecutor executor(mailbox,bind(2,native));
        std::binary_semaphore entered(0),resume(0);
        native.entered=&entered; native.resume=&resume;
        CHECK(mailbox.offer(work(2))==Status::ok);
        std::thread worker([&]() noexcept {CHECK(executor.execute_one()==Status::conflict);});
        entered.acquire();
        CHECK(mailbox.worker_claimed());
        mailbox.close();
        resume.release();
        worker.join();
        CHECK(native.called);
        CHECK(mailbox.closed() && mailbox.completion_resident() && mailbox.take().status()==Status::conflict);
        CHECK(executor.execute_one()==Status::conflict && native.calls[0]==1U);
    }
}
} // namespace

int main() {
    gate_happy_path();
    bad_bindings();
    failed_native_each_step();
    closed_paths();
    std::printf("%u retirement executor checks; actual portable dispatch with injected native calls; executor=%zu B host; SDK NOT RUN\n",
                checks,sizeof(MqttRetirementExecutor));
}
