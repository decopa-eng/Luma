#include "signed_ota_handoff_fixture.hpp"
#include "luma/lifecycle/ota_install.hpp"

// Shared host byte medium; exact byte oracle, NOT a cryptographic digest.
constexpr std::uint32_t image_bytes=1559756;
constexpr OtaPartition slot0{0x20000,0x1c0000,0},slot1{0x1e0000,0x1c0000,1};
constexpr std::uint8_t pattern(std::uint32_t offset) noexcept {
    return static_cast<std::uint8_t>((offset*131U+(offset>>8U))%251U);
}
struct ImageSource {
    std::uint32_t offset{};
    Status read(std::uint32_t start,std::span<std::uint8_t> out,std::uint64_t left) noexcept {
        if(!left || start!=offset || start>image_bytes || out.size()>image_bytes-start) return Status::invalid;
        for(std::size_t i=0;i<out.size();++i) out[i]=pattern(start+static_cast<std::uint32_t>(i));
        offset+=static_cast<std::uint32_t>(out.size());return ok;
    }
};
struct CombinedBackend : SignedBackend {
    std::array<std::uint8_t,image_bytes> inactive{};
    OtaPartition boot=slot0;
    unsigned erases{},chunks{},backs{},boots{},checks{};
    std::uint32_t written{};
    bool boot_lost{},boot_ineligible{},corrupt_proof{},late{},revoke{};
    using SignedBackend::claim;
    Status claim(std::size_t) noexcept {return SignedBackend::claim();}
    bool seed_install() noexcept {
        running=t.before.binding.image;state=ImageState::valid;
        auto raw=ManifestCodec::encode(manifest());if(!raw.ok()) return false;signed_bytes=*raw.get();
        return seed();
    }
    Result<InstallFacts> observe_install() noexcept {
        using R=Result<InstallFacts>;
        OtaFacts f{};if(auto s=Backend::observe(f);s!=ok) return R::failure(s);
        auto r=J::recover(releases_journal,77);if(!r.ok()) return R::failure(r.status());
        return R::success(InstallFacts{slot0,slot1,boot,f.selected,f.floor,r.get()->state,
            profile(),running,1,epoch,4194304,image_bytes,2,301,OtaTarget::esp32,
            state==ImageState::valid,true,true,true});
    }
    bool same_install(const InstallFacts& expected) noexcept {
        auto live=observe_install();return live.ok() && *live.get()==expected;
    }
    Status erase_inactive(const InstallFacts& f,std::uint64_t left) noexcept {
        if(!left || !same_install(f) || boot!=slot0) return Status::conflict;
        inactive.fill(255);written=0;++erases;return ok;
    }
    Status write_inactive(const InstallFacts& f,std::uint32_t offset,std::span<const std::uint8_t> in,std::uint64_t left) noexcept {
        if(!left || !same_install(f) || boot!=slot0 || offset!=written || offset>image_bytes || in.size()>image_bytes-offset)
            return Status::conflict;
        for(std::size_t i=0;i<in.size();++i) inactive[offset+i]=in[i];
        written+=static_cast<std::uint32_t>(in.size());++chunks;return ok;
    }
    Status read_inactive(const InstallFacts& f,std::uint32_t offset,std::span<std::uint8_t> out,std::uint64_t left) noexcept {
        if(!left || !same_install(f) || offset>written || out.size()>written-offset) return Status::conflict;
        for(std::size_t i=0;i<out.size();++i) out[i]=inactive[offset+i];
        ++backs;return ok;
    }
    bool exact_image() const noexcept {
        if(written!=image_bytes) return false;
        for(std::uint32_t i=0;i<image_bytes;++i) if(inactive[i]!=pattern(i)) return false;
        return true;
    }
    Result<OtaVerifiedImage> verify_inactive(const InstallFacts& f,std::uint32_t size,std::uint64_t left) noexcept {
        using R=Result<OtaVerifiedImage>;
        if(!left || !same_install(f) || size!=image_bytes || !exact_image()) return R::failure(Status::conflict);
        return R::success(OtaVerifiedImage{t.after.binding.image,slot1,size,2,300,399,OtaTarget::esp32});
    }
    Result<OtaVerifiedImage> verify_selected_boot(const InstallFacts& f,std::uint32_t size,std::uint64_t left) noexcept {
        using R=Result<OtaVerifiedImage>;
        ++checks;if(boot!=slot1 || boot_ineligible) return R::failure(Status::unauthorized);
        auto v=verify_inactive(f,size,left);if(!v.ok()) return v;
        if(corrupt_proof) v.get()->image={};
        if(late) now+=100;
        if(revoke) ++epoch;
        return v;
    }
    Status select_boot(const InstallFacts& f,const OtaVerifiedImage& v,std::uint64_t left) noexcept {
        if(!left || !same_install(f) || boot!=slot0 || v.partition!=slot1) return Status::conflict;
        ++boots;boot=slot1;return boot_lost?Status::timeout:ok;
    }
    // Explicit simulated reset, not a production boot authorization.
    bool reboot() noexcept {
        if(claimed || boot!=slot1 || boot_ineligible || !exact_image()) return false;
        running=t.after.binding.image;state=ImageState::pending;return true;
    }
    Result<OtaVerifiedImage> verify_image(OtaPartition p,std::uint32_t size) noexcept {
        using R=Result<OtaVerifiedImage>;
        if(boot!=slot1 || p!=slot1 || size!=image_bytes || !exact_image()) return R::failure(Status::conflict);
        return SignedBackend::verify_image(p,size);
    }
};
// Large byte medium intentionally static in the HOST fixture, not target RAM.
static CombinedBackend b;
template<std::size_t Chunk> bool full_write() noexcept {
    b.boot=slot0;b.boot_lost=false;b.written=0;b.chunks=0;b.backs=0;
    typename OtaInstaller<Chunk>::Scratch scratch;ImageSource src;
    const auto result=OtaInstaller<Chunk>::install(b,src,scratch,b.signed_bytes,sig,100);
    const auto count=(image_bytes+Chunk-1)/Chunk;
    return result==ok && src.offset==image_bytes && b.chunks==count && b.backs==count && b.exact_image();
}
int main() {
    using I=OtaInstaller<1024>;I::Scratch scratch;
    CHECK(b.seed_install(),1);
    const auto retained=b.data[0];const auto before=SignedBackend::initial_release();
    CHECK(full_write<128>(),2);CHECK(full_write<512>(),3);
    // Independent install fixtures, NOT two successive firmware releases.
    b.boot=slot0;b.boot_lost=true;ImageSource src;
    CHECK(I::install(b,src,scratch,b.signed_bytes,sig,100)==Status::timeout && b.boot==slot1 && b.exact_image(),4);
    auto reconcile=[&](const OtaTicket& request,const ReleaseState& prior,OtaPartition slot) noexcept {
        return I::reconcile(b,b.signed_bytes,sig,request,prior,slot,100);
    };
    const auto erased=b.erases,written=b.chunks,selected=b.boots,media_writes=b.writes;
    CHECK(reconcile(t,before,slot1)==ok && !b.claimed,5);
    b.denied=true;CHECK(reconcile(t,before,slot1)==Status::unauthorized,6);b.denied=false;
    auto wrong=t;wrong.after.binding.image[0]=9;CHECK(reconcile(wrong,before,slot1)==Status::conflict,7);
    wrong=t;++wrong.after.binding.schema;CHECK(reconcile(wrong,before,slot1)==Status::conflict,8);
    wrong=t;++wrong.before.binding.data[0];CHECK(reconcile(wrong,before,slot1)==Status::conflict,9);
    auto stale=before;++stale.sequence;CHECK(reconcile(t,stale,slot1)==Status::conflict,10);
    CHECK(reconcile(t,before,slot0)==Status::conflict,11);
    b.boot_ineligible=true;CHECK(reconcile(t,before,slot1)==Status::unauthorized,12);b.boot_ineligible=false;
    b.corrupt_proof=true;CHECK(reconcile(t,before,slot1)==Status::conflict,13);b.corrupt_proof=false;
    b.late=true;CHECK(reconcile(t,before,slot1)==Status::timeout,14);b.late=false;
    b.revoke=true;CHECK(reconcile(t,before,slot1)==Status::conflict,15);b.revoke=false;
    b.inactive[image_bytes-1]^=1;CHECK(reconcile(t,before,slot1)==Status::conflict,16);b.inactive[image_bytes-1]^=1;
    b.boot=slot0;CHECK(reconcile(t,before,slot1)==Status::conflict,17);b.boot=slot1;
    for(unsigned i=0;i<16;++i) CHECK(reconcile(t,before,slot1)==ok,18);
    CHECK(b.erases==erased && b.chunks==written && b.boots==selected && b.writes==media_writes,19);
    ImageSource retry;CHECK(I::install(b,retry,scratch,b.signed_bytes,sig,100)==Status::conflict && b.erases==erased,20);
    CHECK(b.reboot(),21);
    SignedOtaHandoff<CombinedBackend> h(b);
    b.denied=true;CHECK(h.stage(b.signed_bytes,sig,t,100)==Status::unauthorized,22);b.denied=false;
    CHECK(h.stage(b.signed_bytes,sig,t,100)==ok,23);
    b.inactive[0]^=1;CHECK(h.step(b.signed_bytes,sig,t,100).status()==Status::conflict,24);b.inactive[0]^=1;
    for(unsigned i=0;i<4;++i) {
        auto r=h.step(b.signed_bytes,sig,t,100);CHECK(r.ok() && r.get()->action==BootAction::progress,25);
        CHECK(b.data[0]==retained,26);
    }
    auto ready=h.step(b.signed_bytes,sig,t,100);CHECK(ready.ok() && ready.get()->action==BootAction::new_ready && ready.get()->selection==t.after,27);
    auto release=ReleaseJournal::recover(b.releases_journal,77);CHECK(release.ok() && release.get()->state.manifest==b.signed_bytes,28);
    CHECK(b.data[0]==retained && b.erases==erased && b.boots==selected && b.claims==b.releases,29);
    CHECK(reconcile(t,before,slot1)==Status::conflict,30);
    std::printf("installer/handoff: 30 groups, 3 x %u byte images, chunks128/512/1024, 16 read-only repeats\n",image_bytes);
}
