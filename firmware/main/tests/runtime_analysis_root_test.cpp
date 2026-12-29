// Host-only: actual portable reference Analysis inside RuntimeRoot.
// The fake native port feeds deterministic synthetic words; no device or
// ESP-DSP vendor function is called. Retire proof is explicit fixture state.
#include "runtime_root.hpp"
#include "local_consent_fixture.hpp"
#include "luma/audio_dsp/reference_fft.hpp"
#include <cstdio>
#include <cstddef>
namespace audio_dsp=luma::audio_dsp;

using namespace luma::app;
using namespace luma::contracts;
using namespace luma::platform;
using namespace luma::render;
using namespace luma::resources;
#define CHECK(c,n) do { if (!(c)) {std::fprintf(stderr,"assertion %d\n",n);return n;} } while(false)
constexpr auto ok=Status::ok;
struct ObservedReference {
    inline static unsigned constructed{},destroyed{},closed{},pushed{};
    inline static bool fail{};
    audio_dsp::SpectralWindow<audio_dsp::ReferenceFft512> value;
    ObservedReference() noexcept {++constructed;}
    ~ObservedReference() noexcept {++destroyed;}
    ObservedReference(const ObservedReference&)=delete;
    ObservedReference& operator=(const ObservedReference&)=delete;
    [[nodiscard]] Result<AudioWindowFeatures> push(const AudioBlock& block) noexcept {
        ++pushed;
        if (fail) return Result<AudioWindowFeatures>::failure(Status::driver_fault);
        return value.push(block);
    }
    void close() noexcept {++closed;value.close();}
};
template<class Ingress>
struct Native {
    Ingress* context{};
    AudioCaptureToken current{},stop{};
    unsigned starts{},stops{};
    bool stopped{},released{},readers{},cutoff{},quiet{};
    Status start_audio(AudioCaptureToken t,Ingress& i) noexcept {
        current=t;context=&i;++starts;stopped=released=readers=false;return ok;
    }
    Status request_audio_stop(AudioCaptureToken t) noexcept {stop=t;++stops;return ok;}
    Status verify_audio_stopped(AudioCaptureToken t) noexcept {return t==stop&&stopped?ok:Status::busy;}
    Status verify_audio_released(AudioCaptureToken t) noexcept {return t==stop&&released?ok:Status::busy;}
    Status verify_audio_readers_detached(AudioCaptureToken t) noexcept {
        if (t!=stop || !readers) return Status::busy;
        context=nullptr;return ok;
    }
    Status verify_audio_unbound(ReservationHandle,AudioCaptureToken t) noexcept {return t!=current?ok:Status::busy;}
    Status request_cutoff(std::uint64_t) noexcept {cutoff=true;return ok;}
    Status verify_cutoff(std::uint64_t) noexcept {return cutoff?ok:Status::busy;}
    Status verify_quiescent(std::uint64_t) noexcept {return quiet?ok:Status::busy;}
    Status verify_worker_idle(std::uint64_t) noexcept {return quiet?ok:Status::busy;}
};
struct Backend {
    TxToken tx{};
    std::uint64_t now{};
    unsigned registrations{},frames{};
    bool final{},ack{},detached{},released{};
    Status register_callbacks(std::uint64_t) noexcept {++registrations;return ok;}
    bool resources_ready() const noexcept {return true;}
    std::uint64_t now_us() const noexcept {return now;}
    std::uint64_t idle_low_us() const noexcept {return 350;}
    std::uint32_t resolution_hz() const noexcept {return 20000000;}
    Status start(TxToken t) noexcept {tx=t;final=ack=false;return ok;}
    ChunkHandoff push(TxToken t,std::span<const WireSymbol> words,bool last) noexcept {
        const auto timing=ws2812_v5_timing(20000000);
        if (t!=tx || words.size()!=25 || !last || words.back()!=timing.get()->reset) return {Status::invalid,0};
        for (auto word:words.first(24)) if (word!=timing.get()->zero) return {Status::invalid,0};
        final=last;++frames;return {ok,words.size()};
    }
    Status request_stop(TxToken) noexcept {return Status::driver_fault;}
    Status verify_stop(TxToken) noexcept {return Status::busy;}
    Status verify_completion(TxToken t) noexcept {return t==tx&&final&&ack?ok:Status::busy;}
    Status request_detach(std::uint64_t) noexcept {return ok;}
    Status verify_detached(std::uint64_t) noexcept {return detached?ok:Status::busy;}
    Status verify_unbound(ReservationHandle,std::uint64_t) noexcept {return Status::busy;}
    Status verify_released(std::uint64_t) noexcept {return released?ok:Status::busy;}
};
using Parent=ReservationLedger<4>;
constexpr ResourceCredits envelope{24000,100};
struct Auth { bool permits(const OwnerCommand&) noexcept {return false;} };
struct Allocator {
    Parent& budget;
    alignas(std::max_align_t) std::array<std::byte,24000> storage{};
    std::size_t bytes{};
    unsigned allocs{},frees{};
    bool live{},held_on_free{};
    void* allocate(std::size_t n,std::size_t a) noexcept {
        if (live || n>storage.size() || !a || a>alignof(std::max_align_t) ||
            reinterpret_cast<std::uintptr_t>(storage.data())%a || budget.used()!=envelope) return nullptr;
        bytes=n;live=true;++allocs;return storage.data();
    }
    void deallocate(void* p,std::size_t n,std::size_t a) noexcept {
        if (p!=storage.data() || n!=bytes || !a || !live) return;
        held_on_free=budget.used()==envelope;live=false;++frees;
    }
};
using AnalysisIngress=AudioIngress<2,ObservedReference>;
using Root=RuntimeRoot<1,1,48,4,2,2,6,2,4,2,Backend,Native<AnalysisIngress>,test::Verifier,Auth,Allocator,Parent,false,ObservedReference>;
using DefaultNative=Native<AudioIngress<2>>;
using DefaultRoot=RuntimeRoot<1,1,48,4,2,2,6,2,4,2,Backend,DefaultNative,test::Verifier,Auth,Allocator,Parent>;
using ExplicitDefault=RuntimeRoot<1,1,48,4,2,2,6,2,4,2,Backend,DefaultNative,test::Verifier,Auth,Allocator,Parent,false,audio_dsp::StreamWindow>;
static_assert(std::is_same_v<DefaultRoot,ExplicitDefault>);
static_assert(Root::graph_bytes()>=DefaultRoot::graph_bytes()+sizeof(audio_dsp::FftWorkspace));

int main() {
    Parent budget{91,envelope};RuntimeDomain domain{6};Backend b;Native<AnalysisIngress> n;
    test::Verifier verifier;Auth auth;Allocator alloc{budget};
    Root root{b,n,verifier,auth,alloc,budget,domain};
    constexpr std::array<PortBudget,1> model{{{1,1,255,255,255,1000}}};
    constexpr Root::Config cfg{envelope,{100,20},{20,5},{40,10},100,20,1,2,20000000,200000,1000,100000,100000,100000,1,100,{100,200,255}};
    const auto cost=Root::resident(cfg);
    CHECK(cost.ok() && cost.get()->bytes==Root::graph_bytes()+cfg.external_bytes,1);
    auto under=cfg;under.envelope.bytes=cost.get()->bytes-1;
    CHECK(root.start(under,model,{0,1000})==Status::resource_limit && !root.occupied() &&
          budget.used()==ResourceCredits{} && !alloc.allocs && !b.registrations,2);
    CHECK(root.start(cfg,model,{0,1000})==ok && alloc.bytes==Root::graph_bytes() && budget.used()==envelope &&
          ObservedReference::constructed==0,3);
    CHECK(root.step()==ok && root.deliver({b.tx,NativeEventKind::refill,48})==ok && root.step()==ok,4);
    b.ack=true;CHECK(root.deliver({b.tx,NativeEventKind::completion,0})==ok && root.step()==ok && b.frames==1,5);
    const auto local=root.local_endpoint(1);CHECK(local && !n.context,6);
    auto first=local->prepare(1);CHECK(first.ok() && !ObservedReference::constructed,7);
    CHECK(local->start(test::Proof{*first.get(),true})==ok && n.context && n.starts==1 &&
          ObservedReference::constructed==1 && ObservedReference::destroyed==0,8);
    const auto initial=n.current;
    std::array<std::uint32_t,audio_hop> words{};
    for (std::size_t i=0;i<words.size();++i) words[i]=i%16U<8U?0x20000000U:0xe0000000U;
    b.now=1;CHECK(n.context->publish(initial,0,1,words)==ok && root.step()==ok &&
          n.context->stream_snapshot(initial,1,100).status()==Status::conflict,9);
    b.now=2;CHECK(n.context->publish(initial,256,2,words)==ok && root.step()==ok,10);
    const auto spectrum=n.context->stream_snapshot(initial,2,100);
    CHECK(spectrum.ok() && spectrum.get()->spectrum.valid && spectrum.get()->spectrum.total>0 &&
          spectrum.get()->spectrum.mid>0 && spectrum.get()->stamp==(AudioStamp{initial.capture_epoch,0,2}) &&
          ObservedReference::pushed==2,11);
    CHECK(!root.intent()->requested_on && b.frames==1 && budget.used()==envelope,12);
    CHECK(local->mute()==ok && n.stops==1 && n.context &&
          n.context->stream_snapshot(initial,2,100).status()==Status::conflict,13);
    n.stopped=n.released=true;
    CHECK(root.step()==ok && n.context && local->prepare(2).status()==Status::busy &&
          !ObservedReference::destroyed && budget.used()==envelope,14);
    n.readers=true;CHECK(root.step()==ok && !n.context && ObservedReference::destroyed==1 &&
          ObservedReference::closed>0 && budget.used()==envelope,15);
    auto next=local->prepare(2);CHECK(next.ok() && next.get()->token.capture_epoch>initial.capture_epoch,16);
    CHECK(local->start(test::Proof{*next.get(),true})==ok && n.context && n.starts==2 &&
          ObservedReference::constructed==2,17);
    const auto fresh=n.current;
    CHECK(n.context->publish(initial,0,3,words)==Status::conflict &&
          n.context->stream_snapshot(initial,3,100).status()==Status::conflict,18);
    b.now=3;CHECK(n.context->publish(fresh,0,3,words)==ok && root.step()==ok &&
          n.context->stream_snapshot(fresh,3,100).status()==Status::conflict,19);
    ObservedReference::fail=true;
    b.now=4;CHECK(n.context->publish(fresh,256,4,words)==ok,20);
    (void)root.step();
    CHECK(n.stops==2 && n.context && !n.context->healthy() &&
          n.context->stream_snapshot(fresh,4,100).status()==Status::conflict &&
          ObservedReference::destroyed==1 && budget.used()==envelope,21);
    n.stopped=n.released=true;CHECK(root.step()==ok && n.context && ObservedReference::destroyed==1,22);
    n.readers=true;CHECK(root.step()==ok && !n.context && ObservedReference::destroyed==2 &&
          ObservedReference::pushed==4 && budget.used()==envelope,23);
    CHECK(root.begin_retire(100000)==ok,24);
    b.detached=b.released=n.quiet=true;CHECK(root.retire_step()==ok && !root.occupied() &&
          budget.used()==ResourceCredits{} && alloc.held_on_free && alloc.allocs==1 && alloc.frees==1,25);
    std::printf("25 host reference-analysis lifecycle assertions; default graph=%zu opted-in graph=%zu bytes; constructions=%u destructions=%u pushes=%u closes=%u; synthetic black frames=%u\n",
          DefaultRoot::graph_bytes(),Root::graph_bytes(),ObservedReference::constructed,
          ObservedReference::destroyed,ObservedReference::pushed,ObservedReference::closed,b.frames);
}
