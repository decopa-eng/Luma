#include <daily_timer_candidate.hpp>
#include <luma/simulator/virtual_clock.hpp>
#include <cstdio>
#include <cstdint>
#include <limits>
#include <type_traits>

using namespace luma::qualification::timer;
using namespace luma::contracts;
using luma::simulator::VirtualClock;

#define CHECK(condition, number) do { if (!(condition)) { std::fprintf(stderr,"assertion %d\n",number); return number; } } while (false)

constexpr std::uint64_t minute = DailyTimerCandidate::minute_us;
constexpr std::uint64_t max64 = std::numeric_limits<std::uint64_t>::max();
constexpr std::uint32_t max32 = std::numeric_limits<std::uint32_t>::max();
constexpr PresetReference ref{1,2,3};
constexpr ControlStamp scope{4,5,6};
constexpr Rule daily{90,ref};

constexpr AdmissionView allowed() noexcept { return {scope,ref,max64,true,false,false,false,false}; }
constexpr CivilObservation civil(std::uint64_t utc_minute,std::uint64_t day,std::uint16_t local_minute,
                                 std::uint64_t sub_us=0) noexcept {
    return {utc_minute*minute+sub_us,day,local_minute};
}
constexpr bool is(const Decision& d,Reason r) noexcept { return d.reason==r && d.occurrence.has_value()==(r==Reason::candidate); }
constexpr auto run(DailyTimerCandidate& t, std::uint64_t now, std::uint64_t utc, std::uint64_t day,
                   std::uint16_t local, const AdmissionView& a=allowed()) noexcept {
    return t.evaluate(now,civil(utc,day,local),a);
}
static_assert(!std::is_copy_constructible_v<DailyTimerCandidate> && !std::is_move_constructible_v<DailyTimerCandidate>);

int main() {
    DailyTimerCandidate basic(daily,scope,0);
    CHECK(is(run(basic,0,100,10,89),Reason::rebaseline),1);
    auto d=run(basic,minute,101,10,90);
    CHECK(is(d,Reason::candidate) && d.occurrence->reference==ref && d.occurrence->serial_day==10 &&
          d.occurrence->minute_of_day==90 && d.occurrence->observed_stamp.epoch==4 &&
          d.occurrence->observed_stamp.off_fence==6 && d.occurrence->observed_us==minute,2);
    CHECK(is(run(basic,minute,101,10,90),Reason::same_minute),3);
    CHECK(is(run(basic,2*minute,102,10,91),Reason::not_due),4);

    DailyTimerCandidate start_due(daily,scope,0);
    CHECK(is(run(start_due,0,101,10,90),Reason::rebaseline) &&
          is(run(start_due,1,101,10,90),Reason::discontinuity),5);
    DailyTimerCandidate gap(daily,scope,0);
    CHECK(is(run(gap,0,100,10,89),Reason::rebaseline) &&
          is(gap.evaluate(minute/2,std::nullopt,allowed()),Reason::invalid_wall) &&
          is(run(gap,minute,101,10,90),Reason::rebaseline),6);
    DailyTimerCandidate malformed(daily,scope,0);
    CHECK(is(run(malformed,0,100,10,1440),Reason::invalid_wall) &&
          is(run(malformed,1,100,max64,90),Reason::invalid_wall),7);

    DailyTimerCandidate jump_wall(daily,scope,0);
    CHECK(is(run(jump_wall,0,100,10,89),Reason::rebaseline) &&
          is(run(jump_wall,1,101,10,90),Reason::discontinuity),8);
    DailyTimerCandidate skipped(daily,scope,0);
    CHECK(is(run(skipped,0,100,10,88),Reason::rebaseline) &&
          is(run(skipped,2*minute,102,10,90),Reason::discontinuity),9);
    DailyTimerCandidate slow(daily,scope,0);
    CHECK(is(run(slow,0,100,10,89),Reason::rebaseline) &&
          is(slow.evaluate(minute+1,civil(101,10,90,1),allowed()),Reason::discontinuity),10);
    DailyTimerCandidate spring(daily,scope,0);
    CHECK(is(run(spring,0,100,10,29),Reason::rebaseline) &&
          is(run(spring,minute,101,10,90),Reason::discontinuity),11);

    DailyTimerCandidate fall(daily,scope,0);
    CHECK(is(run(fall,0,100,10,89),Reason::rebaseline) &&
          is(run(fall,minute,101,10,90),Reason::candidate),12);
    std::uint64_t fold_ok=0;
    for (std::uint16_t i=91;i<120;++i) {
        const auto t=static_cast<std::uint64_t>(i-89U);
        CHECK(is(run(fall,t*minute,100+t,10,i),Reason::not_due),13);
    }
    CHECK(is(run(fall,31*minute,131,10,60),Reason::discontinuity),14);
    for (std::uint16_t i=61;i<120;++i) {
        const auto t=31U+static_cast<std::uint64_t>(i-60U);
        CHECK(is(run(fall,t*minute,100+t,10,i),Reason::repeated),15);
        ++fold_ok;
    }
    CHECK(is(run(fall,91*minute,191,10,120),Reason::not_due),16);
    CHECK(is(run(fall,500*minute,600,11,89),Reason::discontinuity) &&
          is(run(fall,501*minute,601,11,90),Reason::candidate),17);

    DailyTimerCandidate back(daily,scope,0);
    CHECK(is(run(back,0,100,10,89),Reason::rebaseline) &&
          is(run(back,minute,101,10,90),Reason::candidate) &&
          is(run(back,2*minute,99,11,89),Reason::discontinuity) &&
          is(run(back,3*minute,100,11,90),Reason::repeated),18);
    DailyTimerCandidate rewind_after_invalid(daily,scope,0);
    CHECK(is(run(rewind_after_invalid,0,100,10,89),Reason::rebaseline) &&
          is(run(rewind_after_invalid,minute,101,10,90),Reason::candidate) &&
          is(rewind_after_invalid.evaluate(2*minute,std::nullopt,allowed()),Reason::invalid_wall) &&
          is(run(rewind_after_invalid,3*minute,102,10,89),Reason::rebaseline) &&
          is(run(rewind_after_invalid,4*minute,103,10,90),Reason::repeated),19);

    auto view=allowed();view.manual_active=true;
    DailyTimerCandidate manual(daily,scope,0);
    CHECK(is(run(manual,0,100,10,89),Reason::rebaseline) &&
          is(run(manual,minute,101,10,90,view),Reason::manual_or_stream) &&
          is(run(manual,minute,101,10,90),Reason::same_minute),20);
    view=allowed();view.stream_active=true;
    DailyTimerCandidate stream(daily,scope,0);
    CHECK(is(run(stream,0,100,10,89),Reason::rebaseline) &&
          is(run(stream,minute,101,10,90,view),Reason::manual_or_stream),21);
    view=allowed();view.normal_allowed=false;
    DailyTimerCandidate denied(daily,scope,0);
    CHECK(is(run(denied,0,100,10,89),Reason::rebaseline) &&
          is(run(denied,minute,101,10,90,view),Reason::lease_veto),22);
    view=allowed();view.lease_until_us=minute;
    DailyTimerCandidate expires(daily,scope,0);
    CHECK(is(run(expires,0,100,10,89),Reason::rebaseline) &&
          is(run(expires,minute,101,10,90,view),Reason::lease_veto) &&
          is(run(expires,minute,101,10,90),Reason::same_minute),23);
    view=allowed();view.lease_until_us=minute+1;
    DailyTimerCandidate still_live(daily,scope,0);
    CHECK(is(run(still_live,0,100,10,89),Reason::rebaseline) &&
          is(run(still_live,minute,101,10,90,view),Reason::candidate),24);

    view=allowed();view.live_reference=PresetReference{1,3,3};
    DailyTimerCandidate stale_ref(daily,scope,0);
    CHECK(is(run(stale_ref,0,100,10,89),Reason::rebaseline) &&
          is(run(stale_ref,minute,101,10,90,view),Reason::reference_veto) &&
          is(run(stale_ref,minute,101,10,90),Reason::same_minute),25);
    view=allowed();view.live_reference.reset();
    DailyTimerCandidate missing_ref(daily,scope,0);
    CHECK(is(run(missing_ref,0,100,10,89),Reason::rebaseline) &&
          is(run(missing_ref,minute,101,10,90,view),Reason::reference_veto),26);

    view=allowed();view.stamp.off_fence=7;
    DailyTimerCandidate off_changed(daily,scope,0);
    CHECK(is(run(off_changed,0,100,10,89),Reason::rebaseline) &&
          is(run(off_changed,minute,101,10,90,view),Reason::scope_veto) &&
          is(run(off_changed,minute,101,10,90),Reason::scope_veto),27);
    view=allowed();view.stamp.epoch=8;
    DailyTimerCandidate epoch_changed(daily,scope,0);
    CHECK(is(run(epoch_changed,0,100,10,89),Reason::rebaseline) &&
          is(run(epoch_changed,minute,101,10,90,view),Reason::scope_veto),28);
    view=allowed();view.manual_off=true;
    DailyTimerCandidate off(daily,scope,0);
    CHECK(is(run(off,0,100,10,89,view),Reason::off_veto) &&
          is(run(off,minute,101,10,90),Reason::off_veto),29);
    view=allowed();view.protected_off=true;
    DailyTimerCandidate protect(daily,scope,0);
    CHECK(is(run(protect,0,100,10,89),Reason::rebaseline) &&
          is(run(protect,minute,101,10,90,view),Reason::off_veto) &&
          is(run(protect,minute,101,10,90),Reason::off_veto),30);
    DailyTimerCandidate mono_fault(daily,scope,1);
    CHECK(is(run(mono_fault,0,100,10,89),Reason::clock_fault) &&
          is(run(mono_fault,minute,101,10,90),Reason::clock_fault),31);
    view=allowed();view.stamp.revision=9;
    DailyTimerCandidate revised(daily,scope,0);
    CHECK(is(run(revised,0,100,10,89),Reason::rebaseline),32);
    d=run(revised,minute,101,10,90,view);
    CHECK(is(d,Reason::candidate) && d.occurrence->observed_stamp.revision==9,33);

    const Rule bad_rules[]={{1440,ref},{90,{0,2,3}},{90,{1,0,3}},{90,{1,2,0}},{90,{1,2,max32}}};
    for (const auto r:bad_rules) {
        DailyTimerCandidate invalid(r,scope,0);
        CHECK(is(run(invalid,0,100,10,89),Reason::invalid_configuration),34);
    }
    DailyTimerCandidate invalid_epoch(daily,{0,5,6},0);
    CHECK(is(run(invalid_epoch,0,100,10,89),Reason::invalid_configuration),35);
    DailyTimerCandidate midnight({0,ref},scope,0);
    CHECK(is(run(midnight,0,100,10,1439),Reason::rebaseline) &&
          is(run(midnight,minute,101,11,0),Reason::candidate),36);
    DailyTimerCandidate overflow(daily,scope,0);
    CHECK(is(run(overflow,0,100,max64/1440+1U,0),Reason::invalid_wall),37);
    // Same UTC minute, one local minute increment: invalid adapter mapping.
    DailyTimerCandidate bad_mapping(daily,scope,0);
    CHECK(is(run(bad_mapping,0,100,10,89),Reason::rebaseline) &&
          is(bad_mapping.evaluate(1,civil(100,10,90,1),allowed()),Reason::discontinuity),38);

    // Actual host-only VirtualClock supplies advancing UTC + monotonic time.
    // Independent expected day/minute derived from loop index, manual/stream/
    // lease/ref masks deterministic per DAY, never from the candidate state.
    VirtualClock clock;clock.set_wall(std::uint64_t{100}*minute);
    DailyTimerCandidate many({123,ref},scope,clock.monotonic_us());
    std::uint64_t offers=0,manual_skips=0,stream_skips=0,lease_skips=0,ref_skips=0;
    constexpr std::uint64_t samples=100000;
    for (std::uint64_t i=0;i<samples;++i) {
        if (i) CHECK(clock.advance(minute)==Status::ok,39);
        const auto day=i/1440;
        const auto local=static_cast<std::uint16_t>(i%1440);
        auto a=allowed();
        a.manual_active=day%5==1;a.stream_active=day%5==2;
        a.normal_allowed=day%5!=3;
        if (day%5==4) a.live_reference=PresetReference{1,2,4};
        const auto out=many.evaluate(clock.monotonic_us(),CivilObservation{*clock.wall_us(),day,local},a);
        Reason expected=Reason::not_due;
        if (!i) expected=Reason::rebaseline;
        else if (local==123) {
            if (day%5==0) {expected=Reason::candidate;++offers;}
            else if (day%5==1) {expected=Reason::manual_or_stream;++manual_skips;}
            else if (day%5==2) {expected=Reason::manual_or_stream;++stream_skips;}
            else if (day%5==3) {expected=Reason::lease_veto;++lease_skips;}
            else {expected=Reason::reference_veto;++ref_skips;}
        }
        CHECK(is(out,expected),40);
        if (out.occurrence) CHECK(out.occurrence->serial_day==day && out.occurrence->minute_of_day==123 &&
                                  out.occurrence->reference==ref && out.occurrence->observed_us==clock.monotonic_us(),41);
    }
    CHECK(offers==14 && manual_skips==14 && stream_skips==14 && lease_skips==14 && ref_skips==14 && fold_ok==59,42);
    std::printf("timer candidate: 100000 actual VirtualClock samples, 70 due boundaries, 14 candidates, 56 vetoes, 59 repeated fold boundaries, 42 groups PASS; owner=%zu bytes, observation=%zu bytes\n",sizeof(DailyTimerCandidate),sizeof(Occurrence));
    return 0;
}
