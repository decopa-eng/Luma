#include <diagnostic_snapshot.hpp>
#include <algorithm>
#include <array>
#include <cstdio>
#include <deque>
#include <limits>
#include <type_traits>

using luma::contracts::Status;
using luma::render::FramePacer;
using luma::render::PacingStats;
using namespace luma::qualification::diagnostics;

#define CHECK(x, code) do { if (!(x)) { std::fprintf(stderr,"assertion %d\n",code); return code; } } while (false)

constexpr auto z = PacingCounters{};
constexpr std::array<Reason,4> ext{Reason::driver_fault,Reason::deadline_miss,
                                   Reason::resource_limit,Reason::admission_conflict};
static_assert(!std::is_copy_constructible_v<DiagnosticOwner<4>>);
static_assert(!std::is_move_constructible_v<DiagnosticOwner<4>>);
static_assert(std::is_trivially_copyable_v<Snapshot<4>>);

int main() {
    DiagnosticOwner<8> d(100,100);
    auto s=d.snapshot(100);
    CHECK(s.pacing.validity==PacingValidity::never_observed && s.pacing.counters==z &&
          s.event_count==0 && (s.recent==std::array<Reason,8>{}),1);
    FramePacer pacer(1,100);
    CHECK(d.sample_pacing(pacer.stats(),100)==PacingValidity::fresh &&
          d.snapshot(100).pacing.counters==z && d.snapshot(100).pacing.validity==PacingValidity::fresh,2);
    CHECK(d.snapshot(199).pacing.validity==PacingValidity::fresh &&
          d.snapshot(200).pacing.validity==PacingValidity::stale && d.snapshot(200).pacing.counters==z,3);
    auto t=pacer.poll(200);
    CHECK(t.ok() && d.sample_pacing(pacer.stats(),200)==PacingValidity::fresh &&
          (d.snapshot(200).pacing.counters==PacingCounters{1,0,0,true}),4);
    CHECK(pacer.finish(*t.get(),201,Status::ok)==Status::ok &&
          d.sample_pacing(pacer.stats(),201)==PacingValidity::fresh &&
          (d.snapshot(201).pacing.counters==PacingCounters{1,1,0,false}),5);
    auto t2=pacer.poll(50100);
    CHECK(t2.ok() && pacer.finish(*t2.get(),50101,Status::timeout)==Status::timeout &&
          d.sample_pacing(pacer.stats(),50101)==PacingValidity::fresh &&
          (d.snapshot(50101).pacing.counters==PacingCounters{4,1,3,false}),6);
    CHECK(d.sample_pacing(std::nullopt,50102)==PacingValidity::source_unavailable &&
          d.snapshot(50102).pacing.counters==z && d.snapshot(50102).recent[0]==Reason::pacing_unavailable &&
          d.sample_pacing(std::nullopt,50103)==PacingValidity::source_unavailable &&
          d.snapshot(50103).event_count==1,7);
    CHECK(d.sample_pacing(pacer.stats(),50104)==PacingValidity::fresh &&
          (d.snapshot(50104).pacing.counters==PacingCounters{4,1,3,false}),8);
    CHECK(d.sample_pacing(PacingStats{4,5,0,false,false},50105)==PacingValidity::inconsistent &&
          d.snapshot(50105).pacing.counters==z && d.snapshot(50105).recent[1]==Reason::pacing_inconsistent,9);
    // Loss/inconsistency does not reset the same source's accepted high-water.
    CHECK(d.sample_pacing(std::nullopt,50106)==PacingValidity::source_unavailable &&
          d.sample_pacing(PacingStats{3,1,2,false,false},50107)==PacingValidity::inconsistent,10);
    CHECK(d.sample_pacing(pacer.stats(),50108)==PacingValidity::fresh &&
          d.snapshot(50208).pacing.validity==PacingValidity::stale &&
          d.snapshot(50208).pacing.counters==z &&
          d.snapshot(50208).event_count==4,11);

    // Extreme u64 values must be evaluated without wrapping addition.
    DiagnosticOwner<4> edge(0,10);
    constexpr auto top=std::numeric_limits<std::uint64_t>::max();
    CHECK(edge.sample_pacing(PacingStats{1,top,2,false,false},0)==PacingValidity::inconsistent &&
          edge.sample_pacing(PacingStats{top,top-1,0,true,false},1)==PacingValidity::fresh &&
          (edge.snapshot(1).pacing.counters==PacingCounters{top,top-1,0,true}) &&
          edge.sample_pacing(PacingStats{top,top,0,false,false},2)==PacingValidity::fresh,12);
    DiagnosticOwner<4> impossible(0,10);
    CHECK(impossible.sample_pacing(PacingStats{0,0,top,true,false},0)==PacingValidity::inconsistent &&
          impossible.sample_pacing(PacingStats{1,0,0,true,true},1)==PacingValidity::inconsistent,13);
    CHECK(impossible.sample_pacing(PacingStats{1,0,1,false,true},2)==PacingValidity::source_fault &&
          impossible.snapshot(2).pacing.counters==z &&
          impossible.sample_pacing(PacingStats{2,1,1,false,false},3)==PacingValidity::source_fault &&
          impossible.sample_pacing(std::nullopt,4)==PacingValidity::source_fault &&
          impossible.snapshot(4).event_count==2 &&
          impossible.snapshot(4).recent[1]==Reason::pacing_fault,14);

    DiagnosticOwner<4,std::uint8_t> ring(0,100);
    std::array<Reason,4> last{};
    unsigned accepted{};
    for (unsigned i=0;i<256;++i) {
        const auto reason=static_cast<Reason>(static_cast<std::uint8_t>(i));
        const bool allowed=std::find(ext.begin(),ext.end(),reason)!=ext.end();
        const auto st=ring.record(reason,0);
        CHECK(st==(allowed?Status::ok:Status::invalid),15);
        if (allowed) last[accepted++]=reason;
    }
    auto q=ring.snapshot(0);
    CHECK(accepted==4 && q.event_count==4 && q.recent==last && q.omitted==0 && !q.omitted_saturated,16);
    CHECK(ring.record(Reason::driver_fault,1)==Status::ok,17);
    q=ring.snapshot(1);
    CHECK((q.recent==std::array<Reason,4>{last[1],last[2],last[3],Reason::driver_fault}) &&
          q.event_count==4 && q.omitted==1 && !q.omitted_saturated,18);
    for(unsigned i=1;i<255;++i) CHECK(ring.record(ext[i%ext.size()],2)==Status::ok,19);
    CHECK(ring.snapshot(2).omitted==255 && !ring.snapshot(2).omitted_saturated,20);
    CHECK(ring.record(Reason::deadline_miss,2)==Status::ok &&
          ring.snapshot(2).omitted==255 && ring.snapshot(2).omitted_saturated,21);
    auto previous=ring.snapshot(2);
    CHECK(ring.record(Reason::resource_limit,2)==Status::ok &&
          ring.snapshot(2).omitted==255 && ring.snapshot(2).omitted_saturated &&
          previous.recent.back()==Reason::deadline_miss,22);

    // Read never rewrites event history; stale and unavailable payloads
    // cannot accidentally be interpreted as a live all-zero measurement.
    DiagnosticOwner<3> clock(100,20);
    CHECK(clock.sample_pacing(PacingStats{2,1,1,false,false},100)==PacingValidity::fresh &&
          clock.snapshot(119).pacing.counters.completed==1 &&
          clock.snapshot(120).pacing.counters==z && clock.snapshot(120).event_count==0,23);
    CHECK(clock.snapshot(119).pacing.validity==PacingValidity::clock_fault &&
          clock.snapshot(121).pacing.counters==z && clock.snapshot(121).recent[0]==Reason::clock_reversal &&
          clock.snapshot(121).event_count==1 && clock.record(Reason::driver_fault,121)==Status::driver_fault &&
          clock.sample_pacing(PacingStats{3,2,1,false,false},121)==PacingValidity::clock_fault &&
          clock.snapshot(121).event_count==1,24);
    DiagnosticOwner<1> invalid(0,0);
    CHECK(invalid.snapshot(0).pacing.validity==PacingValidity::invalid_configuration &&
          invalid.snapshot(0).pacing.counters==z && invalid.snapshot(0).recent[0]==Reason::invalid_configuration &&
          invalid.sample_pacing(PacingStats{0,0,0,false,false},1)==PacingValidity::invalid_configuration &&
          invalid.record(Reason::driver_fault,1)==Status::ok &&
          invalid.snapshot(1).recent[0]==Reason::driver_fault &&
          invalid.snapshot(1).omitted==1,25);

    // Independent exhaustive small-domain coherence oracle, one lifetime
    // per reading. Each actual invalid state is canonical zero.
    std::uint64_t coherence_cases=0;
    for(std::uint64_t o=0;o<8;++o) for(std::uint64_t c=0;c<8;++c)
        for(std::uint64_t m=0;m<8;++m) for(unsigned p=0;p<2;++p)
            for(unsigned f=0;f<2;++f) {
                const bool ok=c+m+p==o && !(f&&p);
                DiagnosticOwner<1> owner(0,1);
                const auto observed=owner.sample_pacing(PacingStats{o,c,m,p!=0,f!=0},0);
                const auto expect=!ok?PacingValidity::inconsistent:
                    (f?PacingValidity::source_fault:PacingValidity::fresh);
                CHECK(observed==expect && owner.snapshot(0).pacing.validity==expect,26);
                const auto wanted=expect==PacingValidity::fresh?PacingCounters{o,c,m,p!=0}:z;
                CHECK(owner.snapshot(0).pacing.counters==wanted,27);
                ++coherence_cases;
            }
    CHECK(coherence_cases==2048,28);

    // Independent STL deque as ring oracle on 100000 synthetic events.
    DiagnosticOwner<7> flood(0,10);
    std::deque<Reason> oracle;
    std::uint32_t random=0x243f6a88U;
    std::uint32_t omitted{};
    for(std::uint64_t i=0;i<100000;++i) {
        random=random*1664525U+1013904223U;
        const auto r=ext[(random>>16U)%ext.size()];
        CHECK(flood.record(r,i)==Status::ok,29);
        if (oracle.size()==7) {oracle.pop_front();++omitted;}
        oracle.push_back(r);
        const auto v=flood.snapshot(i);
        CHECK(v.event_count==oracle.size() && v.omitted==omitted && !v.omitted_saturated,30);
        for(std::size_t k=0;k<oracle.size();++k) CHECK(v.recent[k]==oracle[k],31);
        for(std::size_t k=oracle.size();k<v.recent.size();++k) CHECK(v.recent[k]==Reason::none,32);
    }
    CHECK(omitted==99993,33);

    // Exercise exact FramePacer API with independently computed offered
    // tick indices and success accounting; no native completion claim.
    FramePacer actual(2,0);
    DiagnosticOwner<2> actual_view(0,500);
    std::uint64_t tick=0, success=0, snapshots=0;
    for(std::uint64_t i=0;i<100000;++i) {
        const auto now=(tick*1000000U+59U)/60U;
        auto ticket=actual.poll(now);
        CHECK(ticket.ok() && ticket.get()->index==tick,34);
        CHECK(actual_view.sample_pacing(actual.stats(),now)==PacingValidity::fresh &&
              (actual_view.snapshot(now).pacing.counters==PacingCounters{tick+1U,success,tick-success,true}),35);
        const auto outcome=(i%3U==0)?Status::timeout:Status::ok;
        CHECK(actual.finish(*ticket.get(),now+1U,outcome)==outcome,36);
        if (outcome==Status::ok) ++success;
        CHECK(actual_view.sample_pacing(actual.stats(),now+1U)==PacingValidity::fresh &&
              (actual_view.snapshot(now+1U).pacing.counters==PacingCounters{tick+1U,success,tick+1U-success,false}),37);
        snapshots+=2;
        tick+=(i%7U==0)?3U:1U;
    }
    CHECK(snapshots==200000 && success==66666,38);
    // Actual FramePacer observes reversal and drops pending opportunity.
    CHECK(actual.poll(0).status()==Status::invalid && actual.stats().faulted &&
          actual_view.sample_pacing(actual.stats(),(tick*1000000U+59U)/60U)==PacingValidity::source_fault,39);
    const auto final=actual_view.snapshot((tick*1000000U+59U)/60U);
    CHECK(final.pacing.validity==PacingValidity::source_fault && final.pacing.counters==z &&
          final.event_count==1 && final.recent[0]==Reason::pacing_fault && final.recent[1]==Reason::none,40);
    std::printf("diagnostics candidate: 2048 coherence cases, 256 reason codes, 100000 ring events, 100000 actual pacer opportunities issued, 200000 snapshots, 40 groups PASS; owner=%zu bytes, export=%zu bytes\n",
                sizeof(DiagnosticOwner<8>),sizeof(Snapshot<8>));
    return 0;
}
