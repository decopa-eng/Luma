// Host-only paired microbenchmark. No clock/driver/device contract is implied.
#include "luma/render/power_governor.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <string_view>

namespace {
using luma::render::DutyRgb8;
using luma::render::PortBudget;
using luma::render::TotalBudget;
using G = luma::render::PowerGovernor<1000,2>;
constexpr std::uint64_t seed = 14695981039346656037ULL;
enum class Mode { estimate, unchanged, limited };
struct Observation { std::uint64_t digest{}; bool valid{}; };
struct Phase { std::uint64_t digest{}; std::uint64_t ns{}; bool valid{}; };

std::uint64_t mix(std::uint64_t h, std::uint64_t x) noexcept {
    return (h ^ x) * 1099511628211ULL;
}
std::uint64_t mix_pixel(std::uint64_t h, DutyRgb8 p) noexcept {
    return mix(mix(mix(h,p.r),p.g),p.b);
}
std::uint64_t digest(const G::Estimate& e) noexcept {
    return mix(mix(mix(mix(mix(seed,e.total_uA),e.port_uA[0]),e.port_uA[1]),e.ports),
               e.within_limits ? 1U : 0U);
}
// Keep measurement entry points out-of-line so the object/symbol/stack
// comparison retains both identical call sites and the actual estimator code.
[[gnu::noinline]] Observation observe_estimate(std::span<const DutyRgb8> f,
        std::span<const PortBudget> p, TotalBudget t) noexcept {
    const auto r=G::estimate(f,p,t);
    if (!r.ok()) return {};
    return {digest(*r.get()),r.get()->within_limits};
}
[[gnu::noinline]] Observation observe_limit(std::span<DutyRgb8> f,
        std::span<const PortBudget> p, TotalBudget t, bool limited) noexcept {
    const auto r=G::limit(f,p,t);
    if (!r.ok()) return {};
    const auto& out=*r.get();
    const bool valid=out.after.within_limits &&
        (limited ? out.scale_unorm16<65535U : out.scale_unorm16==65535U);
    return {mix(mix(mix_pixel(mix_pixel(digest(out.before),f.front()),f.back()),
                    digest(out.after)),out.scale_unorm16),valid};
}
std::uint32_t next(std::uint32_t& x) noexcept {
    x ^= x<<13U; x ^= x>>17U; x ^= x<<5U;
    return x;
}
DutyRgb8 pixel(std::uint32_t& x) noexcept {
    return {static_cast<std::uint8_t>(64U+next(x)%192U),
            static_cast<std::uint8_t>(64U+next(x)%192U),
            static_cast<std::uint8_t>(64U+next(x)%192U)};
}
Phase phase(std::uint32_t count, std::uint32_t ports, Mode mode,
            std::uint64_t iterations, bool verify_all_bytes) noexcept {
    std::array<DutyRgb8,1000> src{}, work{};
    std::uint32_t state=0x917ed1a3U;
    for (std::size_t i=0;i<count;++i) src[i]=pixel(state);
    const auto first=ports==1 ? count : count/2U;
    const bool limited=mode==Mode::limited;
    const auto port_cap=[limited](std::uint32_t n) noexcept {
        return limited ? n*12000U : UINT32_MAX;
    };
    const std::array model{
        PortBudget{first,100,18000,20000,16000,port_cap(first)},
        PortBudget{count-first,150,16000,22000,19000,port_cap(count-first)}};
    const auto active=std::span<const PortBudget>(model).first(ports);
    const TotalBudget total{100,limited?count*8000U+100U:UINT32_MAX};
    auto checksum=seed;
    const auto start=std::chrono::steady_clock::now();
    for (std::uint64_t i=0;i<iterations;++i) {
        src[static_cast<std::size_t>(i%count)]=pixel(state);
        Observation o{};
        if (mode==Mode::estimate) {
            o=observe_estimate(std::span<const DutyRgb8>(src).first(count),active,total);
        } else {
            // Same input restore for both variants. Included in paired timing.
            std::copy_n(src.begin(),count,work.begin());
            o=observe_limit(std::span(work).first(count),active,total,limited);
        }
        if (!o.valid) return {};
        checksum=mix(checksum,o.digest);
        if (verify_all_bytes) {
            const auto& frame=mode==Mode::estimate?src:work;
            for (std::size_t k=0;k<count;++k) checksum=mix_pixel(checksum,frame[k]);
        }
    }
    const auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now()-start).count();
    return {checksum,static_cast<std::uint64_t>(elapsed),true};
}
} // namespace

int main(int argc,char** argv) {
    if (argc>2) return 64;
    std::uint64_t pixel_ops=2000000U;
    if (argc==2) {
        char* end=nullptr;
        const auto v=std::strtoull(argv[1],&end,10);
        if (!end || *end!='\0' || end==argv[1] || v<100000U || v>20000000U) return 64;
        pixel_ops=static_cast<std::uint64_t>(v);
    }
    std::puts("pixels,ports,mode,iterations,elapsed_ns,timed_checksum,verify_checksum");
    for (const auto count : {1U,30U,150U,300U,1000U}) {
        for (const auto ports : {1U,2U}) {
            if (ports>count) continue;
            for (const auto mode : {Mode::estimate,Mode::unchanged,Mode::limited}) {
                // Verify every byte on 17 deterministic frames outside timing,
                // and validate/report digest on each timed frame.
                const auto verified=phase(count,ports,mode,17U,true);
                const auto n=std::max<std::uint64_t>(2000U,pixel_ops/count);
                const auto timed=phase(count,ports,mode,n,false);
                if (!verified.valid || !timed.valid || !timed.ns) return 1;
                const char* name=mode==Mode::estimate?"estimate":mode==Mode::unchanged?"unchanged":"limited";
                std::printf("%u,%u,%s,%llu,%llu,%llu,%llu\n",count,ports,name,
                    static_cast<unsigned long long>(n),static_cast<unsigned long long>(timed.ns),
                    static_cast<unsigned long long>(timed.digest),static_cast<unsigned long long>(verified.digest));
            }
        }
    }
}
