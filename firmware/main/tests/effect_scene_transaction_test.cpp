#include "runtime_root.hpp"
#include "local_consent_fixture.hpp"
#include <thread>
#include <cstdio>

using namespace luma::app;
using namespace luma::contracts;
using namespace luma::platform;
using namespace luma::render;
using namespace luma::resources;
#define CHECK(c,n) do { if (!(c)) {std::fprintf(stderr,"assertion %d\n",n);return n;} } while(false)
constexpr auto ok=Status::ok;
using Ingress=AudioIngress<2>;
struct Native {
    Ingress* context{};
    AudioCaptureToken current{};
    bool fail{},absence{};
    void (*during_start)(void*) noexcept {}; void* arg{};
    AudioCaptureToken stop{};
    unsigned starts{},stops{};
    bool stopped{},released{},readers_detached{},cutoff{},quiet{};
    unsigned quiet_calls{},quiet_fail_at{};
    Status start_audio(AudioCaptureToken t,Ingress& i) noexcept {
        current=t;context=&i;++starts;stopped=released=readers_detached=false;
        if (during_start) during_start(arg);
        return fail?Status::driver_fault:ok;
    }
    Status request_audio_stop(AudioCaptureToken t) noexcept {stop=t;++stops;return ok;}
    Status verify_audio_stopped(AudioCaptureToken t) noexcept {return t==stop&&stopped?ok:Status::busy;}
    Status verify_audio_released(AudioCaptureToken t) noexcept {return t==stop&&released?ok:Status::busy;}
    Status verify_audio_readers_detached(AudioCaptureToken t) noexcept {
        if(t!=stop || !readers_detached) return Status::busy;
        context=nullptr;return ok;
    }
    Status verify_audio_unbound(ReservationHandle,AudioCaptureToken t) noexcept {
        return absence && t!=current?ok:Status::busy;
    }
    Status request_cutoff(std::uint64_t) noexcept {cutoff=true;return ok;}
    Status verify_cutoff(std::uint64_t) noexcept {return cutoff?ok:Status::busy;}
    Status verify_quiescent(std::uint64_t) noexcept {++quiet_calls;return quiet && quiet_calls!=quiet_fail_at?ok:Status::busy;}
    Status verify_worker_idle(std::uint64_t) noexcept {return ok;}
};
struct Backend {
    TxToken tx{},stop{};
    std::uint64_t now{};
    unsigned starts{},stops{},detaches{};
    std::array<std::uint32_t,3> grb{};
    std::size_t bit_count{};
    bool final{},ack{},stopped{},detached{},released{},fail_register{};
    unsigned registrations{};
    Status register_callbacks(std::uint64_t) noexcept {++registrations;return fail_register?Status::driver_fault:ok;}
    bool resources_ready() const noexcept {return true;}
    std::uint64_t now_us() const noexcept {return now;}
    std::uint64_t idle_low_us() const noexcept {return 350;}
    std::uint32_t resolution_hz() const noexcept {return 20000000;}
    Status start(TxToken t) noexcept {tx=t;++starts;final=ack=false;grb={};bit_count=0;return ok;}
    ChunkHandoff push(TxToken t,std::span<const WireSymbol> words,bool last) noexcept {
        if(t!=tx || (bit_count==0 && (words.size()!=48 || last)) ||
            (bit_count==48 && (words.size()!=25 || !last)) || bit_count>48) return {Status::invalid,0};
        const auto timing=ws2812_v5_timing(20000000);
        for(std::size_t i=0;i<words.size() && bit_count<72;++i,++bit_count) {
            auto& pixel=grb[bit_count/24];pixel=(pixel<<1)|(words[i]==timing.get()->one?1U:0U);
        }
        final=last;return {ok,words.size()};
    }
    Status request_stop(TxToken t) noexcept {stop=t;++stops;return ok;}
    Status verify_stop(TxToken t) noexcept {return t==stop&&stopped?ok:Status::busy;}
    Status verify_completion(TxToken t) noexcept {return t==tx&&final&&ack?ok:Status::busy;}
    Status request_detach(std::uint64_t) noexcept {++detaches;return ok;}
    Status verify_detached(std::uint64_t) noexcept {return detached?ok:Status::busy;}
    Status verify_unbound(ReservationHandle,std::uint64_t) noexcept {return Status::busy;}
    Status verify_released(std::uint64_t) noexcept {return released?ok:Status::busy;}
};
using Parent=ReservationLedger<4>;
struct Auth {
    bool live{true},allow_all{};
    bool permits(const OwnerCommand& c) noexcept {return live && (allow_all || (c.peer.principal==1 && c.peer.session==10));}
};
// Actual aligned allocation in host only. Native allocator is not qualified.
// Deallocate observes the still-held parent credit before freeing storage.
struct Allocator {
    Parent& budget;
    bool fail{},held_on_free{};
    unsigned allocs{},frees{};
    void* allocate(std::size_t bytes,std::size_t alignment) noexcept {
        ++allocs;return fail?nullptr: ::operator new(bytes,std::align_val_t{alignment},std::nothrow);
    }
    void deallocate(void* p,std::size_t,std::size_t alignment) noexcept {
        held_on_free=budget.used().bytes!=0 && budget.used().cycles!=0;
        ++frees;::operator delete(p,std::align_val_t{alignment});
    }
};
using Root=RuntimeRoot<3,1,48,4,2,2,6,2,4,2,Backend,Native,test::Verifier,Auth,Allocator,Parent>;
using Endpoint=Root::TransportEndpoint;
template<class E> concept LeaksControl=requires(E& e) {e.dispatch();};
template<class E> concept LeaksLocal=requires(E& e) {e.prepare_local(1,1);};
template<class E> concept LeaksNative=requires(E& e) {e.deliver(NativeOutputEvent{});};
template<class E> concept LeaksRender=requires(E& e) {e.render_frame();};
template<class R> concept RawPixels=requires(R& r,std::span<const FinalRgb8> p) {r.prepare(p);};
static_assert(!LeaksControl<Endpoint> && !LeaksLocal<Endpoint> && !LeaksNative<Endpoint> && !LeaksRender<Endpoint> && !RawPixels<Root>);
static_assert(!std::is_constructible_v<Endpoint,Root&,std::uint64_t,CommandPeer>);
static_assert(!std::is_copy_constructible_v<Root> && !std::is_move_constructible_v<Root>);
constexpr ResourceCredits cap{20000,100};
constexpr std::array<PortBudget,1> model{{{3,1,255,255,255,3000}}};
constexpr Root::Config cfg{cap,{100,20},{20,5},{40,10},100,20,1,2,20000000,200000,1000,100000,100000,100000,1,255,{255,0,0}};
constexpr auto rest=ControlTransport::rest, ha=ControlTransport::home_assistant, ws=ControlTransport::websocket;
constexpr LightPatch on{PowerIntent::on,{},{}}, off{PowerIntent::off,{},{}};
constexpr EffectSelection gradient{EffectId::gradient,1,{0,0,255}}, green{EffectId::gradient,1,{0,255,0}}, solid{};
constexpr LightPatch gradient_patch{{},{},{},gradient}, green_patch{{},{},{},green}, solid_patch{{},{},{},solid};
constexpr std::array<std::uint32_t,3> black{}, red{0x00ff00,0x00ff00,0x00ff00}, ramp{0x00ff00,0x007f80,0x0000ff}, green_ramp{0x00ff00,0x807f00,0xff0000};
struct Fixture {
    Parent budget{91,cap}; RuntimeDomain domain{6};Backend b;Native n;test::Verifier verifier;Auth auth;Allocator alloc{budget};
    Root root{b,n,verifier,auth,alloc,budget,domain};
    Status start(Root::Config c=cfg) noexcept {return root.start(c,model,{0,3000});}
    OwnerCommand cmd(ControlTransport t,LightPatch p,std::optional<std::uint64_t> rev={}) const noexcept {
        return {{t,1,10},CommandOperation::light,root.epoch(),b.now+90000,rev,p};
    }
    OwnerCommand mute(ControlTransport t) const noexcept {return {{t,1,10},CommandOperation::mic_mute,root.epoch(),b.now+90000,{}, {}};}
    bool finish() noexcept {
        for(unsigned i=0;i<2;++i) if(root.deliver({b.tx,NativeEventKind::refill,48})!=ok || root.step()!=ok) return false;
        b.ack=true;return root.deliver({b.tx,NativeEventKind::completion,0})==ok && root.step()==ok;
    }
    void proofs() noexcept {b.stopped=b.detached=b.released=n.stopped=n.released=n.readers_detached=n.quiet=true;}
};
int main() {
    // All byte encodings of the version and ID, independent contract oracle.
    for (unsigned id=0;id<256;++id) for(unsigned version=0;version<256;++version) {
        const auto e=EffectSelection{static_cast<EffectId>(id),static_cast<std::uint8_t>(version),{}};
        CHECK(validate_effect(e)==(version==1 && (id==1 || id==2)?ok:Status::unsupported),1);
    }
    CHECK(validate_effect({EffectId::solid,1,{1,0,0}})==Status::invalid,2);
    Fixture f;CHECK(f.start()==ok && f.root.step()==ok && f.finish() && f.b.grb==black,3);
    auto rest_ep=f.root.endpoint({rest,1,10}), ws_ep=f.root.endpoint({ws,1,10}), ha_ep=f.root.endpoint({ha,1,10});
    CHECK(rest_ep && ws_ep && ha_ep,4);
    auto invalid=f.cmd(rest,gradient_patch,0);invalid.patch.effect->schema=2;
    CHECK(rest_ep->submit(invalid,1).status==Status::unsupported && f.root.intent()->stamp.revision==0,5);
    invalid=f.cmd(rest,solid_patch,0);invalid.patch.effect->end_color={1,0,0};
    CHECK(rest_ep->submit(invalid,1).status==Status::invalid,6);
    auto mute=f.mute(rest);mute.patch.effect=gradient;
    CHECK(rest_ep->submit(mute,1).status==Status::invalid && f.n.stops==0,7);
    auto select=f.cmd(rest,gradient_patch,0);
    CHECK(rest_ep->submit(select,1).recorded && !f.root.intent()->requested_on,8);
    auto replay=select;replay.peer.transport=ws;
    CHECK(ws_ep->submit(replay,1).duplicate,9);
    replay.patch.effect=green;CHECK(ws_ep->submit(replay,1).status==Status::conflict,10);
    replay.patch.effect=solid;CHECK(ws_ep->submit(replay,1).status==Status::conflict,11);
    CHECK(f.root.dispatch()==ok && f.root.intent()->effect==gradient && f.root.intent()->stamp.revision==1,12);
    CHECK(f.root.commit_scene(0)==ok && !f.root.live() && f.root.render_frame()==Status::conflict && f.n.starts==0,13);
    CHECK(ha_ep->submit(f.cmd(ha,on),0).status==ok && f.root.dispatch()==ok && f.root.commit_scene(255)==ok,14);
    f.b.now=3;CHECK(f.root.render_frame()==ok && f.root.step()==ok && f.finish() && f.b.grb==ramp,15);
    const auto first=*f.root.live();
    // Rejected replacement is historical old scene, despite a newer intent.
    CHECK(ha_ep->submit(f.cmd(ha,green_patch),0).status==ok && f.root.dispatch()==ok && f.root.intent()->effect==green,16);
    f.auth.live=false;CHECK(f.root.commit_scene(255)==Status::unauthorized && f.root.live()==first,17);f.auth.live=true;
    f.b.now=16667;CHECK(f.root.render_frame()==ok && f.root.step()==ok && f.finish() && f.b.grb==ramp,18);
    // Retry at TX-free boundary, with same desired effect, no auto replay.
    f.b.now=33334;CHECK(f.root.render_frame()==ok && f.root.step()==ok,19);
    CHECK(ha_ep->submit(f.cmd(ha,green_patch),0).status==ok && f.root.dispatch()==ok && f.root.commit_scene(255)==Status::busy,20);
    CHECK(f.finish() && f.b.grb==ramp && f.root.commit_scene(255)==ok && f.root.live()->scene!=first.scene,21);
    f.b.now=50000;CHECK(f.root.render_frame()==ok && f.root.step()==ok && f.finish() && f.b.grb==green_ramp,22);
    auto rev=f.root.intent()->stamp.revision;
    CHECK(ha_ep->submit(f.cmd(ha,green_patch),0).status==ok && f.root.dispatch()==ok && f.root.intent()->stamp.revision==rev && f.root.commit_scene(255)==ok,23);
    // OFF fences the queued effect patch and invalidates a READY frame.
    f.b.now=66667;CHECK(f.root.render_frame()==ok && ha_ep->submit(f.cmd(ha,solid_patch),0).status==ok,24);
    CHECK(ha_ep->submit(f.cmd(ha,off),0).status==ok && f.root.dispatch()==Status::conflict && !f.root.live(),25);
    CHECK(f.root.step()==ok && f.finish() && f.b.grb==black && f.root.intent()->effect==green,26);
    CHECK(ha_ep->submit(f.cmd(ha,solid_patch),0).status==ok && f.root.dispatch()==ok && f.root.commit_scene(0)==ok && !f.root.intent()->requested_on && !f.root.live(),27);
    CHECK(ha_ep->submit(f.cmd(ha,on),0).status==ok && f.root.dispatch()==ok && f.root.commit_scene(255)==ok,28);
    f.b.now=83334;CHECK(f.root.render_frame()==ok && f.root.step()==ok && f.finish() && f.b.grb==red && f.n.starts==0,29);
    CHECK(f.alloc.allocs==1 && f.alloc.frees==0 && f.root.begin_retire(100000)==ok,30);f.proofs();CHECK(f.root.retire_step()==ok && f.alloc.held_on_free && f.budget.used()==ResourceCredits{},31);
    // Enough room for replacement intent, NOT old+new scene credits.
    Fixture peak;auto tight=cfg;auto cost=Root::resident(tight);CHECK(cost.ok(),32);
    tight.envelope={cost.get()->bytes+80U,100};
    CHECK(peak.start(tight)==ok && peak.root.step()==ok && peak.finish(),33);
    auto ep=peak.root.endpoint({ha,1,10});CHECK(ep && ep->submit(peak.cmd(ha,on),0).status==ok && peak.root.dispatch()==ok && peak.root.commit_scene(255)==ok,34);
    auto old=*peak.root.live();
    CHECK(ep->submit(peak.cmd(ha,gradient_patch),0).status==ok && peak.root.dispatch()==ok && peak.root.commit_scene(255)==Status::resource_limit && peak.root.live()==old,35);
    peak.b.now=3;CHECK(peak.root.render_frame()==ok && peak.root.step()==ok && peak.finish() && peak.b.grb==red,36);
    CHECK(peak.root.begin_retire(100000)==ok,37);peak.proofs();CHECK(peak.root.retire_step()==ok && peak.alloc.held_on_free && peak.budget.used()==ResourceCredits{},38);
    std::printf("effect transaction: 65536 ID/schema cases, 38 groups; graph3=%zu B, selection=%zu B, patch=%zu B, prepared=%zu B\n",Root::graph_bytes(),sizeof(EffectSelection),sizeof(LightPatch),sizeof(luma::effects::PreparedBasicEffect));
}
