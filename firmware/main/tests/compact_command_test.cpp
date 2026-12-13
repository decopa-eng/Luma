#include "owner_command_admission.hpp"
#include <cstdio>
using namespace luma::contracts;
using namespace luma::app;
#define CHECK(c,n) do {if (!(c)) {std::fprintf(stderr,"assertion %d\n",n);return n;}} while(false)
constexpr bool same(const LightPatch& a,const LightPatch& b) noexcept {
    return a.power==b.power && a.brightness==b.brightness && a.color==b.color && a.effect==b.effect;
}
constexpr bool same_command(const OwnerCommand& a,const OwnerCommand& b) noexcept {
    return a.peer.transport==b.peer.transport && a.peer.principal==b.peer.principal && a.peer.session==b.peer.session &&
        a.operation==b.operation && a.epoch==b.epoch && a.expires_us==b.expires_us && a.revision==b.revision && same(a.patch,b.patch);
}
constexpr std::uint32_t next(std::uint32_t& state) noexcept {state=state*1664525U+1013904223U;return state;}
int main() {
    // All optional combinations, including engaged zero. Full 32-bit range
    // and invalid input are preserved, not silently normalized by storage.
    std::uint32_t rng=17;
    unsigned cases=0;
    for(unsigned n=0;n<4096;++n) for(unsigned mask=0;mask<16;++mask) {
        auto byte=[&]() noexcept {return static_cast<std::uint8_t>(next(rng)>>24);};
        auto word=[&]() noexcept {return static_cast<std::uint16_t>(next(rng)>>16);};
        auto rgb=[&]() noexcept {return Rgb8{byte(),byte(),byte()};};
        EffectSelection e{static_cast<EffectId>(byte()),byte(),rgb(),word(),next(rng)};
        e.layout.geometry=static_cast<Geometry>(byte());e.layout.size=byte();e.palette.size=byte();
        for(auto& r:e.layout.ranges) r={next(rng),next(rng),next(rng),(byte()&1U)!=0,(byte()&1U)!=0};
        for(auto& p:e.palette.stops) p={word(),rgb()};
        if (n&1U) {
            SegmentStyle second{static_cast<EffectId>(byte()),byte(),rgb(),rgb(),next(rng),word(),{}};
            second.palette.size=byte();
            for(auto& p:second.palette.stops) p={word(),rgb()};
            e.second_style=second;
        }
        LightPatch p{};
        if(mask&1U) p.power=static_cast<PowerIntent>(byte());
        if(mask&2U) p.brightness=byte();
        if(mask&4U) p.color=rgb();
        if(mask&8U) p.effect=e;
        const auto stored=CompactLightPatch(p);
        CHECK(same(stored.expand(),p),1);
        const OwnerCommand c{{static_cast<ControlTransport>(byte()),UINT64_MAX-next(rng),next(rng)},
            static_cast<CommandOperation>(byte()),UINT64_MAX-next(rng),next(rng),
            mask&1U?std::optional<std::uint64_t>{UINT64_MAX-next(rng)}:std::nullopt,p};
        CHECK(same_command(StoredOwnerCommand(c).expand(),c),2);++cases;
    }
    constexpr LightPatch zero{PowerIntent::off,0,Rgb8{},EffectSelection{}};
    CHECK(same(CompactLightPatch(zero).expand(),zero),3);
    CHECK(same(CompactLightPatch{}.expand(),LightPatch{}),4);
    OwnerCommand c{{ControlTransport::rest,1,2},CommandOperation::light,3,4,0,zero};
    const StoredOwnerCommand saved(c);c.patch={};c.revision.reset();
    CHECK(saved.expand().revision==0 && same(saved.expand().patch,zero),5);
    auto detached=saved.expand();detached.patch.effect->seed=8;
    CHECK(saved.expand().patch.effect->seed==0,6);
    // Compare a conservative fixed pool with equal worst-case capacity.
    // Six unique replay values + two unique HA queue values + one pending
    // value are simultaneously possible. No shared-value assumption.
    struct PoolSlot {EffectSelection value;std::uint64_t generation;std::uint16_t references;};
    struct PoolRef {std::uint64_t generation;std::uint16_t slot;};
    // Candidate independent style, not a product or wire schema. Separate
    // style per range would increase the copied value again before pooling.
    struct CandidateStyle {
        EffectId id;std::uint8_t schema;Rgb8 primary,end;
        std::uint16_t period;std::uint32_t seed;PaletteSelection palette;
    };
    struct CandidateScene {SegmentLayout layout;std::array<CandidateStyle,2> styles;};
    std::printf("candidate independent style=%zu scene=%zu bytes\n",sizeof(CandidateStyle),sizeof(CandidateScene));
    std::printf("compact: %u round trips, 6 groups; patch=%zu compact=%zu command=%zu stored=%zu pool_slot=%zu pool_ref=%zu\n",
        cases,sizeof(LightPatch),sizeof(CompactLightPatch),sizeof(OwnerCommand),sizeof(StoredOwnerCommand),sizeof(PoolSlot),sizeof(PoolRef));
}
