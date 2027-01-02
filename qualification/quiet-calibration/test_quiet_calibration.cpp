#include "quiet_calibration.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace luma::qualification::quiet;
using luma::contracts::Status;
#define CHECK(c,n) do { if (!(c)) { std::fprintf(stderr,"assertion %d\n",n); return n; } } while(false)

constexpr std::uint64_t start = 10000;
constexpr std::uint64_t hop_us = 10667;
constexpr Grant grant{3,7,20000000,true};
constexpr Policy policy{30000,2000000,15000,20000,180,1000,1600,250,150,20,1200};

constexpr Observation observation(std::uint32_t i, std::uint16_t rms=100,
                                  std::uint16_t peak=120, std::uint16_t clipped=0,
                                  std::uint64_t base=start, std::uint64_t dt=hop_us) noexcept {
    return {{grant.epoch, std::uint64_t{i}*luma::contracts::audio_hop,
             base+(std::uint64_t{i}+1U)*dt},rms,peak,clipped};
}
static_assert(!std::is_copy_constructible_v<Calibration> && !std::is_move_constructible_v<Calibration>);
static_assert(Calibration::max_observations == 512);

int main() {
    // Independent exact rank oracle over valid synthetic stationary levels.
    unsigned windows=0, observations=0;
    std::uint32_t seed=0x8c9701abU;
    for (unsigned trial=0; trial<256; ++trial) {
        auto p=policy;
        if ((trial&1U)!=0) p.window_us=5000000;
        Calibration c(p,grant,start);
        std::array<std::uint16_t,Calibration::max_observations> values{};
        std::size_t n=0;
        std::uint64_t last=0;
        for (std::uint32_t i=0; i<512; ++i) {
            seed ^= seed<<13U; seed ^= seed>>17U; seed ^= seed<<5U;
            const auto level=static_cast<std::uint16_t>(80U+seed%41U);
            auto o=observation(i,level,200);
            // Startup levels are intentionally excluded, including raw clips.
            if (o.stamp.end_us-start<p.warmup_us) {o.rms=1500;o.peak=2000;o.clipped=1;}
            CHECK(c.observe(o,grant,o.stamp.end_us)==Status::ok, 1);
            last=o.stamp.end_us;
            if (last-start>=p.warmup_us) values[n++]=level;
            if (c.ready()) break;
        }
        CHECK(c.ready() && n>=p.min_count, 2);
        std::sort(values.begin(), values.begin()+static_cast<std::ptrdiff_t>(n));
        auto oracle=[&](unsigned percent){return values[(percent*n+99U)/100U-1U];};
        auto r=c.finish(grant,last);
        CHECK(r.ok() && r.get()->count==n && r.get()->p20==oracle(20) &&
              r.get()->p50==oracle(50) && r.get()->p90==oracle(90) &&
              r.get()->floor_q15==oracle(90)+p.floor_margin &&
              r.get()->epoch==grant.epoch && r.get()->session==grant.session &&
              r.get()->last_end_us==last &&
              last-r.get()->first_end_us>=p.window_us, 3);
        CHECK(!c.ready() && c.fault()==Fault::consumed &&
              !c.finish(grant,last).ok(), 4);
        ++windows; observations+=static_cast<unsigned>(n);
    }

    // Bad policy and absent/replaced/expired consent fail closed.
    auto p=policy;p.window_us=1999999;
    Calibration bad(p,grant,start);
    CHECK(bad.fault()==Fault::policy && !bad.finish(grant,start).ok(),5);
    auto no=grant;no.consent=false;
    Calibration denial(policy,no,start);
    CHECK(denial.fault()==Fault::consent,6);
    Calibration revoke(policy,grant,start);
    auto o=observation(0);
    CHECK(revoke.observe(o,no,o.stamp.end_us)==Status::unauthorized &&
          revoke.fault()==Fault::consent && !revoke.finish(grant,o.stamp.end_us).ok(),7);
    Calibration swap(policy,grant,start);
    auto other=grant;++other.session;
    CHECK(swap.observe(o,other,o.stamp.end_us)==Status::unauthorized,8);
    Calibration expire(policy,grant,start);
    CHECK(expire.observe(o,grant,grant.expires_us)==Status::unauthorized,9);
    Calibration cancel(policy,grant,start);
    cancel.cancel();
    CHECK(cancel.fault()==Fault::consent && cancel.observe(o,grant,o.stamp.end_us)==Status::unauthorized,10);

    // Causal aggregate checks, freshness and continuity.
    Calibration wrong_epoch(policy,grant,start);
    auto malformed=o;++malformed.stamp.epoch;
    CHECK(wrong_epoch.observe(malformed,grant,o.stamp.end_us)==Status::invalid,11);
    Calibration stale(policy,grant,start);
    CHECK(stale.observe(o,grant,o.stamp.end_us+policy.max_age_us)==Status::invalid,12);
    Calibration duplicate(policy,grant,start);
    CHECK(duplicate.observe(o,grant,o.stamp.end_us)==Status::ok &&
          duplicate.observe(o,grant,o.stamp.end_us)==Status::conflict && duplicate.fault()==Fault::gap,13);
    Calibration lost(policy,grant,start);
    CHECK(lost.observe(o,grant,o.stamp.end_us)==Status::ok,14);
    auto g=observation(2);g.stamp.end_us=o.stamp.end_us+hop_us;
    CHECK(lost.observe(g,grant,g.stamp.end_us)==Status::conflict && lost.fault()==Fault::gap,15);
    Calibration jump(policy,grant,start);
    CHECK(jump.observe(o,grant,o.stamp.end_us)==Status::ok,16);
    g=observation(1);g.stamp.end_us=o.stamp.end_us+policy.max_gap_us+1U;
    CHECK(jump.observe(g,grant,g.stamp.end_us)==Status::conflict && jump.fault()==Fault::gap,17);
    Calibration reverse(policy,grant,start);
    CHECK(reverse.observe(o,grant,o.stamp.end_us+1U)==Status::ok &&
          reverse.observe(observation(1),grant,o.stamp.end_us)==Status::timeout &&
          reverse.fault()==Fault::time,18);
    Calibration invalid_level(policy,grant,start);
    malformed=o;malformed.rms=200;malformed.peak=100;
    CHECK(invalid_level.observe(malformed,grant,o.stamp.end_us)==Status::invalid,19);
    Calibration future(policy,grant,start);
    CHECK(future.observe(o,grant,o.stamp.end_us-1U)==Status::invalid,20);

    auto immediate=policy;immediate.warmup_us=0;
    Calibration clip(immediate,grant,start);
    malformed=o;malformed.clipped=1;
    CHECK(clip.observe(malformed,grant,o.stamp.end_us)==Status::conflict && clip.fault()==Fault::clipped,21);
    Calibration loud(immediate,grant,start);
    malformed=o;malformed.rms=1001;malformed.peak=1400;
    CHECK(loud.observe(malformed,grant,o.stamp.end_us)==Status::conflict && loud.fault()==Fault::quiet,22);
    Calibration peak(immediate,grant,start);
    malformed=o;malformed.peak=1601;
    CHECK(peak.observe(malformed,grant,o.stamp.end_us)==Status::conflict && peak.fault()==Fault::quiet,23);
    Calibration capacity(immediate,grant,start);
    for (std::uint32_t i=0;i<512;++i) {
        auto x=observation(i,100,120,0,start,1);
        CHECK(capacity.observe(x,grant,x.stamp.end_us)==Status::ok,24);
    }
    auto x=observation(512,100,120,0,start,1);
    CHECK(capacity.observe(x,grant,x.stamp.end_us)==Status::resource_limit && capacity.fault()==Fault::capacity,25);

    Calibration early(immediate,grant,start);
    CHECK(!early.finish(grant,start).ok() && early.fault()==Fault::incomplete,26);
    // All these windows use synthetic level aggregates only.
    for (unsigned kind=0;kind<5;++kind) {
        auto q=immediate;
        if(kind==1) {q.max_spread=1000;q.max_half_mean_delta=40;}
        if(kind==2) q.floor_limit=110;
        Calibration c(q,grant,start);
        std::uint64_t last=0;
        for (std::uint32_t i=0;i<512;++i) {
            const auto level=static_cast<std::uint16_t>(
                kind==0 ? (i%2U?500U:100U) :
                kind==1 ? (i<94U?100U:300U) : 100U);
            auto f=observation(i,level,600);
            CHECK(c.observe(f,grant,f.stamp.end_us)==Status::ok,27);
            last=f.stamp.end_us;
            if(c.ready()) break;
        }
        CHECK(c.ready(),28);
        auto live=grant;if(kind==3) live.consent=false;
        const auto now=kind==4?last+q.max_age_us:last;
        auto res=c.finish(live,now);
        constexpr std::array<Fault,5> faults{Fault::unstable,Fault::unstable,Fault::floor_bound,Fault::consent,Fault::time};
        CHECK(!res.ok() && c.fault()==faults[kind] && !c.ready(),29);
    }
    // Near uint64_t maximum: no deadline addition overflow.
    const auto max=std::numeric_limits<std::uint64_t>::max();
    auto last_grant=grant;last_grant.expires_us=max;
    Calibration high(immediate,last_grant,max-100000);
    auto near=observation(0,100,120,0,max-100000);
    CHECK(high.observe(near,last_grant,near.stamp.end_us)==Status::ok,30);
    std::printf("quiet calibration candidate: %u windows, %u aggregate observations, 30 groups PASS\n",windows,observations);
}

