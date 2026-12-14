#include "ota_handoff_fixture.hpp"
#include "luma/lifecycle/signed_ota_handoff.hpp"

Digest profile() noexcept {Digest p{};p[0]=42;return p;}
OtaManifest manifest() noexcept {return {t.after.binding.image,profile(),11,1559756,1,2,2,2,300,399,OtaTarget::esp32};}
constexpr std::array<std::uint8_t,1> sig{42};
struct SignedBackend : Backend {
    Status observe(OtaFacts& f) noexcept {
        if(final_delay && fact_reads>=2) now+=100;
        return Backend::observe(f);
    }
    using Backend::health;
    ManifestCodec::Bytes signed_bytes{};
    unsigned claims{},signatures{},image_checks{},health_checks{},fact_reads{};
    std::uint64_t now{10},epoch{1},release_floor{10};
    bool final_delay{},denied{},wrong_profile{},wrong_image{},wrong_selector{},wrong_floor{},stale{},rewind{},expire{},media_change{};
    Status claim() noexcept {++claims;return Backend::claim();}
    std::uint64_t now_us() const noexcept {return now;}
    Result<OtaAdmissionFacts> observe() noexcept {
        using R=Result<OtaAdmissionFacts>;
        ++fact_reads;OtaFacts f{};if(auto s=Backend::observe(f);s!=ok) return R::failure(s);
        OtaAdmissionFacts a{profile(),t.before.binding.image,{0x20000,0x1c0000,0},{0x1e0000,0x1c0000,1},
            f.selected,f.floor,1,epoch,release_floor,4194304,1559756,2,301,OtaTarget::esp32,true,f.state==ImageState::pending,true,true};
        if(wrong_profile) a.profile={};
        if(wrong_selector) ++a.selected.sequence;
        if(wrong_floor) ++a.floor.generation;
        return R::success(std::move(a));
    }
    Status verify_signature(const ManifestCodec::Bytes& b,std::span<const std::uint8_t> s) noexcept {
        ++signatures;now+=10;
        return claimed && !denied && b==signed_bytes && s.size()==1 && s[0]==42?ok:Status::unauthorized;
    }
    Result<OtaVerifiedImage> verify_image(OtaPartition p,std::uint32_t bytes) noexcept {
        using R=Result<OtaVerifiedImage>;if(!claimed) return R::failure(Status::unauthorized);
        ++image_checks;return R::success(OtaVerifiedImage{wrong_image?Digest{}:running,p,bytes,2,300,399,OtaTarget::esp32});
    }
    Status health(const OtaTicket& requested,std::uint64_t left) noexcept {
        ++health_checks;
        if(stale) ++epoch;
        if(rewind) --now;
        if(expire) now+=left;
        if(media_change) ticket[0]^=1;
        return claimed && requested==t && left && healthy?ok:Status::driver_fault;
    }
};
using Signed=SignedOtaHandoff<SignedBackend>;
int main() {
    SignedBackend base;CHECK(base.seed(),1);auto encoded=ManifestCodec::encode(manifest());CHECK(encoded.ok(),2);
    const auto raw=*encoded.get();base.signed_bytes=raw;
    auto stage=[&](SignedBackend& b) noexcept {Signed h(b);return h.stage(raw,sig,t,100);};
    auto step=[&](SignedBackend& b) noexcept {Signed h(b);return h.step(raw,sig,t,100);};
    auto advance=[&](SignedBackend& b) noexcept {auto r=step(b);return r.ok() && r.get()->action==BootAction::progress;};
    auto b=base;b.denied=true;CHECK(stage(b)==Status::unauthorized && b.writes==0 && b.claims==1 && b.releases==1,3);
    b=base;b.wrong_profile=true;CHECK(stage(b)==Status::conflict && b.writes==0,4);
    b=base;b.wrong_image=true;CHECK(stage(b)==Status::conflict && b.writes==0,5);
    b=base;b.wrong_selector=true;CHECK(stage(b)==Status::conflict && b.writes==0,6);
    b=base;b.wrong_floor=true;CHECK(stage(b)==Status::conflict && b.writes==0,7);
    b=base;b.stale=true;CHECK(stage(b)==Status::conflict && b.writes==0,8);
    b=base;b.rewind=true;CHECK(stage(b)==Status::timeout && b.writes==0,9);
    b=base;b.expire=true;CHECK(stage(b)==Status::timeout && b.writes==0,10);
    b=base;b.media_change=true;CHECK(stage(b)==Status::conflict && b.writes==0,11);
    b=base;b.admitted=false;CHECK(stage(b)==Status::busy && b.signatures==0 && b.releases==0,12);
    b=base;b.final_delay=true;CHECK(stage(b)==Status::timeout && b.writes==0,39);
    b=base;OtaHandoff<SignedBackend> unbound(b);CHECK(unbound.stage(t)==Status::unauthorized && b.writes==0,40);
    for(std::size_t cut=0;cut<C::Ticket::marker_offset+2;++cut) {
        b=base;b.budget=cut;CHECK(stage(b)==Status::timeout && !b.claimed,42);
        b.budget=SIZE_MAX;b.denied=true;const auto writes=b.writes;
        CHECK(stage(b)==Status::unauthorized && b.writes==writes,43);
        b.denied=false;CHECK(stage(b)==ok && b.claims==b.releases,44);
    }
    b=base;b.lose=true;CHECK(stage(b)==Status::timeout && !b.claimed,45);
    b.lose=false;b.denied=true;CHECK(stage(b)==Status::unauthorized,46);
    b.denied=false;CHECK(stage(b)==ok && b.writes==1,47);
    b=base;b.bad_ack=true;CHECK(stage(b)==Status::conflict && !b.claimed,48);
    b.bad_ack=false;CHECK(stage(b)==ok,49);
    CHECK(stage(base)==ok && base.writes==1 && base.claims==1 && base.releases==1 && base.signatures==1,13);
    CHECK(stage(base)==ok && base.writes==1 && base.signatures==2,14);
    b=base;OtaHandoff<SignedBackend> unbound_step(b);CHECK(unbound_step.step().status()==Status::unauthorized && b.writes==base.writes,41);
    b=base;b.media_change=true;CHECK(stage(b)==Status::conflict && b.writes==base.writes,50);
    // Revalidate every transition, including ready after reset. No cached grant.
    for(unsigned phase=0;phase<4;++phase) {
        b=base;for(unsigned i=0;i<phase;++i) CHECK(advance(b),15);
        const auto writes=b.writes;const auto claims=b.claims;const auto checks=b.signatures;
        b.denied=true;CHECK(step(b).status()==Status::unauthorized && b.writes==writes && !b.claimed,16);
        b.denied=false;b.stale=true;CHECK(step(b).status()==Status::conflict && b.writes==writes,17);
        b.stale=false;b.release_floor=11;CHECK(step(b).status()==Status::conflict && b.writes==writes,18);
        b.release_floor=10;b.wrong_image=true;CHECK(step(b).status()==Status::conflict && b.writes==writes,19);
        b.wrong_image=false;b.wrong_selector=true;CHECK(step(b).status()==Status::conflict && b.writes==writes,20);
        b.wrong_selector=false;b.wrong_floor=true;CHECK(step(b).status()==Status::conflict && b.writes==writes,21);
        b.wrong_floor=false;b.expire=true;CHECK(step(b).status()==Status::timeout && b.writes==writes,22);
        b.expire=false;auto wrong=t;wrong.after.binding.data[0]=9;Signed h(b);
        CHECK(h.step(raw,sig,wrong,100).status()==Status::conflict && b.writes==writes,23);
        CHECK(b.claims==claims+8 && b.releases==b.claims && b.signatures>checks,24);
        auto r=step(b);CHECK(r.ok() && r.get()->action==(phase==3?BootAction::new_ready:BootAction::progress),25);
    }
    // Each signed write cut, including validity (modeled atomic), must fail
    // without an ACK. Recreate the coordinator, revoke, then permit recovery.
    const std::array<std::size_t,3> counts{1,C::Selector::marker_offset+2,F::Record::marker_offset+2};
    unsigned cuts=0;
    for(unsigned phase=0;phase<3;++phase) {
        auto start=base;for(unsigned i=0;i<phase;++i) CHECK(advance(start),26);
        for(std::size_t cut=0;cut<counts[phase];++cut) {
            b=start;b.budget=cut;CHECK(step(b).status()==Status::timeout && !b.claimed,27);
            b.budget=SIZE_MAX;b.denied=true;const auto writes=b.writes;
            CHECK(step(b).status()==Status::unauthorized && b.writes==writes,28);
            b.denied=false;CHECK(advance(b),29);++cuts;
        }
        b=start;b.lose=true;CHECK(step(b).status()==Status::timeout && !b.claimed,30);
        b.lose=false;b.denied=true;CHECK(step(b).status()==Status::unauthorized,31);
        b.denied=false;auto recovered=step(b);CHECK(recovered.ok() && recovered.get()->action==(phase==2?BootAction::new_ready:BootAction::progress),32);
        b=start;b.bad_ack=true;CHECK(step(b).status()==Status::conflict && !b.claimed,33);
        b.bad_ack=false;CHECK(advance(b),34);
    }
    b=base;CHECK(advance(b) && advance(b) && advance(b),35);const auto writes=b.writes;
    for(unsigned i=0;i<64;++i) {auto r=step(b);CHECK(r.ok() && r.get()->action==BootAction::new_ready && b.writes==writes,36);}
    // Old-reader behavior remains deliberately independent of new-image proof.
    b.running=t.before.binding.image;b.denied=true;b.data[1]={};const auto reads=b.new_reads;
    auto old=step(b);CHECK(old.ok() && old.get()->action==BootAction::old_read_only && b.new_reads==reads && b.writes==writes,37);
    CHECK(b.claims==b.releases && !b.claimed,38);
    std::printf("signed OTA: 50 groups, %u transition cuts + 206 ticket cuts, 64 ready repeats\n",cuts);
}
