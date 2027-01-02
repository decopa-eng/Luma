#include <ocean_dynamics.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <span>

namespace {
using namespace luma;
namespace o = qualification::ocean;
using contracts::Status;
using domain::LinearRgb16;
using domain::PaletteStop;

[[noreturn]] void fail(const char* what, unsigned line) {
    std::fprintf(stderr,"FAIL %s at %u\n",what,line);
    std::exit(1);
}
#define CHECK(c, message) do { if (!(c)) fail(message,__LINE__); } while (false)

constexpr std::array<PaletteStop,3> stops{{
    {0U,{1000,2000,3000}},
    {32768U,{5000,15000,30000}},
    {65535U,{60000,40000,10000}}
}};
constexpr LinearRgb16 sentinel{111,222,333};
constexpr std::uint64_t last_time = std::numeric_limits<std::uint64_t>::max();
constexpr std::uint32_t last_count = std::numeric_limits<std::uint32_t>::max();
std::uint64_t frames_checked = 0;
std::uint64_t pixels_checked = 0;

// Independent oracle: double-precision periodic triangle ease; both
// normalized phase and the powers of two here are exactly representable.
// Signed input normalizes via mathematical modulo, unlike unsigned DUT.
double ref_ideal(std::int64_t angle) {
    auto mod = angle % 65536;
    if (mod < 0) mod += 65536;
    const double p = static_cast<double>(mod) / 65536.0;
    const double triangle = p <= 0.5 ? p * 2.0 : (1.0-p)*2.0;
    return triangle <= 0.5 ? 131072.0*triangle*triangle
        : 65536.0 - 131072.0*(1.0-triangle)*(1.0-triangle);
}
std::uint32_t ref_wave(std::int64_t angle) {
    const double ideal = ref_ideal(angle);
    // Quantization ties toward the midlevel (the two halves are complements).
    const double rounded = ideal <= 32768.0 ? std::floor(ideal+0.5) : std::ceil(ideal-0.5);
    return static_cast<std::uint32_t>(std::min(65535.0,rounded));
}
std::int64_t ref_phase(std::uint64_t us, std::uint64_t period) {
    return static_cast<std::int64_t>((us - (us/period)*period) * 65536ULL / period);
}
// Independent exact coordinate rounding, using twice the numerator.
std::uint32_t ref_position(std::uint32_t i, std::uint32_t count) {
    if (count == 1U) return 0;
    const std::uint64_t d = count - 1U;
    return static_cast<std::uint32_t>((2ULL*i*65535ULL+d)/(2ULL*d));
}
std::uint32_t ref_weight(std::uint32_t position, std::uint32_t period_ms,
                         std::uint64_t elapsed) {
    const std::int64_t x = position;
    const std::uint64_t p = std::uint64_t{period_ms}*1000ULL;
    const std::array<std::uint32_t,3> waves{
        ref_wave(x+ref_phase(elapsed,p)),
        ref_wave(2*x-ref_phase(elapsed,2*p)+21845),
        ref_wave(3*x+ref_phase(elapsed,3*p)+43690)};
    return static_cast<std::uint32_t>(std::floor(
        (static_cast<double>(waves[0])*3.0+static_cast<double>(waves[1])*2.0+
         static_cast<double>(waves[2]))/6.0+0.5));
}
LinearRgb16 ref_palette(std::uint32_t index) {
    const auto& low = index <= 32768U ? stops[0] : stops[1];
    const auto& high = index <= 32768U ? stops[1] : stops[2];
    const std::int64_t width = high.position-low.position;
    const std::int64_t distance = index-low.position;
    const auto channel = [=](std::uint16_t a,std::uint16_t b) {
        const auto numerator = std::int64_t{a}*width + (std::int64_t{b}-a)*distance;
        return static_cast<std::uint16_t>((numerator*2+width)/(2*width));
    };
    return {channel(low.color.r,high.color.r),channel(low.color.g,high.color.g),
            channel(low.color.b,high.color.b)};
}

struct Case {
    std::uint32_t count, group;
    bool reverse, mirror;
    std::uint32_t period;
    std::uint64_t time;
};
LinearRgb16 ref_pixel(Case c,std::uint32_t physical) {
    const auto groups = (std::uint64_t{c.count}+c.group-1U)/c.group;
    auto logical = std::uint64_t{physical}/c.group;
    if (c.reverse) logical = groups-1U-logical;
    if (c.mirror) logical = std::min(logical,groups-1U-logical);
    const auto count = c.mirror ? (groups+1U)/2U : groups;
    return ref_palette(ref_weight(ref_position(static_cast<std::uint32_t>(logical),
        static_cast<std::uint32_t>(count)),c.period,c.time));
}
std::uint64_t digest(std::span<const LinearRgb16> colors) {
    std::uint64_t value = 14695981039346656037ULL;
    for (const auto color: colors) {
        for (const auto channel: {color.r,color.g,color.b})
            value = (value ^ channel) * 1099511628211ULL;
    }
    return value;
}

o::PreparedOcean prepare(Case c) {
    auto map = domain::StripMapping::create(contracts::Geometry::strip,
        c.count+5U,5U,c.count,c.group,c.reverse,c.mirror);
    auto pal = domain::Palette::create(stops);
    CHECK(map.ok() && pal.ok(),"fixture");
    auto candidate = o::PreparedOcean::prepare(*map.get(),*pal.get(),c.period);
    CHECK(candidate.ok(),"prepare");
    return *candidate.get();
}
std::uint64_t check_frame(Case c) {
    const auto candidate = prepare(c); // owners outlive original mapping/palette
    std::array<LinearRgb16,1002> pixels{};
    pixels.fill(sentinel);
    auto frame = std::span<LinearRgb16>{pixels}.subspan(1,c.count);
    CHECK(candidate.render(frame,c.time)==Status::ok,"frame");
    CHECK(pixels.front()==sentinel && pixels[c.count+1U]==sentinel,"frame guard");
    for (std::uint32_t i=0;i<c.count;++i)
        CHECK(frame[i]==ref_pixel(c,i),"pixel oracle");
    ++frames_checked;
    pixels_checked += c.count;
    return digest(frame);
}

void numeric() {
    CHECK(o::detail::wave(0)==0 && o::detail::wave(32768)==65535,"wave endpoints");
    for (std::uint32_t i=0;i<65536U;++i) {
        const auto angle = static_cast<std::uint16_t>(i);
        const auto value = o::detail::wave(angle);
        CHECK(value==ref_wave(i),"wave oracle");
        CHECK(std::abs(static_cast<double>(value)-std::min(65535.0,ref_ideal(i)))<=0.5,
              "wave rounding");
        CHECK(value==o::detail::wave(static_cast<std::uint16_t>(65536U-i)),"wave symmetry");
        if (i<32768U) CHECK(value<=o::detail::wave(static_cast<std::uint16_t>(i+1U)),"wave rise");
        if (i>=32768U && i<65535U)
            CHECK(value>=o::detail::wave(static_cast<std::uint16_t>(i+1U)),"wave fall");
    }
    for (const std::uint32_t count: {1U,2U,3U,65535U,65536U,65537U,last_count}) {
        for (const std::uint32_t i: {0U,(count-1U)/2U,count-1U}) {
            CHECK(o::detail::position(i,count)==ref_position(i,count),"position oracle");
        }
    }
    for (const std::uint32_t period: {8000000U,12000000U,90000000U}) {
        for (const std::uint64_t t: {0ULL,1ULL,std::uint64_t{period}-1ULL,
             std::uint64_t{period}+0ULL,std::uint64_t{period}+1ULL,last_time-1ULL,last_time+0ULL}) {
            CHECK(o::detail::phase(t,period)==ref_phase(t,period),"phase oracle");
        }
        CHECK(o::detail::phase(period-1U,period)==65535U &&
              o::detail::phase(period,period)==0U,"phase wrap");
    }
}

void validation() {
    auto map = domain::StripMapping::create(contracts::Geometry::strip,13,5,8,3,false,false);
    auto pal = domain::Palette::create(stops);
    CHECK(map.ok() && pal.ok(),"fixture validation");
    for (const std::uint32_t invalid: {0U,7999U,30001U,last_count}) {
        auto result = o::PreparedOcean::prepare(*map.get(),*pal.get(),invalid);
        CHECK(!result.ok() && result.status()==Status::invalid,"period reject");
    }
    auto defaulted = o::PreparedOcean::prepare(*map.get(),*pal.get());
    auto explicit_default = o::PreparedOcean::prepare(*map.get(),*pal.get(),12000U);
    CHECK(defaulted.ok() && explicit_default.ok(),"default");
    std::array<LinearRgb16,8> a{},b{};
    CHECK(defaulted.get()->render(a,12345)==Status::ok &&
          explicit_default.get()->render(b,12345)==Status::ok && a==b,"default identity");
    std::array<LinearRgb16,10> guards{};
    guards.fill(sentinel);
    for (const std::size_t size: {std::size_t{0},std::size_t{7},std::size_t{9}}) {
        unsigned emitted = 0;
        CHECK(defaulted.get()->render_each(size,[&](std::uint32_t,LinearRgb16) noexcept {
            ++emitted;},0)==Status::invalid && emitted==0,"invalid sink untouched");
        CHECK(defaulted.get()->render(std::span<LinearRgb16>{guards}.first(size),0)==Status::invalid,
              "invalid span size");
        for (auto guard: guards) CHECK(guard==sentinel,"invalid span untouched");
    }
    std::uint32_t next = 0;
    CHECK(defaulted.get()->render_each(a.size(),[&](std::uint32_t offset,LinearRgb16 color) noexcept {
        CHECK(offset==next && color==a[next],"sink order and equivalence"); ++next;
    },12345)==Status::ok && next==a.size(),"sink coverage");
    auto ocean_colors = o::example_palette();
    CHECK(ocean_colors.ok(),"example palette");
    CHECK((ocean_colors.get()->sample(0)==LinearRgb16{60,313,3464}),"example navy");
    CHECK((ocean_colors.get()->sample(32768)==LinearRgb16{313,8352,51858}),"example blue");
    CHECK((ocean_colors.get()->sample(65535)==LinearRgb16{2504,51858,37852}),"example turquoise");
}

void mapping() {
    for (std::uint32_t count=1;count<=64;++count)
        for (std::uint32_t group=1;group<=count;++group)
            for (unsigned flags=0;flags<4;++flags)
                for (const std::uint64_t t: {0ULL,12345678ULL,last_time+0ULL})
                    check_frame({count,group,(flags&1U)!=0,(flags&2U)!=0,12000U,t});
    for (const std::uint32_t count: {100U,150U,300U,1000U})
        for (const std::uint32_t group: {1U,3U,7U,count})
            for (unsigned flags=0;flags<4;++flags)
                for (const std::uint32_t period: {8000U,12000U,30000U})
                    for (const std::uint64_t t: {0ULL,1ULL,7999999ULL,8000000ULL,
                         35999999ULL,36000000ULL,72000000ULL,last_time+0ULL})
                        check_frame({count,group,(flags&1U)!=0,(flags&2U)!=0,period,t});
}

void temporal() {
    const Case c{300,7,true,false,12000,12345678};
    const auto candidate = prepare(c);
    std::array<LinearRgb16,300> a{},b{},scratch{};
    CHECK(candidate.render(a,c.time)==Status::ok,"time first");
    for (const std::uint64_t t: {0ULL,1ULL,33333ULL,77777777ULL,last_time+0ULL})
        CHECK(candidate.render(scratch,t)==Status::ok,"time intervening");
    CHECK(candidate.render(b,c.time)==Status::ok && a==b,"time invariance");
    CHECK(candidate.render(b,c.time+72000000ULL)==Status::ok && a==b,"full cycle repeat");
    CHECK(candidate.render(b,c.time+12000000ULL)==Status::ok && a!=b,"independent waves");
    CHECK(candidate.render(b,c.time+1000000ULL)==Status::ok && a!=b,"visible motion");

    // A short phase wrap changes only adjacent quantized wave angles.
    for (const std::uint32_t period: {8000U,12000U,30000U}) {
        const auto boundary = std::uint64_t{period}*6000ULL;
        const auto before = o::detail::at_time(boundary-1U,period*1000U);
        const auto after = o::detail::at_time(boundary,period*1000U);
        for (std::uint32_t pos=0;pos<65536U;pos+=17U) {
            const auto a_weight = o::detail::weight(static_cast<std::uint16_t>(pos),before);
            const auto b_weight = o::detail::weight(static_cast<std::uint16_t>(pos),after);
            // Maximum eased-wave slope is four UNORM units per phase step.
            CHECK(std::abs(static_cast<int>(a_weight)-static_cast<int>(b_weight))<=4,"smooth wrap");
        }
    }
}

void golden() {
    // Precomputed with a separate Python integer/piecewise-double oracle,
    // independent mapping and signed modular phases, channel-wise FNV-1a-like digest.
    constexpr std::array<Case,6> cases{{
        {300,1,false,false,12000,0},
        {300,1,false,false,12000,12345678},
        {150,7,true,true,8000,last_time},
        {100,3,true,false,30000,89999999},
        {1000,1,false,true,12000,72000000},
        {1,1,true,true,12000,123456789}
    }};
    constexpr std::array<std::uint64_t,6> expected{
        0x678793618df3516aULL,0x05d0a068bb4da968ULL,0x31089ab742ee9eb9ULL,
        0x835d6ad35e6609e5ULL,0x1900b05b0e11b715ULL,0xfc4da363358a0633ULL};
    for (std::size_t i=0;i<cases.size();++i) {
        const auto d = check_frame(cases[i]);
        CHECK(d==expected[i],"golden hash");
        std::printf("golden[%zu]=%016llx\n",i,static_cast<unsigned long long>(d));
    }
}
} // namespace

int main() {
    numeric();
    validation();
    mapping();
    temporal();
    golden();
    std::printf("PASS waves=65536 frames=%llu pixels=%llu goldens=6\n",
        static_cast<unsigned long long>(frames_checked),
        static_cast<unsigned long long>(pixels_checked));
}
