#include "qualification_core.hpp"
#include "runtime_root.hpp"
#include "luma/contracts/preset_catalog.hpp"
#include "luma/effects/basic_effects.hpp"
#include "luma/render/power_governor.hpp"
#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include <span>

static_assert(__cplusplus == 202002L, "qualification must use C++20");
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(__cpp_rtti) || defined(__GXX_RTTI)
#error "qualification requires exceptions and RTTI disabled"
#endif

namespace luma::app::qualification {
using namespace contracts;

ScenePreset reference_scene() noexcept {
    ScenePreset scene{231,{255,0,0},{EffectId::gradient,1,{0,0,255}}};
    scene.effect.layout={Geometry::strip,2,{{{3,117,7,true,true},{141,159,8,true,false}}}};
    scene.effect.second_style=SegmentStyle{EffectId::noise,1,{0,255,0},{0,0,255},42,100,{}};
    return scene;
}

Result<ProbeReport> run(ReferenceTarget target,std::span<const std::uint8_t> encoded,
        std::uint64_t elapsed_us) noexcept {
    using R=Result<ProbeReport>;
    using Catalog=PresetCatalog<3>;
    using Governor=render::PowerGovernor<pixels,1>;
    auto device=DeviceCapabilities::reference(target);
    if (!device.ok()) return R::failure(device.status());
    // Do not turn an inventory into a GPIO/admission grant.
    if (device.get()->qualified_pins() || device.get()->nominal().flash_bytes!=4194304U)
        return R::failure(Status::conflict);
    auto catalog=Catalog::empty(); // ephemeral fixture only, never recovery
    auto id=Catalog::create(catalog,encoded,pixels);
    if (!id.ok()) return R::failure(id.status());
    auto scene=Catalog::lookup(catalog,*id.get(),pixels);
    if (!scene.ok()) return R::failure(scene.status());
    const auto patch=scene.get()->patch();
    if (patch.power || !patch.brightness || !*patch.brightness) return R::failure(Status::conflict);
    auto prepared=effects::PreparedBasicEffect::prepare_scene(scene.get()->effect,pixels,scene.get()->color);
    if (!prepared.ok()) return R::failure(prepared.status());
    std::array<FinalRgb8,pixels> frame{};
    const auto brightness=static_cast<std::uint16_t>(std::uint32_t{scene.get()->brightness}*257U);
    const auto rendered=prepared.get()->render_scene(frame.size(),[&](std::size_t i,domain::LinearRgb16 p) noexcept {
        const auto scaled=domain::scale(p,brightness);
        frame[i]={domain::quantize_linear(scaled.r),domain::quantize_linear(scaled.g),domain::quantize_linear(scaled.b)};
    },elapsed_us);
    if (rendered!=Status::ok) return R::failure(rendered);
    // Deliberately artificial coefficients: no board, PSU or strip claim.
    constexpr std::array ports{render::PortBudget{pixels,100,20000,20000,20000,1000000}};
    constexpr render::TotalBudget total{5000,900000};
    auto limited=Governor::limit(frame,ports,total);
    if (!limited.ok()) return R::failure(limited.status());
    if (!limited.get()->after.within_limits) return R::failure(Status::driver_fault);
    // Deterministic non-cryptographic checksum of actual limited bytes.
    std::uint64_t checksum=14695981039346656037ULL;
    for (auto p:frame) for (auto byte:{p.r,p.g,p.b}) checksum=(checksum^byte)*1099511628211ULL;
    return R::success(ProbeReport{checksum,limited.get()->after.total_uA,*id.get(),pixels,limited.get()->scale_unorm16});
}

namespace {
// Scope-local deny-only test adapters. No SDK, network, GPIO, heap,
// actual time, callback registration or physical release proof. Each logical
// clock read is counted separately; any other adapter call is unexpected.
using Parent=resources::ReservationLedger<4>;
using Credits=resources::ResourceCredits;
using Handle=resources::ReservationHandle;
using Ingress=AudioIngress<2>;

struct DenyBackend {
    mutable std::uint32_t clock_reads{}, denied_calls{};
    [[nodiscard]] std::uint64_t now_us() const noexcept {++clock_reads;return 100;}
    [[nodiscard]] Status deny() const noexcept {++denied_calls;return Status::driver_fault;}
    [[nodiscard]] bool resources_ready() const noexcept {++denied_calls;return false;}
    [[nodiscard]] std::uint64_t idle_low_us() const noexcept {++denied_calls;return 0;}
    [[nodiscard]] std::uint32_t resolution_hz() const noexcept {++denied_calls;return 0;}
    Status register_callbacks(std::uint64_t) noexcept {return deny();}
    Status start(TxToken) noexcept {return deny();}
    platform::ChunkHandoff push(TxToken,std::span<const platform::WireSymbol>,bool) noexcept {
        return {deny(),0};
    }
    Status request_stop(TxToken) noexcept {return deny();}
    Status verify_completion(TxToken) noexcept {return deny();}
    Status verify_stop(TxToken) noexcept {return deny();}
    Status request_detach(std::uint64_t) noexcept {return deny();}
    Status verify_detached(std::uint64_t) noexcept {return deny();}
    Status verify_unbound(Handle,std::uint64_t) noexcept {return deny();}
    Status verify_released(std::uint64_t) noexcept {return deny();}
};
struct DenyNative {
    std::uint32_t calls{};
    Status deny() noexcept {++calls;return Status::driver_fault;}
    Status start_audio(AudioCaptureToken,Ingress&) noexcept {return deny();}
    Status request_audio_stop(AudioCaptureToken) noexcept {return deny();}
    Status verify_audio_stopped(AudioCaptureToken) noexcept {return deny();}
    Status verify_audio_released(AudioCaptureToken) noexcept {return deny();}
    Status verify_audio_readers_detached(AudioCaptureToken) noexcept {return deny();}
    Status verify_audio_unbound(Handle,AudioCaptureToken) noexcept {return deny();}
    Status request_cutoff(std::uint64_t) noexcept {return deny();}
    Status verify_cutoff(std::uint64_t) noexcept {return deny();}
    Status verify_quiescent(std::uint64_t) noexcept {return deny();}
    Status verify_worker_idle(std::uint64_t) noexcept {return deny();}
};
struct DenyAuth {
    std::uint32_t calls{};
    bool permits(const OwnerCommand&) noexcept {++calls;return false;}
};
struct DenyVerifier {
    std::uint32_t calls{};
    template<class Proof>
    bool verify_local_consent(const Proof&,LocalConsentScope) noexcept {++calls;return false;}
    bool still_authorized(LocalConsentScope) noexcept {++calls;return false;}
};
struct DenyAllocator {
    Parent& budget;
    const Credits expected;
    const std::size_t graph_bytes;
    std::uint32_t refusals{}, deallocations{};
    bool exact_charges{true};
    void* allocate(std::size_t bytes,std::size_t alignment) noexcept {
        ++refusals;
        exact_charges=exact_charges && budget.used()==expected && bytes==graph_bytes &&
            alignment && (alignment&(alignment-1U))==0;
        return nullptr;
    }
    void deallocate(void*,std::size_t,std::size_t) noexcept {++deallocations;}
};
using ProbeRoot=RuntimeRoot<1,1,48,4,2,2,6,2,4,2,DenyBackend,DenyNative,DenyVerifier,DenyAuth,DenyAllocator,Parent>;
static_assert(ProbeRoot::graph_bytes()>0 && ProbeRoot::graph_bytes()<=UINT32_MAX);
} // namespace

Result<CompositionProbeReport> run_composition_probe() noexcept {
    using R=Result<CompositionProbeReport>;
    // Synthetic one-pixel host-sized graph and logical disjoint owner masks.
    // Masks are contract lease identities, never GPIO selections or qualified
    // physical resource claims. No graph is constructed (allocator denies all).
    ProbeRoot::Config cfg{};
    cfg.capture={100,20};cfg.intent={20,5};cfg.scene={40,10};
    cfg.external_bytes=37;cfg.resident_cycles=100;cfg.led_mask=1;cfg.mic_mask=2;
    cfg.hz=20000000;cfg.gap=200000;cfg.tx_timeout=1000;cfg.command_ttl=100000;
    cfg.scene_ttl=100000;cfg.local_ttl=100000;cfg.model_generation=1;cfg.brightness=100;
    cfg.color={100,200,255};
    const auto resident=ProbeRoot::resident(cfg);
    if (!resident.ok()) return R::failure(resident.status());
    const auto graph_bytes=static_cast<std::uint32_t>(ProbeRoot::graph_bytes());
    std::uint32_t bytes{};
    if (!checked_add(graph_bytes,cfg.external_bytes,bytes) ||
        *resident.get()!=Credits{bytes,cfg.resident_cycles}) return R::failure(Status::driver_fault);
    cfg.envelope=*resident.get();
    Parent parent{91,cfg.envelope};
    RuntimeDomain domain{6};DenyBackend backend;DenyNative native;DenyVerifier verifier;DenyAuth auth;
    DenyAllocator allocator{parent,cfg.envelope,ProbeRoot::graph_bytes()};
    ProbeRoot first{backend,native,verifier,auth,allocator,parent,domain};
    ProbeRoot second{backend,native,verifier,auth,allocator,parent,domain};
    constexpr std::array<render::PortBudget,1> model{{{1,1,255,255,255,1000}}};
    constexpr render::TotalBudget total{0,1000};
    const auto clean=[&]() noexcept {
        return !first.occupied() && !second.occupied() && !first.epoch() && !second.epoch() &&
            !first.endpoint({ControlTransport::rest,1,1}) && !second.endpoint({ControlTransport::mqtt,1,1}) &&
            !first.local_endpoint(1) && !second.local_endpoint(1) && parent.used()==Credits{} &&
            !backend.denied_calls && !native.calls && !auth.calls && !verifier.calls &&
            !allocator.deallocations && allocator.exact_charges;
    };
    const auto invalid=first.start(ProbeRoot::Config{},model,total);
    if (invalid!=Status::invalid || !clean() || backend.clock_reads || allocator.refusals)
        return R::failure(Status::driver_fault);
    auto undersized=cfg;--undersized.envelope.bytes;
    const auto limited=first.start(undersized,model,total);
    if (limited!=Status::resource_limit || !clean() || backend.clock_reads || allocator.refusals)
        return R::failure(Status::driver_fault);
    const auto refused=first.start(cfg,model,total);
    if (refused!=Status::resource_limit || !clean() || backend.clock_reads!=1 || allocator.refusals!=1)
        return R::failure(Status::driver_fault);
    // Reuse the same parent ledger and stable domain with a distinct root:
    // the first denial must have returned both the charge and domain slot.
    const auto retried=second.start(cfg,model,total);
    if (retried!=Status::resource_limit || !clean() || backend.clock_reads!=2 || allocator.refusals!=2)
        return R::failure(Status::driver_fault);
    return R::success(CompositionProbeReport{graph_bytes,resident.get()->bytes,resident.get()->cycles,
        backend.clock_reads,allocator.refusals,backend.denied_calls+native.calls,
        auth.calls+verifier.calls,allocator.deallocations,allocator.exact_charges,
        invalid,limited,refused,retried});
}

namespace {
// Test-only synchronous adapters. No SDK calls, native context, task, pin,
// timer or wire emission. The backend accepts ONLY one fully black memory
// frame, and all retirement facts are explicitly synthetic test state.
constexpr std::size_t probe_arena_bytes=8192;
struct MemoryBackend {
    std::uint64_t epoch{}, detach_epoch{};
    TxToken tx{};
    std::uint32_t registrations{}, starts{}, black_frames{}, symbols{};
    bool final{}, completion{}, detach_allowed{};
    [[nodiscard]] std::uint64_t now_us() const noexcept {return 100;}
    [[nodiscard]] bool resources_ready() const noexcept {return epoch && !detach_epoch;}
    [[nodiscard]] std::uint64_t idle_low_us() const noexcept {return 350;}
    [[nodiscard]] std::uint32_t resolution_hz() const noexcept {return 20000000;}
    Status register_callbacks(std::uint64_t e) noexcept {
        if (!e || e<=epoch || (epoch && !detach_allowed)) return Status::conflict;
        epoch=e;detach_epoch=0;detach_allowed=final=completion=false;tx={};
        ++registrations;return Status::ok;
    }
    Status start(TxToken t) noexcept {
        if (!resources_ready() || t.epoch!=epoch || tx.sequence || t.slot!=3 || !t.sequence)
            return Status::conflict;
        tx=t;++starts;return Status::ok;
    }
    platform::ChunkHandoff push(TxToken t,std::span<const platform::WireSymbol> words,bool last) noexcept {
        constexpr auto timing=platform::ws2812_v5_timing(20000000);
        // No admitted color is permitted in this fixture, even as memory.
        if (t!=tx || final || !last || words.size()!=25 || !timing.ok() ||
            words.back()!=timing.get()->reset) return {Status::invalid,0};
        for (auto word:words.first(24)) if (word!=timing.get()->zero) return {Status::invalid,0};
        final=true;++black_frames;symbols+=25;return {Status::ok,words.size()};
    }
    [[nodiscard]] Status verify_completion(TxToken t) noexcept {
        return t==tx && final && completion?Status::ok:Status::busy;
    }
    // A fully completed black frame is expected. Any attempted TX stop
    // indicates an unexpected or ambiguous path; never manufacture its ACK.
    Status request_stop(TxToken) noexcept {return Status::driver_fault;}
    Status verify_stop(TxToken) noexcept {return Status::busy;}
    Status request_detach(std::uint64_t e) noexcept {
        if (e!=epoch || detach_epoch || !completion) return Status::conflict;
        detach_epoch=e;return Status::ok;
    }
    Status verify_detached(std::uint64_t e) noexcept {
        return e==epoch && e==detach_epoch && detach_allowed?Status::ok:Status::busy;
    }
    Status verify_released(std::uint64_t e) noexcept {return verify_detached(e);}
    Status verify_unbound(Handle,std::uint64_t) noexcept {return Status::busy;}
};
struct MemoryNative {
    AudioCaptureToken absence_request{};
    std::uint64_t cutoff_epoch{};
    std::uint32_t audio_starts{},absence_requests{};
    bool release_allowed{};
    Status start_audio(AudioCaptureToken,Ingress&) noexcept {++audio_starts;return Status::driver_fault;}
    Status request_audio_stop(AudioCaptureToken t) noexcept {
        if (!t.runtime_epoch || t.runtime_epoch!=cutoff_epoch || t.capture_epoch) return Status::driver_fault;
        absence_request=t;++absence_requests;return Status::ok;
    }
    Status verify_audio_stopped(AudioCaptureToken t) noexcept {
        return t==absence_request && t.runtime_epoch && !t.capture_epoch && !audio_starts &&
            release_allowed?Status::ok:Status::busy;
    }
    Status verify_audio_released(AudioCaptureToken t) noexcept {return verify_audio_stopped(t);}
    Status verify_audio_readers_detached(AudioCaptureToken t) noexcept {return verify_audio_stopped(t);}
    Status verify_audio_unbound(Handle,AudioCaptureToken) noexcept {return Status::busy;}
    Status request_cutoff(std::uint64_t e) noexcept {
        if (!e || e<=cutoff_epoch) return Status::conflict;
        cutoff_epoch=e;release_allowed=false;return Status::ok;
    }
    Status verify_cutoff(std::uint64_t e) noexcept {
        return e==cutoff_epoch && release_allowed?Status::ok:Status::busy;
    }
    Status verify_quiescent(std::uint64_t e) noexcept {return verify_cutoff(e);}
    Status verify_worker_idle(std::uint64_t e) noexcept {return verify_cutoff(e);}
};
struct MemoryAllocator {
    Parent& budget;
    const Credits expected;
    alignas(std::max_align_t) std::array<std::byte,probe_arena_bytes> bytes{};
    std::size_t size{}, alignment{};
    std::uint32_t constructions{},destructions{};
    bool allocated{},exact_charges{true};
    void* allocate(std::size_t n,std::size_t a) noexcept {
        exact_charges=exact_charges && budget.used()==expected;
        if (!exact_charges || allocated || !n || n>bytes.size() || !a || (a&(a-1U)) ||
            a>alignof(std::max_align_t) || reinterpret_cast<std::uintptr_t>(bytes.data())%a ||
            (size && (n!=size || a!=alignment))) return nullptr;
        allocated=true;size=n;alignment=a;++constructions;return bytes.data();
    }
    void deallocate(void* p,std::size_t n,std::size_t a) noexcept {
        // This callback runs only after RuntimeRoot destroyed Graph. Check
        // that its charge has not been returned prematurely.
        exact_charges=exact_charges && budget.used()==expected && allocated &&
            p==bytes.data() && n==size && a==alignment;
        if (!exact_charges) return; // keep the fixture quarantined on failure
        ++destructions;allocated=false;
        for (auto& byte:bytes) byte=std::byte{};
    }
};
using ConstructedRoot=RuntimeRoot<1,1,48,4,2,2,6,2,4,2,MemoryBackend,MemoryNative,
    DenyVerifier,DenyAuth,MemoryAllocator,Parent>;
static_assert(ConstructedRoot::graph_bytes()<=probe_arena_bytes);
static_assert(sizeof(ConstructedRoot::Config)<=256);
struct ConstructedFixture {
    Parent parent;RuntimeDomain domain{6};MemoryBackend backend;MemoryNative native;
    DenyVerifier verifier;DenyAuth auth;MemoryAllocator allocator;
    ConstructedRoot first,duplicate;
    explicit ConstructedFixture(Credits cap) noexcept
        : parent(92,cap),allocator{parent,cap},first(backend,native,verifier,auth,allocator,parent,domain),
          duplicate(backend,native,verifier,auth,allocator,parent,domain) {}
};
// The entire fixture (including root objects, ledger and 8KiB arena) stays
// in static storage, not app_main's stack. On any unexpected status retain
// all references/lifetimes in place and deny reuse, never destroy a live
// graph. This is qualification-only quarantine, not product recovery.
static_assert(sizeof(ConstructedFixture)<=12288);
} // namespace

Result<ConstructedProbeReport> run_constructed_probe() noexcept {
    using R=Result<ConstructedProbeReport>;
    // Explicit lifetime in raw static storage: an unexpected result must
    // not register any process-exit destructor for an occupied fixture.
    alignas(ConstructedFixture) static std::array<std::byte,sizeof(ConstructedFixture)> storage{};
    static ConstructedFixture* retained{};
    // One serialized synthetic owner; reject concurrent/reentrant access to
    // the static fixture. The flag is not a native detach/completion proof.
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
    static std::atomic<std::uint32_t> active{0};
    if (active.exchange(1,std::memory_order_acquire)) return R::failure(Status::busy);
    struct Exit {std::atomic<std::uint32_t>& flag;~Exit() {flag.store(0,std::memory_order_release);}} exit{active};
    if (retained) return R::failure(Status::conflict);
    ConstructedRoot::Config cfg{};
    cfg.capture={100,20};cfg.intent={20,5};cfg.scene={40,10};
    cfg.external_bytes=37;cfg.resident_cycles=100;cfg.led_mask=1;cfg.mic_mask=2;
    cfg.hz=20000000;cfg.gap=200000;cfg.tx_timeout=1000;cfg.command_ttl=100000;
    cfg.scene_ttl=100000;cfg.local_ttl=100000;cfg.model_generation=1;cfg.brightness=100;
    cfg.color={100,200,255};
    const auto resident=ConstructedRoot::resident(cfg);
    if (!resident.ok() || resident.get()->bytes!=ConstructedRoot::graph_bytes()+37U)
        return R::failure(Status::driver_fault);
    cfg.envelope=*resident.get();
    retained=std::construct_at(reinterpret_cast<ConstructedFixture*>(storage.data()),cfg.envelope);
    auto& f=*retained;
    auto& root=f.first;
    constexpr std::array<render::PortBudget,1> model{{{1,1,255,255,255,1000}}};
    constexpr render::TotalBudget total{0,1000};
    constexpr CommandPeer peer{ControlTransport::rest,1,10};
    const auto charged=[&]() noexcept {
        return root.occupied() && f.allocator.allocated && f.allocator.exact_charges &&
            f.parent.used()==cfg.envelope && f.allocator.size==ConstructedRoot::graph_bytes() &&
            f.allocator.alignment!=0;
    };
    const auto start=[&]() noexcept {
        return root.start(cfg,model,total)==Status::ok && charged() && root.epoch() &&
            root.intent() && !root.intent()->requested_on;
    };
    const auto black_frame=[&]() noexcept {
        if (root.step()!=Status::ok || root.deliver({f.backend.tx,platform::NativeEventKind::refill,48})!=Status::ok ||
            root.step()!=Status::ok || !f.backend.final) return false;
        f.backend.completion=true;
        return root.deliver({f.backend.tx,platform::NativeEventKind::completion,0})==Status::ok && root.step()==Status::ok;
    };
    std::uint32_t blocked_retirements{},duplicate_rejections{},stale_rejections{};
    const auto rejected=[](Status status,std::uint32_t& count) noexcept {
        if (status!=Status::conflict) return false;
        ++count;return true;
    };
    const auto blocked=[&](std::uint32_t destroyed) noexcept {
        if (root.retire_step()!=Status::busy || !charged() || f.allocator.destructions!=destroyed) return false;
        ++blocked_retirements;return true;
    };
    const auto retired=[&]() noexcept {
        // No physical release inference: switch only this synthetic backend's
        // test facts after an actual blocked retirement poll.
        f.backend.detach_allowed=f.native.release_allowed=true;
        return root.retire_step()==Status::ok && !root.occupied() && !root.epoch() &&
            !f.allocator.allocated && f.allocator.exact_charges && f.parent.used()==Credits{} &&
            !root.endpoint(peer) && !root.local_endpoint(1);
    };
    if (!start() || f.allocator.constructions!=1 || f.backend.registrations!=1)
        return R::failure(Status::driver_fault);
    const auto old_epoch=root.epoch();
    const auto old_endpoint=root.endpoint(peer);
    const auto old_local=root.local_endpoint(1);
    if (!old_endpoint || !old_local || root.endpoint({ControlTransport::rest,0,10}))
        return R::failure(Status::driver_fault);
    // These deliberately unauthenticated commands must be denied before any
    // graph mutation. They are not the separate authenticated-mic policy test.
    const OwnerCommand mic{peer,CommandOperation::mic_enable,old_epoch,1000,{},{}};
    const OwnerCommand on{peer,CommandOperation::light,old_epoch,1000,root.intent()->stamp.revision,
        {PowerIntent::on,{},{}}};
    if (old_endpoint->submit(mic,1).status!=Status::unauthorized ||
        old_endpoint->submit(on,2).status!=Status::unauthorized || f.auth.calls!=2 || f.native.audio_starts ||
        !root.intent() || root.intent()->requested_on || !black_frame())
        return R::failure(Status::driver_fault);
    const auto old_tx=f.backend.tx;
    if (!rejected(root.start(cfg,model,total),duplicate_rejections) ||
        !rejected(f.duplicate.start(cfg,model,total),duplicate_rejections) || f.duplicate.occupied() ||
        f.allocator.constructions!=1 || !charged())
        return R::failure(Status::driver_fault);
    if (root.begin_retire(100000)!=Status::ok || root.endpoint(peer) ||
        !rejected(root.deliver({old_tx,platform::NativeEventKind::completion,0}),stale_rejections) ||
        !blocked(0))
        return R::failure(Status::driver_fault);
    // Native-side acknowledgements alone cannot release the output lease.
    f.native.release_allowed=true;
    if (!blocked(0)) return R::failure(Status::driver_fault);
    if (!retired() || f.allocator.destructions!=1 || !start() || root.epoch()<=old_epoch ||
        f.allocator.constructions!=2 || f.backend.registrations!=2)
        return R::failure(Status::driver_fault);
    // Same stable root, new graph/epoch, identical static storage. The old
    // endpoint and old callback value cannot reach the newly installed graph.
    if (!rejected(old_endpoint->submit(mic,2).status,stale_rejections) ||
        !rejected(old_local->prepare(2).status(),stale_rejections) ||
        !rejected(root.deliver({old_tx,platform::NativeEventKind::completion,0}),stale_rejections) ||
        !black_frame() || root.begin_retire(100000)!=Status::ok ||
        !blocked(1))
        return R::failure(Status::driver_fault);
    // Output detachment alone cannot release the native-side absence/cutoff.
    f.backend.detach_allowed=true;
    if (!blocked(1)) return R::failure(Status::driver_fault);
    if (!retired() || f.allocator.destructions!=2 || f.backend.starts!=2 ||
        f.backend.black_frames!=2 || f.backend.symbols!=50 || f.native.absence_requests!=2 ||
        f.native.audio_starts || f.verifier.calls || f.auth.calls!=2 || blocked_retirements!=4 || duplicate_rejections!=2 || stale_rejections!=4)
        return R::failure(Status::driver_fault);
    const ConstructedProbeReport report{
        static_cast<std::uint32_t>(f.allocator.size),cfg.envelope.bytes,static_cast<std::uint32_t>(probe_arena_bytes),
        static_cast<std::uint32_t>(sizeof(storage)),static_cast<std::uint32_t>(f.allocator.alignment),
        f.allocator.constructions,f.allocator.destructions,f.backend.black_frames,f.backend.symbols,
        blocked_retirements,duplicate_rejections,stale_rejections,f.native.audio_starts,f.auth.calls,f.allocator.exact_charges};
    std::destroy_at(retained); // only after all graph destruction and charge checks passed
    retained=nullptr;
    return R::success(ConstructedProbeReport{report});
}
} // namespace luma::app::qualification
