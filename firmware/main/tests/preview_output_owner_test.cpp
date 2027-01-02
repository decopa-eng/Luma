#include "output_owner.hpp"
#include <cstdio>

using namespace luma::contracts;
using namespace luma::render;
using namespace luma::platform;
using namespace luma::app;
#define CHECK(c,n) do { if (!(c)) {std::fprintf(stderr,"assertion %d\n",n);return n;} } while(false)
using K=NativeEventKind;
struct Port {
    TxToken token{}, stop{};
    std::array<WireSymbol,73> words{};
    std::size_t count{}, starts{}, stops{};
    std::uint64_t now{}, generation{4};
    mutable unsigned generation_reads{};
    unsigned revoke_at{};
    bool final{}, ack{}, stopped{}, detached{}, ready{true};
    std::uint64_t now_us() const noexcept {return now;}
    std::uint64_t resource_generation() const noexcept {++generation_reads;return revoke_at && generation_reads>=revoke_at?generation+1:generation;}
    bool resources_ready() const noexcept {return ready;}
    std::uint64_t idle_low_us() const noexcept {return 350;}
    std::uint32_t resolution_hz() const noexcept {return 20000000;}
    Status start(TxToken t) noexcept {token=t;++starts;count=0;final=ack=stopped=false;return Status::ok;}
    ChunkHandoff push(TxToken t,std::span<const WireSymbol> s,bool last) noexcept {
        if (t!=token || final || s.size()>words.size()-count) return {Status::driver_fault,0};
        for (const auto word:s) words[count++]=word;
        final=last;return {Status::ok,s.size()};
    }
    Status request_stop(TxToken t) noexcept {stop=t;++stops;stopped=false;return Status::ok;}
    Status verify_stop(TxToken t) noexcept {return t==stop&&stopped?Status::ok:Status::busy;}
    Status verify_completion(TxToken t) noexcept {return t==token&&final&&ack?Status::ok:Status::busy;}
    Status request_detach(std::uint64_t) noexcept {return Status::ok;}
    Status verify_detached(std::uint64_t e) noexcept {return e&&detached?Status::ok:Status::busy;}
};
using Owner=OutputOwner<3,1,48,4,2,Port,true>;
static_assert(sizeof(Owner)>=sizeof(OutputOwner<3,1,48,4,2,Port>)+sizeof(PreviewMailbox));
using Live=std::optional<OutputAdmission>;
constexpr OutputAdmission first{{{7,1,0},1},1,4,10000000};
constexpr PreviewSubscription fixture_subscriber{7,1}, fixture_second_subscriber{7,2};
constexpr std::array<PortBudget,1> model{{{3,1,255,255,255,303}}};
constexpr std::array<FinalRgb8,3> fixture_red_codes{{{255,0,0},{255,0,0},{255,0,0}}};
struct Consumer {
    struct Decision {AudioModulation modulation;};
    void withdraw_consent() noexcept {}
    Result<Decision> select(OutputAdmission,bool,bool,std::uint64_t) noexcept {
        return Result<Decision>::success(Decision{{16384,true}});
    }
    bool verify(Decision,Live,bool,bool,std::uint64_t) noexcept {return true;}
};
static bool refill(Owner& o,Port& p,Live live) {
    const auto n=p.token;
    return o.publish({n,K::refill,48})==Status::ok && o.publish({n,K::refill,48})==Status::ok &&
        o.service(live)==Status::ok && p.count==73 && p.final;
}
static Status finish(Owner& o,Port& p,Live live) {
    p.ack=true;
    const auto queued=o.publish({p.token,K::completion,0});
    return queued==Status::ok?o.service(live):queued;
}
static bool boot(Owner& o,Port& p) {
    return o.install_model(1,model,{0,303})==Status::ok && o.dispatch({},10000).ok() &&
        refill(o,p,{}) && finish(o,p,{})==Status::ok && !o.blackout_pending() && o.arm(first)==Status::ok;
}
static bool prepare(Owner& o,OutputAdmission live) {
    const auto t=o.poll(live);
    return t.ok() && o.prepare(*t.get(),live,fixture_red_codes,live)==Status::ok;
}
static bool render_frame(Owner& o,Port& p,OutputAdmission live,std::uint64_t start) {
    p.now=start;
    if (!prepare(o,live) || !o.dispatch(live,10000).ok() || !refill(o,p,live)) return false;
    p.now=start+1000;
    return finish(o,p,live)==Status::ok && o.last_outcome() && o.last_outcome()->counted;
}
static bool color(const PreviewRecord& r,FinalRgb8 c) {
    for (const auto s:r.samples) if(s!=c) return false;
    return true;
}
int main() {
    Port p; Owner o(p,7,1,2,3,0,20000000,4,Owner::storage_bytes());
    CHECK(o.subscribe_preview(fixture_subscriber)==Status::ok && o.subscribe_preview(fixture_second_subscriber)==Status::busy,1);
    CHECK(boot(o,p) && o.take_preview(fixture_subscriber,first,1000000).status()==Status::busy,2);
    p.now=100;
    CHECK(prepare(o,first),3);
    CHECK(o.take_preview(fixture_subscriber,first,1000000).status()==Status::busy,4);
    Consumer consumer;
    auto tx=o.dispatch_modulated(first,10000,consumer,true,[]() noexcept {return true;});
    CHECK(tx.ok() && o.tokens() && o.tokens()->upstream.slot==1 && tx.get()->slot==3,5);
    const auto upstream=o.tokens()->upstream;
    CHECK(o.take_preview(fixture_subscriber,first,1000000).status()==Status::busy && refill(o,p,first),6);
    CHECK(o.take_preview(fixture_subscriber,first,1000000).status()==Status::busy,7);
    p.now=1000;
    auto stale=*tx.get();++stale.sequence;
    CHECK(o.publish({stale,K::completion,0})==Status::ok && o.service(first)==Status::ok && o.take_preview(fixture_subscriber,first,1000000).status()==Status::busy,8);
    CHECK(finish(o,p,first)==Status::ok && o.phase()==TxPhase::free && o.driver_phase()==TxPhase::free && o.last_outcome()->counted,9);
    CHECK(o.take_preview(fixture_second_subscriber,first,1000000).status()==Status::unauthorized,10);
    // The wire fixture_red_codes channel has the exact admitted/clamped/attenuated code 50.
    const auto timing=ws2812_v5_timing(20000000);
    CHECK(timing.ok(),11);
    std::uint32_t grb{};
    for(std::size_t i=0;i<24;++i) grb=(grb<<1)|(p.words[i]==timing.get()->one?1U:0U);
    CHECK(grb==0x003200U,12);
    CHECK(render_frame(o,p,first,20000),13);
    // A later rate-limited completion does not overwrite a still-live record.
    auto a=o.take_preview(fixture_subscriber,first,1000000);
    CHECK(a.ok() && a.get()->completed==upstream && a.get()->sampled_us==1000 && color(*a.get(),{50,0,0}),14);
    CHECK(o.take_preview(fixture_subscriber,first,1000000).status()==Status::busy,15);
    CHECK(render_frame(o,p,first,200000),16);
    const auto old=o.last_outcome()->token;
    auto second=first;++second.scene.request.revision;++second.scene.applied_revision;
    // Same OFF fence, different committed scene; old record must be cleared
    // even before any renderer poll, then no catch-up on next rate-limited TX.
    CHECK(o.take_preview(fixture_subscriber,second,1000000).status()==Status::busy,17);
    CHECK(render_frame(o,p,second,220000) && o.take_preview(fixture_subscriber,second,1000000).status()==Status::busy,18);
    CHECK(render_frame(o,p,second,400000),19);
    const auto latest=o.last_outcome()->token;
    CHECK(latest!=old,20);
    p.now=420000;
    CHECK(prepare(o,second),21);
    auto b=o.take_preview(fixture_subscriber,second,1000000);
    CHECK(b.ok() && b.get()->completed==latest && color(*b.get(),{100,0,0}),22);
    CHECK(o.dispatch(second,10000).ok() && refill(o,p,second) && finish(o,p,second)==Status::ok,23);
    CHECK(render_frame(o,p,second,600000),24);
    o.request_blackout();
    CHECK(o.take_preview(fixture_subscriber,second,1000000).status()==Status::busy && o.blackout_pending() && !o.armed(),25);
    CHECK(o.dispatch({},10000).ok() && refill(o,p,{}) && finish(o,p,{})==Status::ok && !o.last_outcome()->counted,26);
    auto third=second;++third.scene.request.off_fence;++third.scene.request.revision;++third.scene.applied_revision;
    CHECK(o.arm(third)==Status::ok && o.take_preview(fixture_subscriber,third,1000000).status()==Status::busy,27);
    CHECK(o.unsubscribe_preview(fixture_subscriber)==Status::ok && o.subscribe_preview(fixture_subscriber)==Status::conflict && o.subscribe_preview(fixture_second_subscriber)==Status::ok,28);
    CHECK(render_frame(o,p,third,620000) && o.take_preview(fixture_second_subscriber,third,1000000).status()==Status::busy,29);
    CHECK(render_frame(o,p,third,800000),30);
    p.now=801001;
    CHECK(o.take_preview(fixture_second_subscriber,third,1).status()==Status::timeout && !o.terminal(),31);
    CHECK(render_frame(o,p,third,1000000),32);
    p.generation=5;
    const auto before=o.pacing_stats();const auto starts=p.starts;
    CHECK(o.take_preview(fixture_second_subscriber,third,1000000).status()==Status::conflict && !o.terminal() && p.starts==starts &&
        o.pacing_stats().completed==before.completed && o.pacing_stats().missed==before.missed,33);
    CHECK(o.service(third)==Status::resource_limit && o.terminal(),34);
    p.detached=true;CHECK(o.close()==Status::ok,35);

    // Invalid native completion is not a preview, even though it is a notice.
    Port q;Owner denied(q,7,1,2,3,0,20000000,4,Owner::storage_bytes());
    CHECK(denied.subscribe_preview(fixture_subscriber)==Status::ok && boot(denied,q) && prepare(denied,first) && denied.dispatch(first,10000).ok(),36);
    CHECK(finish(denied,q,first)==Status::driver_fault && denied.phase()==TxPhase::quarantined && denied.take_preview(fixture_subscriber,first,100000).status()==Status::conflict,37);
    q.stopped=true;CHECK(denied.reclaim_after_stop()==Status::ok,38);
    q.detached=true;CHECK(denied.close()==Status::ok,39);

    // Existing health at the end of the service pump is authoritative. A
    // resource generation change after native finish must discard handoff.
    Port r;Owner revoked(r,7,1,2,3,0,20000000,4,Owner::storage_bytes());
    CHECK(revoked.subscribe_preview(fixture_subscriber)==Status::ok && boot(revoked,r) && prepare(revoked,first) && revoked.dispatch(first,10000).ok() && refill(revoked,r,first),40);
    r.now=100;r.revoke_at=r.generation_reads+4U;
    CHECK(finish(revoked,r,first)==Status::resource_limit && revoked.last_outcome()->counted && revoked.phase()==TxPhase::free && revoked.driver_phase()==TxPhase::free,41);
    CHECK(revoked.take_preview(fixture_subscriber,first,100000).status()==Status::conflict && revoked.terminal(),42);
    r.detached=true;CHECK(revoked.close()==Status::ok,43);

    Port z;Owner timeout(z,7,1,2,3,0,20000000,4,Owner::storage_bytes());
    CHECK(timeout.subscribe_preview(fixture_subscriber)==Status::ok && boot(timeout,z) && render_frame(timeout,z,first,0),44);
    z.now=20000;CHECK(prepare(timeout,first) && timeout.dispatch(first,100).ok(),45);
    z.now=20100;CHECK(timeout.service(first)==Status::timeout && timeout.take_preview(fixture_subscriber,first,1000000).status()==Status::conflict,46);
    z.stopped=true;CHECK(timeout.reclaim_after_stop()==Status::ok,47);
    CHECK(timeout.take_preview(fixture_subscriber,first,1000000).status()==Status::busy,48);
    z.detached=true;CHECK(timeout.close()==Status::ok,49);

    Port small;Owner too_small(small,7,1,2,3,0,20000000,4,Owner::storage_bytes()-1);
    CHECK(too_small.subscribe_preview(fixture_subscriber)==Status::conflict && !too_small.terminal() && too_small.dispatch({},10000).status()==Status::resource_limit && small.starts==0,50);
    small.detached=true;CHECK(too_small.close()==Status::ok,51);

    // A backwards preview read is a preview-only clock fault. Subsequent
    // monotonic control work still completes without faulting the scheduler.
    Port clk;Owner clock_owner(clk,7,1,2,3,0,20000000,4,Owner::storage_bytes());
    CHECK(clock_owner.subscribe_preview(fixture_subscriber)==Status::ok && boot(clock_owner,clk) && render_frame(clock_owner,clk,first,0),52);
    const auto old_stats=clock_owner.pacing_stats();clk.now=999;
    CHECK(clock_owner.take_preview(fixture_subscriber,first,1000000).status()==Status::driver_fault && !clock_owner.terminal() && clock_owner.pacing_stats().completed==old_stats.completed,53);
    CHECK(render_frame(clock_owner,clk,first,20000) && clock_owner.pacing_stats().completed==old_stats.completed+1 && !clock_owner.terminal(),54);
    CHECK(clock_owner.take_preview(fixture_subscriber,first,1000000).status()==Status::driver_fault,55);
    clk.detached=true;CHECK(clock_owner.close()==Status::ok,56);

    // Direct coordinator proof envelope: the synthetic caller supplies finish
    // correlation explicitly; portable completion alone cannot publish.
    OutputCoordinator<3,1,true> c(7,1,0);
    auto send=[](TxToken,std::span<const FinalRgb8>) noexcept {return Status::ok;};
    CHECK(c.subscribe_preview(fixture_subscriber,0)==Status::ok && c.install_model(1,model,{0,303},0)==Status::ok,57);
    auto blackout=c.dispatch({},0,1000,send);
    CHECK(blackout.ok() && c.complete({*blackout.get(),Status::ok},{},0)==Status::ok && c.arm(first,0)==Status::ok,58);
    auto ct=c.poll(first,0);
    CHECK(ct.ok() && c.prepare(*ct.get(),first,fixture_red_codes,first,0)==Status::ok,59);
    auto frame=c.dispatch(first,0,10000,send);
    CHECK(frame.ok() && c.complete({*frame.get(),Status::ok},first,1000)==Status::ok && c.last_outcome()->counted,60);
    CHECK(c.take_preview(fixture_subscriber,first,1000,1000000).status()==Status::busy,61);
    c.confirm_preview_after_finish(*frame.get(),first,1000);
    c.confirm_preview_after_finish(*frame.get(),first,1000); // no second handoff
    auto c1=c.take_preview(fixture_subscriber,first,1000,1000000);
    CHECK(c1.ok() && c1.get()->completed==*frame.get() && color(*c1.get(),{100,0,0}),62);
    CHECK(c.take_preview(fixture_subscriber,first,1000,1000000).status()==Status::busy,63);
    auto ct2=c.poll(first,200000);
    CHECK(ct2.ok() && c.prepare(*ct2.get(),first,fixture_red_codes,first,200000)==Status::ok,64);
    auto frame2=c.dispatch(first,200000,10000,send);
    CHECK(frame2.ok() && c.complete({*frame2.get(),Status::ok},first,201000)==Status::ok,65);
    auto ct3=c.poll(first,220000); // another opportunity closes the handoff
    CHECK(ct3.ok(),66);
    c.confirm_preview_after_finish(*frame2.get(),first,220000);
    CHECK(c.take_preview(fixture_subscriber,first,220000,1000000).status()==Status::busy,67);
    CHECK(c.prepare(*ct3.get(),first,fixture_red_codes,first,220000)==Status::ok,68);
    auto frame3=c.dispatch(first,220000,10000,send);
    CHECK(frame3.ok() && c.complete({*frame3.get(),Status::ok},first,221000)==Status::ok,69);
    c.confirm_preview_after_finish(*frame3.get(),first,221000);
    // A normal, correlated completion after its pacing deadline but before
    // TX timeout is not counted. It must clear a prior pending preview even
    // while the live scene is still armed.
    auto ct4=c.poll(first,233334);
    CHECK(ct4.ok() && c.prepare(*ct4.get(),first,fixture_red_codes,first,233334)==Status::ok,70);
    auto frame4=c.dispatch(first,233334,100000,send);
    CHECK(frame4.ok() && c.complete({*frame4.get(),Status::ok},first,250001)==Status::ok && !c.last_outcome()->counted && c.armed(),71);
    c.confirm_preview_after_finish(*frame4.get(),first,250001);
    CHECK(c.take_preview(fixture_subscriber,first,250001,1000000).status()==Status::busy,72);
    // Idle service must remember an observed loss of admission even if A returns.
    Port idle; Owner observer(idle,7,1,2,3,0,20000000,4,Owner::storage_bytes());
    CHECK(observer.subscribe_preview(fixture_subscriber)==Status::ok && boot(observer,idle),73);
    CHECK(render_frame(observer,idle,first,0) && observer.service({})==Status::ok,74);
    CHECK(observer.take_preview(fixture_subscriber,first,1000000).status()==Status::busy && observer.armed(),75);
    CHECK(render_frame(observer,idle,first,200000) && observer.service(second)==Status::ok,76);
    CHECK(observer.take_preview(fixture_subscriber,first,1000000).status()==Status::busy && observer.armed(),77);
    CHECK(render_frame(observer,idle,first,400000) && observer.service(first)==Status::ok,78);
    CHECK(observer.take_preview(fixture_subscriber,first,1000000).ok() && !observer.terminal(),79);
    idle.detached=true; CHECK(observer.close()==Status::ok,80);
    Port rollback; Owner time_probe(rollback,7,1,2,3,0,20000000,4,Owner::storage_bytes());
    CHECK(time_probe.subscribe_preview(fixture_subscriber)==Status::ok && boot(time_probe,rollback),81);
    CHECK(render_frame(time_probe,rollback,first,0),82);
    rollback.now=2000;
    CHECK(time_probe.service(first)==Status::ok,83);
    rollback.now=1500;
    CHECK(time_probe.take_preview(fixture_subscriber,first,1000000).status()==Status::driver_fault,84);
    CHECK(render_frame(time_probe,rollback,first,200000) && !time_probe.terminal(),85);
    CHECK(time_probe.take_preview(fixture_subscriber,first,1000000).status()==Status::driver_fault,86);
    rollback.detached=true; CHECK(time_probe.close()==Status::ok,87);
    std::printf("87 groups; actual portable owner/coordinator preview handoff, post-clamp/modulated digital codes, pacing, lifecycle PASS; sizeof Owner=%zu Coordinator=%zu\n",Owner::storage_bytes(),sizeof(OutputCoordinator<3,1,true>));
}
