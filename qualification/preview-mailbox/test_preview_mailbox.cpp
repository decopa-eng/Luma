#include <luma/render/preview_mailbox.hpp>
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace luma::render;
using namespace luma::contracts;
#define CHECK(c,n) do { if (!(c)) {std::fprintf(stderr,"assertion %d\n",n); return n;} } while(false)

constexpr PreviewSubscription sub{4,1}, second{4,2};
constexpr TxToken token(std::uint64_t seq) noexcept {return {4,9,seq};}
static_assert(!std::is_copy_constructible_v<PreviewMailbox> && !std::is_move_constructible_v<PreviewMailbox>);
static_assert(PreviewMailbox::period_us==200000);

int main() {
    std::array<FinalRgb8,300> codes{};
    for (std::uint32_t i=0;i<codes.size();++i)
        codes[i]={static_cast<std::uint8_t>(i),static_cast<std::uint8_t>(i>>8U),static_cast<std::uint8_t>(i*17U)};
    const auto original=codes;
    PreviewMailbox m(4,9,0);
    CHECK(m.offer(token(1),true,codes,300,0)==PreviewOffer::no_subscriber,1);
    CHECK(m.subscribe(sub,0)==Status::ok,2);
    CHECK(m.subscribe(second,0)==Status::busy,3);
    CHECK(m.offer(token(1),true,codes,300,0)==PreviewOffer::stale,4);
    CHECK(m.offer(token(2),true,codes,300,0)==PreviewOffer::accepted,5);
    codes.fill({0,0,0});
    auto a=m.take(sub,0,200000);
    CHECK(a.ok() && a.get()->completed==token(2) && a.get()->subscriber==sub &&
          a.get()->sampled_us==0 && a.get()->samples.front()==original.front() &&
          a.get()->samples.back()==original.back(),6);
    for (std::uint32_t i=0;i<preview_sample_count;++i)
        CHECK(a.get()->samples[i]==original[(std::uint64_t{i}*299U)/31U],7);
    CHECK(m.take(sub,0,200000).status()==Status::busy,8);
    codes=original;
    CHECK(m.offer(token(3),true,codes,300,199999)==PreviewOffer::rate_limited,9);
    CHECK(m.offer(token(3),true,codes,300,200000)==PreviewOffer::stale,10);
    CHECK(m.offer(token(4),true,codes,300,200000)==PreviewOffer::accepted,11);
    codes.fill({7,8,9});
    CHECK(m.offer(token(5),true,codes,300,400000)==PreviewOffer::accepted,12);
    CHECK(m.take(second,400000,200000).status()==Status::unauthorized,13);
    CHECK(m.take(sub,400000,0).status()==Status::invalid,14);
    auto b=m.take(sub,400000,200000);
    CHECK(b.ok() && b.get()->completed==token(5) && b.get()->samples[7]==(FinalRgb8{7,8,9}),15);
    CHECK(m.unsubscribe(second,400001)==Status::conflict &&
          m.unsubscribe(sub,400001)==Status::ok,16);
    CHECK(m.subscribe(sub,400001)==Status::conflict && m.subscribe(second,400001)==Status::ok,17);
    CHECK(m.offer(token(6),true,codes,300,400001)==PreviewOffer::rate_limited,18);
    CHECK(m.offer(token(7),true,codes,300,600000)==PreviewOffer::accepted,19);
    CHECK(m.take(sub,800000,200000).status()==Status::unauthorized &&
          m.take(second,800000,200000).status()==Status::timeout,20);
    CHECK(m.take(second,800000,200000).status()==Status::busy,21);
    CHECK(m.offer(token(8),true,codes,300,800000)==PreviewOffer::accepted,22);
    CHECK(m.offer(token(9),false,codes,300,800001)==PreviewOffer::ineligible &&
          m.take(second,800001,500000).status()==Status::busy,23);
    CHECK(m.offer(token(10),true,codes,300,1000000)==PreviewOffer::accepted,24);
    m.invalidate(1000001);
    CHECK(m.take(second,1000001,500000).status()==Status::busy &&
          m.offer(token(11),true,codes,300,1000001)==PreviewOffer::rate_limited,25);
    CHECK(m.offer(token(12),true,codes,300,1200000)==PreviewOffer::accepted,26);
    CHECK(m.offer(token(13),true,codes,299,1400000)==PreviewOffer::invalid &&
          m.take(second,1400000,500000).status()==Status::busy,27);
    CHECK(m.offer(token(13),true,codes,300,1400000)==PreviewOffer::stale &&
          m.offer(token(14),true,codes,300,1400000)==PreviewOffer::accepted,28);
    CHECK(m.offer({3,9,15},true,codes,300,1400001)==PreviewOffer::stale &&
          m.offer({4,10,15},true,codes,300,1400001)==PreviewOffer::stale &&
          m.offer(token(0),true,codes,300,1400001)==PreviewOffer::stale,29);
    auto recent=m.take(second,1599999,200000);
    CHECK(recent.ok() && recent.get()->completed==token(14),30);
    CHECK(m.offer(token(15),true,codes,300,1599998)==PreviewOffer::clock_fault &&
          m.subscribe({4,3},1600000)==Status::driver_fault &&
          m.take(second,1600000,200000).status()==Status::driver_fault,31);

    PreviewMailbox high(4,9,std::numeric_limits<std::uint64_t>::max()-400000U);
    const auto max=std::numeric_limits<std::uint64_t>::max();
    CHECK(high.subscribe({4,max},max-400000U)==Status::ok &&
          high.offer(token(max-1U),true,codes,300,max-400000U)==PreviewOffer::accepted &&
          high.offer(token(max),true,codes,300,max-200000U)==PreviewOffer::accepted &&
          high.offer(token(1),true,codes,300,max)==PreviewOffer::stale,32);

    // Deterministic independent cadence and latest-value oracle (not task
    // scheduling, actual 60Hz clock or a driver confirmation measurement).
    PreviewMailbox longrun(4,9,0);
    PreviewSubscription live{4,1};
    CHECK(longrun.subscribe(live,0)==Status::ok,33);
    bool emitted=false,pending=false;
    std::uint64_t last=0,latest=0,accepts=0,drops=0,reads=0;
    for (std::uint64_t i=1;i<=100000;++i) {
        const auto now=i*16667U;
        if(i%9999U==0) {
            CHECK(longrun.unsubscribe(live,now)==Status::ok,34);
            ++live.generation;
            CHECK(longrun.subscribe(live,now)==Status::ok,35);
            pending=false;
        }
        if(i%1037U==0) {longrun.invalidate(now);pending=false;}
        const bool due=!emitted || now-last>=200000;
        const auto got=longrun.offer(token(i),true,codes,300,now);
        CHECK(got==(due?PreviewOffer::accepted:PreviewOffer::rate_limited),36);
        if(due) {last=now;latest=i;emitted=true;pending=true;++accepts;}
        else ++drops;
        if(i%17U==0) {
            auto v=longrun.take(live,now,1000000);
            CHECK(v.ok()==pending,37);
            if(pending) {
                CHECK(v.get()->completed.sequence==latest && v.get()->sampled_us==last &&
                      v.get()->subscriber==live,38);
                ++reads;
            } else CHECK(v.status()==Status::busy,39);
            pending=false;
        }
    }
    CHECK(accepts+drops==100000 && accepts==8334 && reads>0,40);
    std::printf("preview mailbox candidate: 100000 offers, %llu accepted, %llu rate drops, %llu reads, 40 groups PASS\n",
        static_cast<unsigned long long>(accepts),static_cast<unsigned long long>(drops),static_cast<unsigned long long>(reads));
}

