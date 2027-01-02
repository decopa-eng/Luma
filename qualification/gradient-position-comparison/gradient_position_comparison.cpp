#include "luma/effects/basic_effects.hpp"
#include <chrono>
#include <cstdio>
#include <string_view>

using namespace luma::contracts;
using namespace luma::domain;
using namespace luma::effects;

#define CHECK(c,n) do {if (!(c)) {std::fprintf(stderr,"assertion %d\n",n);return n;}} while(false)

constexpr std::uint16_t reference_position(std::uint32_t index,std::uint32_t denominator) noexcept {
    if (!denominator) return 0;
    return static_cast<std::uint16_t>((std::uint64_t{index}*65535U+denominator/2U)/denominator);
}
constexpr std::uint32_t reference_groups(std::uint32_t n,std::uint32_t group) noexcept {
    return static_cast<std::uint32_t>((std::uint64_t{n}+group-1U)/group);
}
constexpr auto reference_index(std::uint32_t offset,std::uint32_t n,std::uint32_t group,
        bool reverse,bool mirror) noexcept {
    const auto groups=reference_groups(n,group);
    auto index=offset/group;
    if (reverse) index=groups-1U-index;
    if (mirror && index>groups-1U-index) index=groups-1U-index;
    return index;
}
constexpr std::uint32_t reference_denominator(std::uint32_t n,std::uint32_t group,bool mirror) noexcept {
    const auto groups=reference_groups(n,group);
    return static_cast<std::uint32_t>(mirror?(std::uint64_t{groups}+1U)/2U:groups)-1U;
}
constexpr std::array ramp{PaletteStop{0,{0,65535,0}},PaletteStop{65535,{65535,0,65535}}};
constexpr std::array multi{PaletteStop{0,{55,49003,333}},PaletteStop{17,{65535,111,13000}},
    PaletteStop{32769,{23563,2977,62111}},PaletteStop{65535,{31,58299,9910}}};
constexpr auto ramp_palette=Palette::create(ramp);
constexpr auto multi_palette=Palette::create(multi);
static_assert(ramp_palette.ok() && multi_palette.ok());
LinearRgb16 reference_color(std::uint16_t position,bool multicolor) noexcept {
    if (!multicolor) return {position,static_cast<std::uint16_t>(65535U-position),position};
    std::size_t i=1;
    while (position>multi[i].position) ++i;
    const auto& a=multi[i-1U];const auto& b=multi[i];
    const auto d=std::uint32_t{b.position}-a.position;
    const auto x=std::uint32_t{position}-a.position;
    const auto c=[&](std::uint16_t u,std::uint16_t v) noexcept {
        return static_cast<std::uint16_t>((std::uint64_t{u}*(d-x)+std::uint64_t{v}*x+d/2U)/d);
    };
    return {c(a.color.r,b.color.r),c(a.color.g,b.color.g),c(a.color.b,b.color.b)};
}
std::uint64_t digest(std::uint64_t h,std::uint32_t i,LinearRgb16 c) noexcept {
    return (h*1099511628211ULL)^((std::uint64_t{c.r}<<32)|(std::uint64_t{c.g}<<16)|c.b)^i;
}

#ifdef LUMA_CANDIDATE
// Separate arithmetic witness: bounded walks from both endpoints, then exact
// inverse walks. No billions-of-pixels allocation or physical capability claim.
int recurrence() {
    std::uint64_t observations=0;
    const auto check=[&](std::uint32_t d) noexcept {
        const auto steps=d<70000U?d:70000U;
        for(bool high:{false,true}) {
            luma::domain::detail::AdjacentUnorm16 cursor(d,high);
            auto index=high?d:0U;
            for(std::uint32_t i=0;i<=steps;++i) {
                if(cursor.value()!=reference_position(index,d)) return false;
                ++observations;
                if(i!=steps) {
                    if(high) {cursor.retreat();--index;}
                    else {cursor.advance();++index;}
                }
            }
            for(std::uint32_t i=0;i<steps;++i) {
                if(high) {cursor.advance();++index;}
                else {cursor.retreat();--index;}
                if(cursor.value()!=reference_position(index,d)) return false;
                ++observations;
            }
        }
        return true;
    };
    for(std::uint32_t d=0;d<=256;++d) CHECK(check(d),40);
    for(std::uint32_t d:{257U,511U,1023U,65534U,65535U,65536U,65537U,65538U,
            131071U,1048575U,65535000U,UINT32_MAX/2U,UINT32_MAX-2U,UINT32_MAX-1U})
        CHECK(check(d),40);
    std::printf("recurrence: %llu exact directed coordinate observations\n",static_cast<unsigned long long>(observations));
    return 0;
}
#endif

int verify() {
#ifdef LUMA_CANDIDATE
    if (auto code=recurrence();code!=0) return code;
#endif
    std::uint64_t frames=0,pixels=0,h=1469598103934665603ULL;
    const auto render=[&](std::uint32_t n,std::uint32_t group,bool reverse,bool mirror,
            bool multicolor) noexcept {
        auto m=StripMapping::create(Geometry::strip,n+5U,5,n,group,reverse,mirror);
        if (!m.ok()) return false;
        auto e=PreparedBasicEffect::prepare("candidate-gradient",1,*m.get(),
            multicolor?*multi_palette.get():*ramp_palette.get());
        if(!e.ok()) return false;
        std::uint32_t next=0;bool exact=true;
        const auto d=reference_denominator(n,group,mirror);
        const auto status=e.get()->render_each(n,[&](std::size_t i,LinearRgb16 c) noexcept {
            if(i!=next || next>=n) {exact=false;return;}
            const auto index=reference_index(next,n,group,reverse,mirror);
            if(c!=reference_color(reference_position(index,d),multicolor)) exact=false;
            h=digest(h,next,c);++next;
        });
        if(status!=Status::ok || !exact || next!=n) return false;
        unsigned writes=0;
        if(e.get()->render_each(n-1U,[&](std::size_t,LinearRgb16) noexcept {++writes;})!=Status::invalid || writes)
            return false;
        ++frames;pixels+=n;
        return true;
    };
    CHECK(StripMapping::create(Geometry::strip,0,0,0,1,false,false).status()==Status::invalid,1);
    CHECK(StripMapping::create(Geometry::strip,1,0,0,1,false,false).status()==Status::invalid,2);
    CHECK(StripMapping::create(Geometry::strip,1,0,1,0,false,false).status()==Status::invalid,3);
    // Includes one group, both parity centers, every partial final group and
    // all four reverse/mirror combinations, with nonzero physical start.
    for(std::uint32_t n=1;n<=96;++n) for(std::uint32_t group=1;group<=n;++group)
        for(bool reverse:{false,true}) for(bool mirror:{false,true})
            CHECK(render(n,group,reverse,mirror,false),5);
    for(std::uint32_t n:{100U,150U,300U,1000U,65535U,65536U,65537U,65538U})
        for(std::uint32_t group:{1U,3U,7U,n}) for(bool reverse:{false,true}) for(bool mirror:{false,true})
            CHECK(render(n,group,reverse,mirror,true),6);
    // Extreme admitted physical capacities without rendering billions of
    // pixels: bounded run-count visits with actual partial groups and offsets.
    std::uint64_t extreme_runs=0;
    for(std::uint32_t start:{0U,19U,UINT32_MAX-3U})
        for(std::uint32_t group_selector:{1U,2U,3U,5U,8U})
            for(bool reverse:{false,true}) for(bool mirror:{false,true}) {
                const auto n=UINT32_MAX-start;
                const auto group=n/group_selector+(n%group_selector?1U:0U);
                auto m=StripMapping::create(Geometry::strip,UINT32_MAX,start,n,group,reverse,mirror);
                CHECK(m.ok(),7);
                std::uint32_t seen=0; bool exact=true;
                const auto d=reference_denominator(n,group,mirror);
                const auto observe=[&](std::uint32_t offset,std::uint32_t length,std::uint16_t pos) noexcept {
                    if(offset!=seen || seen>=n || length==0 || length>n-seen) {exact=false;return;}
                    const auto expected=group<n-seen?group:n-seen;
                    if(length!=expected || pos!=reference_position(reference_index(seen,n,group,reverse,mirror),d)) exact=false;
                    seen+=length;++extreme_runs;
                    h=(h*1099511628211ULL)^offset^length^pos;
                };
#ifdef LUMA_CANDIDATE
                m.get()->for_each_normalized_run(observe);
#else
                m.get()->for_each_run([&](std::uint32_t offset,std::uint32_t length,std::uint32_t index) noexcept {
                    observe(offset,length,reference_position(index,d));
                });
#endif
                CHECK(exact && seen==n,8);
            }
    // Shared digest excludes candidate-only arithmetic observations.
    std::printf("verify frames=%llu pixels=%llu extreme_runs=%llu hash=%016llx mapping=%zu prepared=%zu\n",
        static_cast<unsigned long long>(frames),static_cast<unsigned long long>(pixels),
        static_cast<unsigned long long>(extreme_runs),static_cast<unsigned long long>(h),
        sizeof(StripMapping),sizeof(PreparedBasicEffect));
    return 0;
}

int benchmark() {
    constexpr unsigned frames=2500;
    for (std::uint32_t n:{100U,150U,300U,1000U})
        for (std::uint32_t group:{1U,4U,17U,n})
            for (unsigned flags:{0U,1U,2U,3U}) {
                auto m=StripMapping::create(Geometry::strip,n,0,n,group,(flags&1U)!=0,(flags&2U)!=0);
                CHECK(m.ok(),20);
                auto e=PreparedBasicEffect::prepare("candidate-gradient",1,*m.get(),*multi_palette.get());
                CHECK(e.ok(),21);
                auto h=1469598103934665603ULL;
                const auto begin=std::chrono::steady_clock::now();
                for (unsigned i=0;i<frames;++i) {
                    h^=i;
                    CHECK(e.get()->render_each(n,[&](std::size_t index,LinearRgb16 c) noexcept {
                        h=digest(h,static_cast<std::uint32_t>(index),c);
                    })==Status::ok,22);
                }
                const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-begin).count();
                std::printf("bench n=%u group=%u flags=%u frames=%u ns=%lld hash=%016llx\n",
                    n,group,flags,frames,static_cast<long long>(ns),static_cast<unsigned long long>(h));
            }
    return 0;
}

int main(int argc,char** argv) {
    return argc==2 && std::string_view(argv[1])=="--benchmark"?benchmark():verify();
}
