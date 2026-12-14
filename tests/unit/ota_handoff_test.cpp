#include "luma/lifecycle/ota_handoff.hpp"
#include "luma/storage/history_floor.hpp"
#include <cstdio>
using namespace luma::lifecycle;
using F=luma::storage::HistoryFloor<3>;
using C=OtaCodec;
using Cat=luma::contracts::PresetCatalog<3>;
using luma::contracts::ScenePreset;
using luma::contracts::ScenePresetCodec;
constexpr auto ok=Status::ok;
#define CHECK(c,n) do {if(!(c)){std::fprintf(stderr,"assertion %d\n",n);return n;}}while(false)
constexpr OtaTicket sample() noexcept {
    OtaTicket t{};t.before.sequence=2;t.after.sequence=3;
    t.before.binding.image[31]=1;t.before.binding.data[31]=3;
    t.after.binding.image[31]=2;t.after.binding.data[31]=4;
    t.before.binding.lineage=t.after.binding.lineage=77;
    t.before.binding.generation=2;t.after.binding.generation=3;
    t.before.binding.schema=1;t.after.binding.schema=2;
    t.before.binding.next_id=3;t.after.binding.next_id=3;return t;
}
constexpr auto t=sample();
// Trusted host bootloader/storage fixture. Synthetic fingerprints and a byte
// medium, not actual firmware signature, migration or flash verification.
struct Backend {
    using Data=luma::contracts::StorageRecord<Cat::byte_size>;
    C::Ticket::Bytes ticket{};
    std::array<C::Selector::Bytes,2> selectors{};
    F::Medium floors{};
    std::array<Data::Bytes,2> data{};
    Digest running=t.after.binding.image;ImageState state=ImageState::pending;
    bool claimed{},admitted=true,healthy=true,migration_allowed=true,lose{},bad_ack{};
    unsigned writes{},validations{},new_reads{},observations{},releases{};
    std::size_t budget=SIZE_MAX;
    template<class R> Status write(typename R::Bytes& dest,const typename R::Bytes& src) noexcept {
        auto byte=[&](std::size_t i,std::uint8_t v){if(!budget)return false;--budget;dest[i]=v;return true;};
        if(!byte(R::marker_offset,0)) return Status::timeout;
        for(std::size_t i=0;i<R::marker_offset;++i) if(!byte(i,src[i])) return Status::timeout;
        if(dest!=src || !R::inspect(dest,false).ok()) return Status::driver_fault;
        if(!byte(R::marker_offset,R::committed)) return Status::timeout;
        auto exact=src;exact[R::marker_offset]=R::committed;
        return dest==exact?(lose?Status::timeout:ok):Status::driver_fault;
    }
    static F::Floor convert(OtaFloor f) noexcept {return {f.lineage,f.sequence,f.generation,f.next_id};}
    static Cat::Bytes payload(const OtaBinding&) noexcept {
        auto out=Cat::empty();ScenePreset scene{120,{1,2,3},{}};
        auto bytes=ScenePresetCodec::encode(scene,300);
        if(!bytes.ok() || !Cat::create(out,*bytes.get(),300).ok() ||
            !Cat::create(out,*bytes.get(),300).ok() || Cat::erase(out,1,300)!=ok) return {};
        return out;
    }
    bool seed() noexcept {
        C::Selector::Bytes sel{};auto fl=F::initialize(floors,77);
        if(C::encode(sel,t.before)!=ok || !fl.ok() || write<C::Selector>(selectors[0],sel)!=ok || write<F::Record>(floors[0],fl.get()->bytes)!=ok)return false;
        auto floor=F::prepare(floors,{77,1,1,1},convert(floor_of(t.before)));
        if(!floor.ok() || write<F::Record>(floors[floor.get()->slot],floor.get()->bytes)!=ok)return false;
        // The already-staged data is distinct and old compatible bytes remain.
        for(unsigned i=0;i<2;++i){const auto& b=i?t.after.binding:t.before.binding;Data::Bytes raw{};
            if(Data::encode(raw,b.generation,b.schema,payload(b))!=ok || write<Data>(data[i],raw)!=ok)return false;}
        return true;
    }
    Status claim() noexcept {if(claimed || !admitted)return Status::busy;claimed=true;return ok;}
    void release() noexcept {claimed=false;++releases;}
    Status observe(OtaFacts& f) noexcept {
        if(!claimed)return Status::unauthorized;
        ++observations;auto sel=C::recover(selectors);auto fl=F::recover(floors,77);
        if(!sel.ok())return sel.status();
        if(!fl.ok())return fl.status();
        const auto x=fl.get()->floor;f={running,state,*sel.get(),{x.lineage,x.sequence,x.generation,x.next_id},ticket};return ok;
    }
    Status verify(const OtaBinding& b) noexcept {
        if(!claimed)return Status::unauthorized;
        unsigned i=0;if(b==t.after.binding){i=1;++new_reads;}else if(b!=t.before.binding)return Status::conflict;
        Data::Bytes raw{};if(Data::encode(raw,b.generation,b.schema,payload(b))!=ok)return Status::invalid;
        raw[Data::marker_offset]=Data::committed;
        if(raw!=data[i])return Status::driver_fault;
        auto meta=Cat::inspect(std::span<const std::uint8_t>(data[i]).subspan(Data::payload_offset,Cat::byte_size),300);
        return meta.ok() && meta.get()->next_id==b.next_id?ok:Status::conflict;
    }
    Status verify_migration(const OtaTicket& requested) noexcept {
        // Same canonical LC contents in distinct synthetic schema envelopes.
        // Real cross-schema migration must supply its own semantic proof.
        if(!migration_allowed || requested!=t)return Status::conflict;
        for(std::size_t i=0;i<Cat::byte_size;++i)
            if(data[0][Data::payload_offset+i]!=data[1][Data::payload_offset+i])return Status::conflict;
        return ok;
    }
    Status health(const OtaBinding&) noexcept {++validations;return healthy?ok:Status::driver_fault;}
    bool same(const OtaFacts& f) noexcept {
        OtaFacts live{};return observe(live)==ok && live.running==f.running && live.state==f.state &&
            live.selected==f.selected && live.floor==f.floor && live.ticket==f.ticket;
    }
    Status write_ticket(const OtaFacts& f,const C::Ticket::Bytes& next) noexcept {
        if(!same(f))return Status::conflict;
        ++writes;if(bad_ack)return ok;return write<C::Ticket>(ticket,next);
    }
    Status mark_valid(const OtaFacts& f) noexcept {
        if(!same(f))return Status::conflict;
        ++writes;if(!budget)return Status::timeout;--budget;
        if(!bad_ack)state=ImageState::valid;
        return lose?Status::timeout:ok;
    }
    Status select(const OtaFacts& f,const OtaSelection& next) noexcept {
        if(!same(f))return Status::conflict;
        ++writes;if(bad_ack)return ok;C::Selector::Bytes raw{};if(C::encode(raw,next)!=ok)return Status::invalid;
        return write<C::Selector>(selectors[1],raw);
    }
    Status advance_floor(const OtaFacts& f,OtaFloor next) noexcept {
        if(!same(f))return Status::conflict;
        auto p=F::prepare(floors,convert(f.floor),convert(next));if(!p.ok())return p.status();
        ++writes;if(bad_ack)return ok;return write<F::Record>(floors[p.get()->slot],p.get()->bytes);
    }
};
using H=OtaHandoff<Backend>;
constexpr auto ticket_cuts=C::Ticket::marker_offset+2;
constexpr auto selector_cuts=C::Selector::marker_offset+2;
constexpr auto floor_cuts=F::Record::marker_offset+2;
bool action(H& h,BootAction expected) noexcept {auto r=h.step();return r.ok() && r.get()->action==expected;}
int main(){
    Backend base;CHECK(base.seed(),1);H h(base);
    auto invalid=t;invalid.after.binding.lineage=78;CHECK(h.stage(invalid)==Status::invalid,2);
    invalid=t;invalid.after.binding.next_id=2;CHECK(h.stage(invalid)==Status::invalid,3);
    invalid=t;invalid.after.binding.generation=4;CHECK(h.stage(invalid)==Status::invalid,4);
    invalid=t;invalid.after.binding.image=t.before.binding.image;CHECK(h.stage(invalid)==Status::invalid,5);
    invalid=t;invalid.after.binding.schema=0;CHECK(h.stage(invalid)==Status::invalid,6);
    invalid=t;invalid.after.sequence=4;CHECK(h.stage(invalid)==Status::invalid,7);
    invalid=t;invalid.after.binding.data={};CHECK(h.stage(invalid)==Status::invalid,8);
    CHECK(!h.step().ok() && base.writes==0,9);
    base.admitted=false;const auto reads=base.observations;CHECK(h.stage(t)==Status::busy && h.step().status()==Status::busy && base.observations==reads,10);base.admitted=true;
    auto wrong=base;wrong.running={};H wh(wrong);CHECK(wh.stage(t)==Status::conflict && wrong.writes==0,11);
    wrong=base;wrong.state=ImageState::valid;CHECK(wh.stage(t)==Status::conflict,12);
    wrong=base;wrong.data[1][Backend::Data::crc_offset]^=1;CHECK(wh.stage(t)==Status::driver_fault && wrong.writes==0,13);
    wrong=base;wrong.data[0][Backend::Data::crc_offset]^=1;CHECK(wh.stage(t)==Status::driver_fault,14);
    for(std::size_t cut=0;cut<ticket_cuts;++cut){auto b=base;H x(b);b.budget=cut;
        CHECK(x.stage(t)==Status::timeout && !b.claimed,15);
        CHECK(!x.step().ok() && b.state==ImageState::pending,16);
        b.budget=SIZE_MAX;CHECK(x.stage(t)==ok,17);
        CHECK(b.data==base.data && b.selectors==base.selectors && b.floors==base.floors,18);
    }
    CHECK(h.stage(t)==ok && h.stage(t)==ok && base.writes==1,19);
    auto decoded=C::decode(base.ticket);CHECK(decoded.ok() && *decoded.get()==t,20);
    invalid=t;invalid.after.binding.schema=3;CHECK(h.stage(invalid)==Status::conflict,21);
    // Old reader never examines new data, even after staged corruption.
    wrong=base;wrong.running=t.before.binding.image;wrong.state=ImageState::valid;wrong.data[1]={};
    CHECK(action(wh,BootAction::old_read_only) && wrong.new_reads==base.new_reads && wrong.writes==base.writes,22);
    wrong=base;wrong.healthy=false;CHECK(wh.step().status()==Status::driver_fault && wrong.state==ImageState::pending && wrong.writes==base.writes,23);
    wrong=base;wrong.data[1]={};CHECK(wh.step().status()==Status::driver_fault && wrong.state==ImageState::pending,24);
    wrong=base;wrong.running={};CHECK(wh.step().status()==Status::conflict,25);
    wrong=base;wrong.budget=0;CHECK(wh.step().status()==Status::timeout && wrong.state==ImageState::pending,26);
    wrong=base;wrong.lose=true;CHECK(wh.step().status()==Status::timeout && wrong.state==ImageState::valid,27);
    wrong.lose=false;CHECK(action(wh,BootAction::progress) && action(wh,BootAction::progress) && action(wh,BootAction::new_ready),28);
    wrong=base;wrong.bad_ack=true;CHECK(wh.step().status()==Status::conflict && wrong.state==ImageState::pending,29);
    wrong.bad_ack=false;CHECK(action(wh,BootAction::progress) && wrong.state==ImageState::valid,30);
    CHECK(action(h,BootAction::progress) && base.state==ImageState::valid,31);
    auto before=base; // Reset after app-valid, before selector.
    for(std::size_t cut=0;cut<selector_cuts;++cut){auto b=before;H x(b);b.budget=cut;
        CHECK(x.step().status()==Status::timeout && !b.claimed,32);
        auto s=C::recover(b.selectors);CHECK(s.ok() && *s.get()==t.before && b.data==before.data,33);
        b.budget=SIZE_MAX;H reboot(b);CHECK(action(reboot,BootAction::progress),34);
        CHECK(action(reboot,BootAction::progress) && action(reboot,BootAction::new_ready),35);
    }
    wrong=before;wrong.lose=true;CHECK(wh.step().status()==Status::timeout,36);wrong.lose=false;
    CHECK(action(wh,BootAction::progress) && action(wh,BootAction::new_ready),37);
    CHECK(action(h,BootAction::progress),38);auto after=base;
    for(std::size_t cut=0;cut<floor_cuts;++cut){auto b=after;H x(b);b.budget=cut;
        CHECK(x.step().status()==Status::timeout && !b.claimed,39);
        auto f=F::recover(b.floors,77);CHECK(f.ok() && F::equal(f.get()->floor,Backend::convert(floor_of(t.before))),40);
        b.budget=SIZE_MAX;H reboot(b);CHECK(action(reboot,BootAction::progress) && action(reboot,BootAction::new_ready),41);
    }
    wrong=after;wrong.lose=true;CHECK(wh.step().status()==Status::timeout,42);wrong.lose=false;
    CHECK(action(wh,BootAction::new_ready),43);
    CHECK(action(h,BootAction::progress) && action(h,BootAction::new_ready),44);
    const auto writes=base.writes;for(unsigned i=0;i<64;++i)CHECK(action(h,BootAction::new_ready) && base.writes==writes,45);
    CHECK(base.data==before.data,46);
    // Old image after floor advanced is read-only, never an old normal writer.
    wrong=base;wrong.running=t.before.binding.image;wrong.data[1]={};const auto count=wrong.new_reads;
    CHECK(action(wh,BootAction::old_read_only) && wrong.new_reads==count && wrong.writes==writes,47);
    wrong=base;wrong.selectors=before.selectors;CHECK(wh.step().status()==Status::conflict,48);
    wrong=base;wrong.state=ImageState::pending;CHECK(wh.step().status()==Status::conflict,49);
    wrong=base;wrong.data[1]={};CHECK(wh.step().status()==Status::driver_fault,50);
    wrong=base;wrong.data[0]={};CHECK(wh.step().status()==Status::driver_fault,51);
    wrong=base;wrong.healthy=false;CHECK(wh.step().status()==Status::driver_fault,52);
    wrong=base;wrong.ticket[C::Ticket::crc_offset]^=1;CHECK(!wh.step().ok(),53);
    wrong=base;wrong.selectors[1]=wrong.selectors[0];CHECK(!wh.step().ok(),54);
    wrong=base;wrong.selectors[1][C::Selector::crc_offset]^=1;CHECK(!wh.step().ok(),55);
    wrong=base;wrong.floors[1][F::Record::crc_offset]^=1;CHECK(!wh.step().ok(),56);
    wrong=base;invalid=t;invalid.after.binding.schema=3;CHECK(C::encode(wrong.ticket,invalid)==ok,57);
    wrong.ticket[C::Ticket::marker_offset]=C::Ticket::committed;CHECK(wh.step().status()==Status::conflict,58);
    wrong=base;wrong.state=static_cast<ImageState>(255);CHECK(wh.step().status()==Status::conflict,59);
    // Ticket CRC covers each single-bit change (including marker).
    for(std::size_t i=0;i<base.ticket.size();++i)for(unsigned bit=0;bit<8;++bit){auto raw=base.ticket;raw[i]^=static_cast<std::uint8_t>(1U<<bit);CHECK(!C::decode(raw).ok(),60);}
    // Staged ticket ACK can be lost after commit; exact retry coalesces.
    Backend fresh;CHECK(fresh.seed(),61);H retry(fresh);fresh.lose=true;
    CHECK(retry.stage(t)==Status::timeout,62);fresh.lose=false;CHECK(retry.stage(t)==ok && fresh.writes==1,63);
    wrong=base;wrong.ticket={};wrong.running=t.before.binding.image;
    CHECK(wh.step().status()==Status::conflict,64); // floor/selector now new
    wrong=before;wrong.ticket={};wrong.running=t.before.binding.image;
    CHECK(action(wh,BootAction::old_read_only),65);
    wrong=before;wrong.bad_ack=true;CHECK(wh.step().status()==Status::conflict,66);
    wrong=after;wrong.bad_ack=true;CHECK(wh.step().status()==Status::conflict,67);
    Backend blank;CHECK(blank.seed(),68);H false_ticket(blank);blank.bad_ack=true;
    CHECK(false_ticket.stage(t)==Status::conflict && !blank.claimed,69);
    invalid=t;invalid.before.binding.next_id=4;CHECK(!valid(invalid),70);
    invalid=t;invalid.before.sequence=UINT64_MAX;invalid.after.sequence=0;CHECK(!valid(invalid),71);
    // Staging data cuts in the independent fixture never allow ticket commit.
    constexpr auto data_cuts=Backend::Data::marker_offset+2;
    for(std::size_t cut=0;cut<data_cuts;++cut){Backend b;CHECK(b.seed(),72);b.data[1]={};
        Backend::Data::Bytes raw{};CHECK(Backend::Data::encode(raw,t.after.binding.generation,t.after.binding.schema,Backend::payload(t.after.binding))==ok,73);
        b.budget=cut;CHECK(b.write<Backend::Data>(b.data[1],raw)==Status::timeout,74);
        H x(b);CHECK(x.stage(t)==Status::driver_fault && b.writes==0,75);
        b.running=t.before.binding.image;b.state=ImageState::valid;
        CHECK(action(x,BootAction::old_read_only),76);
    }
    wrong=base;wrong.running=t.before.binding.image;wrong.migration_allowed=false;
    auto old_result=wh.step();CHECK(old_result.ok() && old_result.get()->action==BootAction::old_read_only &&
        old_result.get()->selection==t.before && old_result.get()->floor==floor_of(t.after),77);
    auto ready=h.step();CHECK(ready.ok() && ready.get()->action==BootAction::new_ready &&
        ready.get()->selection==t.after && ready.get()->floor==floor_of(t.after),78);
    wrong=base;wrong.migration_allowed=false;CHECK(wh.step().status()==Status::conflict,79);
    wrong=before;wrong.migration_allowed=false;CHECK(wh.step().status()==Status::conflict,80);
    wrong=before;wrong.ticket={};wrong.state=ImageState::pending;wrong.migration_allowed=false;
    CHECK(wh.stage(t)==Status::conflict,81);
    auto catalog=Backend::payload(t.after.binding);auto meta=Cat::inspect(catalog,300);
    CHECK(meta.ok() && meta.get()->next_id==3 && Cat::lookup(catalog,2,300).ok() && !Cat::lookup(catalog,1,300).ok(),82);
    ScenePreset new_scene{200,{4,5,6},{}};auto new_bytes=ScenePresetCodec::encode(new_scene,300);CHECK(new_bytes.ok(),83);
    auto issued=Cat::create(catalog,*new_bytes.get(),300);CHECK(issued.ok() && *issued.get()==3,84);
    wrong=before;auto p=wh.step();CHECK(p.ok() && p.get()->action==BootAction::progress &&
        p.get()->selection==OtaSelection{} && p.get()->floor==OtaFloor{},85);
    std::printf("staged data cuts: %zu\n",data_cuts);
    std::printf("OTA handoff: 85 groups, %zu ticket + %zu selector + %zu floor cuts, %zu single-bit corruptions; binding=%zu ticket=%zu facts=%zu B\n",ticket_cuts,selector_cuts,floor_cuts,base.ticket.size()*8,sizeof(OtaBinding),sizeof(OtaTicket),sizeof(OtaFacts));
}
