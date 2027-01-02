#include "daily_wall_observation.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <type_traits>

namespace {
using luma::qualification::automation::DailyWallObservation;
using luma::qualification::automation::WallObservation;
using luma::qualification::automation::WallQuality;
using luma::qualification::automation::Continuity;
using luma::qualification::automation::FixtureVeto;
using R = luma::qualification::automation::ObservationReason;
using Gate = DailyWallObservation;
static_assert(!std::is_copy_constructible_v<Gate> && !std::is_copy_assignable_v<Gate>);
static_assert(!std::is_move_constructible_v<Gate> && !std::is_move_assignable_v<Gate>);
static_assert(std::is_trivially_destructible_v<Gate>);
constexpr WallObservation sample(std::uint64_t tick, std::uint32_t day, std::uint16_t minute,
    FixtureVeto veto=FixtureVeto::absent, Continuity continuity=Continuity::proven,
    WallQuality quality=WallQuality::resolved) noexcept {
    return {tick,day,minute,quality,continuity,veto};
}
constexpr bool constexpr_fixture() noexcept {
    Gate gate{0};
    return gate.observe(sample(0,0,1439))==R::baseline &&
        gate.observe(sample(1,1,0))==R::due_observed &&
        gate.observe(sample(1,1,0))==R::past_or_repeated;
}
static_assert(constexpr_fixture());
unsigned checks{};
void expect(Gate& gate, WallObservation observation, R expected) noexcept {
    ++checks;
    const auto actual=gate.observe(observation);
    if (actual!=expected) {
        std::fprintf(stderr,"FAIL observation %u: expected=%u actual=%u\n",checks,
            static_cast<unsigned>(expected),static_cast<unsigned>(actual));
        std::exit(1);
    }
}
void normal_and_veto() noexcept {
    Gate gate{120};
    expect(gate,sample(0,0,118),R::baseline);
    expect(gate,sample(1,0,119),R::not_due);
    expect(gate,sample(2,0,120),R::due_observed);
    expect(gate,sample(2,0,120),R::past_or_repeated);
    expect(gate,sample(3,0,121),R::not_due);
    expect(gate,sample(4,1,119),R::continuity_break);
    expect(gate,sample(5,1,120,FixtureVeto::off_or_manual),R::due_but_vetoed);
    expect(gate,sample(6,1,120),R::past_or_repeated);
    expect(gate,sample(7,2,119),R::continuity_break);
    expect(gate,sample(8,2,120,FixtureVeto::other_or_unknown),R::due_but_vetoed);
    expect(gate,sample(9,2,120),R::past_or_repeated);
    expect(gate,sample(10,3,119),R::continuity_break);
    expect(gate,sample(11,3,120),R::due_observed);
    Gate initial_due{120};
    expect(initial_due,sample(0,0,120),R::baseline);
    expect(initial_due,sample(1,0,120),R::past_or_repeated);
}
void invalid_and_malformed() noexcept {
    Gate bad_rule{1440};
    expect(bad_rule,sample(0,0,120),R::invalid_rule);
    Gate gate{120};
    expect(gate,sample(1,10,119),R::baseline);
    expect(gate,sample(2,0,65535,FixtureVeto::absent,Continuity::not_proven,WallQuality::unavailable),R::clock_unavailable);
    expect(gate,sample(3,10,120),R::baseline);
    expect(gate,sample(4,10,120),R::past_or_repeated);
    expect(gate,sample(5,11,119),R::continuity_break);
    expect(gate,sample(6,11,1440),R::malformed);
    expect(gate,sample(7,11,120),R::baseline);
    expect(gate,sample(8,12,119),R::continuity_break);
    auto bad=sample(9,12,120);
    bad.quality=static_cast<WallQuality>(255);
    expect(gate,bad,R::malformed);
    expect(gate,sample(10,12,120),R::baseline);
    expect(gate,sample(11,13,119),R::continuity_break);
    bad=sample(12,13,120); bad.continuity=static_cast<Continuity>(255);
    expect(gate,bad,R::malformed);
    expect(gate,sample(13,13,120),R::baseline);
    expect(gate,sample(14,14,119),R::continuity_break);
    bad=sample(15,14,120); bad.veto=static_cast<FixtureVeto>(255);
    expect(gate,bad,R::malformed);
    expect(gate,sample(16,14,120),R::baseline);
    expect(gate,sample(17,15,119),R::continuity_break);
    expect(gate,sample(18,15,120),R::due_observed);
}
void civil_gaps_and_repeats() noexcept {
    // Synthetic civil sequences only, not timezone or DST conversion tests.
    Gate gap{150};
    expect(gap,sample(1,7,119),R::baseline);
    expect(gap,sample(2,7,180),R::continuity_break); // skipped interval
    expect(gap,sample(3,7,149),R::past_or_repeated);
    expect(gap,sample(4,7,150),R::past_or_repeated);
    expect(gap,sample(5,8,149),R::continuity_break);
    expect(gap,sample(6,8,150),R::due_observed);
    Gate overlap{120};
    expect(overlap,sample(1,1,119),R::baseline);
    expect(overlap,sample(2,1,120),R::due_observed);
    expect(overlap,sample(3,1,179),R::continuity_break);
    expect(overlap,sample(4,1,119),R::past_or_repeated);
    expect(overlap,sample(5,1,120),R::past_or_repeated);
    expect(overlap,sample(6,2,119),R::continuity_break);
    expect(overlap,sample(7,2,120),R::due_observed);
    Gate landing{120};
    expect(landing,sample(1,1,118),R::baseline);
    expect(landing,sample(2,1,120),R::continuity_break);
    expect(landing,sample(3,1,120),R::past_or_repeated);
    expect(landing,sample(4,2,119),R::continuity_break);
    expect(landing,sample(5,2,120,FixtureVeto::absent,Continuity::not_proven),R::continuity_break);
    expect(landing,sample(6,2,120),R::past_or_repeated);
    Gate correction{120};
    expect(correction,sample(1,100,119),R::baseline);
    expect(correction,sample(2,200,120),R::continuity_break);
    expect(correction,sample(3,120,119),R::past_or_repeated);
    expect(correction,sample(4,120,120),R::past_or_repeated); // conservative high-water, even unseen day
    expect(correction,sample(5,201,119),R::continuity_break);
    expect(correction,sample(6,201,120),R::due_observed);
}
void observation_order_and_limits() noexcept {
    Gate equal_tick{120};
    expect(equal_tick,sample(1,1,119),R::baseline);
    expect(equal_tick,sample(1,1,120),R::continuity_break);
    expect(equal_tick,sample(2,1,120),R::past_or_repeated);
    Gate rollback{120};
    expect(rollback,sample(100,1,119),R::baseline);
    expect(rollback,sample(200,0,0,FixtureVeto::absent,Continuity::not_proven,WallQuality::unavailable),R::clock_unavailable);
    expect(rollback,sample(199,1,120),R::monotonic_fault);
    expect(rollback,sample(300,2,119),R::monotonic_fault);
    expect(rollback,sample(301,2,120),R::monotonic_fault);
    Gate malformed_floor{120};
    expect(malformed_floor,sample(1,1,119),R::baseline);
    expect(malformed_floor,sample(5,1,1440),R::malformed);
    expect(malformed_floor,sample(4,1,120),R::monotonic_fault);
    constexpr auto day_max=std::numeric_limits<std::uint32_t>::max();
    constexpr auto tick_max=std::numeric_limits<std::uint64_t>::max();
    Gate midnight{0};
    expect(midnight,sample(1,day_max-1U,1439),R::baseline);
    expect(midnight,sample(2,day_max,0),R::due_observed);
    expect(midnight,sample(3,day_max,1),R::not_due);
    expect(midnight,sample(4,0,0),R::past_or_repeated); // no civil ordinal wrap replay
    Gate last_minute{1439};
    expect(last_minute,sample(tick_max-1U,day_max,1438),R::baseline);
    expect(last_minute,sample(tick_max,day_max,1439),R::due_observed);
    expect(last_minute,sample(tick_max,day_max,1439),R::past_or_repeated);
    expect(last_minute,sample(0,0,0),R::monotonic_fault);
}
void flood_fixture() noexcept {
    Gate gate{120};
    std::uint64_t tick{};
    for(std::uint32_t day=1;day<=10000U;++day) {
        expect(gate,sample(++tick,day,119),day==1U?R::baseline:R::continuity_break);
        const auto veto=day%3U==0U?FixtureVeto::off_or_manual:FixtureVeto::absent;
        expect(gate,sample(++tick,day,120,veto),veto==FixtureVeto::absent?R::due_observed:R::due_but_vetoed);
        expect(gate,sample(tick,day,120),R::past_or_repeated);
        expect(gate,sample(++tick,day,121),R::not_due);
        expect(gate,sample(++tick,day,119),R::past_or_repeated);
        expect(gate,sample(++tick,day,120),R::past_or_repeated);
    }
}
}
int main() {
    normal_and_veto(); invalid_and_malformed(); civil_gaps_and_repeats();
    observation_order_and_limits(); flood_fixture();
    std::printf("PASS inert daily wall observation: checks=%u host_gate_bytes=%zu (no clock, action or product admission)\n",checks,sizeof(Gate));
    return 0;
}
