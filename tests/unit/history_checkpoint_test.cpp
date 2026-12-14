#include "preset_history_continuity_fixture.hpp"
#include "luma/storage/history_checkpoint.hpp"
#include <openssl/sha.h>

namespace {
using Checkpoint=luma::storage::HistoryCheckpoint<3>;
using Record=Checkpoint::Record;
using Endpoint=Checkpoint::Endpoint;
using Entry=Checkpoint::Entry;
using Hash=Checkpoint::Digest;
Hash sha(std::span<const std::uint8_t> bytes) noexcept {
    Hash out{};if(!SHA256(bytes.data(),bytes.size(),out.data())) return {};return out;
}
Endpoint endpoint(const Snapshot& s) noexcept {return {s.state.floor,sha(s.catalog)};}
struct ProofMedia {
    // Independent trusted anchor binds the exact committed bytes and slot.
    // This is a persistent byte fixture, not native antirollback.
    std::array<Record::Bytes,2> slots{};Record::Bytes anchor{};
    std::uint8_t slot{};bool anchored{};
};
struct ProofBackend {
    Media& media;ProofMedia& durable;Hash scope{};Endpoint origin{};
    bool reserved{},permit{true},deny{},false_read{},false_ack{},lost_ack{},late{};
    std::size_t cut{SIZE_MAX};std::uint64_t now{};unsigned writes{},authorizations{},revoke_at{};
    std::uint64_t now_us() noexcept {return now;}
    Status reserve_checkpoint(std::size_t n) noexcept {
        if(!media.owner || reserved || deny || n!=sizeof(Checkpoint::Workspace)) return Status::busy;
        reserved=true;return ok;
    }
    void release_checkpoint() noexcept {reserved=false;}
    Status read_checkpoint(Record::Bytes& out,std::uint64_t left) noexcept {
        if(!media.owner || !reserved || !left) return Status::unauthorized;
        if(durable.anchored && durable.slots[durable.slot]!=durable.anchor) return Status::conflict;
        if(!false_read) out=durable.anchored?durable.anchor:Record::Bytes{};
        return ok;
    }
    Status hash_bytes(std::span<const std::uint8_t> bytes,Hash& out,std::uint64_t left) noexcept {
        if(!media.owner || !reserved || !left) return Status::unauthorized;
        out=sha(bytes);return ok;
    }
    Status authorize_checkpoint(const Entry* old,const Entry& next,H::Action,std::uint64_t left) noexcept {
        if(late) now+=100;
        if(++authorizations==revoke_at) permit=false;
        return media.owner && reserved && permit && left && next.scope==scope && Checkpoint::equal(next.origin,origin) &&
            (old!=nullptr)==durable.anchored?ok:Status::unauthorized;
    }
    Status commit_checkpoint(const Record::Bytes& prior,const Record::Bytes& staged,std::uint64_t left) noexcept {
        if(!media.owner || !reserved || !permit || !left || prior!=(durable.anchored?durable.anchor:Record::Bytes{})) return Status::conflict;
        if(!Record::inspect(staged,false).ok()) return Status::invalid;
        if(false_ack) return ok;
        ++writes;const auto target=static_cast<std::uint8_t>(durable.anchored?1U-durable.slot:0U);
        auto& raw=durable.slots[target];raw={};
        for(std::size_t k=0;k<raw.size();++k) {if(k==cut) return Status::timeout;raw[k]=staged[k];}
        if(cut==raw.size()) return Status::timeout;
        raw[Record::marker_offset]=Record::committed;
        if(cut==raw.size()+1) return Status::timeout;
        durable.anchor=raw;durable.slot=target;durable.anchored=true;
        return lost_ack?Status::timeout:ok;
    }
};
struct Gate {
    ProofBackend& proof;Checkpoint::Workspace& work;
    static Status check(void* context,H::Floor floor,std::span<const std::uint8_t> selected,
            std::span<const std::uint8_t> selector,std::span<const std::uint8_t> retained,H::Action action) noexcept {
        auto& g=*static_cast<Gate*>(context);
        return Checkpoint::verify_edit_gate(g.proof,g.work,g.proof.scope,g.proof.origin,floor,selected,selector,retained,action,100);
    }
};
Status seal(Port& port,ProofBackend& backend,Checkpoint::Workspace& work,const Endpoint& tip,H::Action action,bool verify=false) noexcept {
    if(!port.claim(&backend)) return Status::busy;
    const auto s=Checkpoint::run(port,&backend,backend,work,backend.scope,backend.origin,tip,action,100,verify);
    port.release(&backend);return s;
}
int checkpoint_cases() {
    Media media;CHECK(media.initialize());Port::Scratch scratch;Port port(media,scratch,lineage,capacity);
    Checkpoint::Workspace work;ProofMedia durable;Snapshot a{},b{};CHECK(observe(port,a)==ok);
    const auto origin=endpoint(a);const auto scope=sha(scene(90));ProofBackend proof{media,durable,scope,origin};
    CHECK(seal(port,proof,work,origin,H::Action::save,true)!=ok);
    proof.permit=false;CHECK(seal(port,proof,work,origin,H::Action::save)==Status::unauthorized);proof.permit=true;
    // Every record byte cut, marker boundary and anchor boundary; retry only
    // with fresh exact proof, and no unanchored successor accepted as ready.
    for(std::size_t k=0;k<=Record::Bytes{}.size()+1;++k){durable={};proof.cut=k;
        CHECK(seal(port,proof,work,origin,H::Action::save)==Status::timeout && !durable.anchored);
        proof.cut=SIZE_MAX;CHECK(seal(port,proof,work,origin,H::Action::save)==ok && durable.anchored);}
    const auto initial=durable;Gate gate{proof,work};media.gate=&Gate::check;media.gate_context=&gate;
    auto edit=[&](std::uint64_t epoch,std::uint8_t val) noexcept {
        Store store(port,epoch,capacity,a.state.floor.generation);if(store.recover()!=ok) return false;
        auto st=store.stamp();if(!st.ok()) return false;
        auto r=store.create(*st.get(),scene(val));return r.ok();
    };
    CHECK(edit(1,1));CHECK(observe(port,b)==ok);const auto one=endpoint(b);
    CHECK(seal(port,proof,work,one,H::Action::pin)!=ok); // wrong actual planner action
    proof.permit=false;CHECK(seal(port,proof,work,one,H::Action::save)==Status::unauthorized);proof.permit=true;
    const auto writes=media.writes;CHECK(!edit(2,2) && media.writes==writes); // unsealed edge veto
    for(std::size_t k=0;k<=Record::Bytes{}.size()+1;++k){durable=initial;proof.cut=k;
        CHECK(seal(port,proof,work,one,H::Action::save)==Status::timeout && durable.anchor==initial.anchor);
        proof.cut=SIZE_MAX;CHECK(seal(port,proof,work,one,H::Action::save)==ok);}
    const auto first=durable;
    proof.false_read=true;CHECK(seal(port,proof,work,one,H::Action::save,true)!=ok);proof.false_read=false;
    proof.deny=true;CHECK(seal(port,proof,work,one,H::Action::save,true)==Status::busy);proof.deny=false;
    proof.late=true;CHECK(seal(port,proof,work,one,H::Action::save,true)==Status::timeout);proof.late=false;
    CHECK(seal(port,proof,work,one,H::Action::save,true)==ok);
    for(std::size_t k=0;k<durable.anchor.size();++k) for(unsigned bit=0;bit<8;++bit){
        durable=first;durable.slots[durable.slot][k]^=static_cast<std::uint8_t>(1U<<bit);
        CHECK(seal(port,proof,work,one,H::Action::save,true)!=ok);}
    durable=first;a=b;
    proof.permit=false;CHECK(!edit(2,2));proof.permit=true;
    proof.deny=true;CHECK(!edit(2,2));proof.deny=false;
    CHECK(edit(2,2));CHECK(observe(port,b)==ok);const auto two=endpoint(b);
    proof.false_ack=true;CHECK(seal(port,proof,work,two,H::Action::save)==Status::conflict && durable.anchor==first.anchor);proof.false_ack=false;
    proof.lost_ack=true;CHECK(seal(port,proof,work,two,H::Action::save)==Status::timeout);proof.lost_ack=false;
    CHECK(seal(port,proof,work,two,H::Action::save,true)==ok);
    ProofBackend reboot{media,durable,scope,origin};Checkpoint::Workspace fresh;
    CHECK(seal(port,reboot,fresh,two,H::Action::save,true)==ok && reboot.writes==0);
    reboot.revoke_at=reboot.authorizations+2;
    CHECK(seal(port,reboot,fresh,two,H::Action::save,true)==Status::unauthorized);
    reboot.permit=true;reboot.revoke_at=0;
    auto wrong=two;wrong.digest[0]^=1;CHECK(seal(port,reboot,fresh,wrong,H::Action::save,true)!=ok);
    reboot.scope[0]^=1;CHECK(seal(port,reboot,fresh,two,H::Action::save,true)!=ok);reboot.scope=scope;
    auto saved=durable;durable=initial;CHECK(seal(port,reboot,fresh,two,H::Action::save)!=ok);durable=saved;
    CHECK(!media.owner && !media.reserved && !reboot.reserved);
    std::printf("checkpoint: %zu cut/retry cases, %zu single-bit corruptions, false/lost ACK and reboot\n",2*(Record::Bytes{}.size()+2),Record::Bytes{}.size()*8);
    return 0;
}
// Same two-slot bound OTA fixture, now using an actual SHA-256 checkpoint
// rather than requiring the retired origin selector to still be present.
struct CheckpointOta : HistoryOtaBackend {
    ProofMedia witness;Checkpoint::Workspace witness_work;
    Hash scope{};Endpoint origin{};Port* mount_port{};const void* mount_store{};
    Status claim(std::size_t n) noexcept {
        if(n>SIZE_MAX-sizeof(Checkpoint::Workspace)) return Status::resource_limit;
        return HistoryOtaBackend::claim(n+sizeof(Checkpoint::Workspace));
    }
    Status claim() noexcept {return claim(0);}
    Status verify_catalog_continuity(const IntentJournalEntry& retired,const OtaSelection& current,std::uint64_t left) noexcept {
        if(!held || !left || facts.media.selected!=current || facts.media.floor!=floor_of(current) ||
            retired.intent.candidate!=facts.running || !history_matches(facts.running.slot,current)) return Status::conflict;
        IntentJournalCodec::Record::Bytes raw{};if(IntentJournalCodec::encode(raw,retired)!=ok) return Status::conflict;
        raw[IntentJournalCodec::Record::marker_offset]=IntentJournalCodec::Record::committed;
        const auto* old=exact(retired.intent.ticket.after);const auto* next=exact(current);
        if(!old || !next || sha(raw)!=scope || !Checkpoint::equal(origin,{floor(retired.intent.ticket.after),sha(*old)})) return Status::conflict;
        auto& media=histories[facts.running.slot];ProofBackend proof{media,witness,scope,origin};
        if(media.owner) {
            if(media.owner!=mount_owner || !mount_port || !mount_store) return Status::busy;
            const auto s=Checkpoint::run(*mount_port,mount_store,proof,witness_work,scope,origin,{floor(current),sha(*next)},H::Action::save,left,true);
            if(s==ok) ++continuity_proofs;
            return s;
        }
        media.delegated=true;Port port(media,history_scratch,lineage,capacity);
        if(!port.claim(this)){media.delegated=false;return Status::busy;}
        const auto s=Checkpoint::run(port,this,proof,witness_work,scope,origin,{floor(current),sha(*next)},H::Action::save,left,true);
        port.release(this);media.delegated=false;if(s==ok) ++continuity_proofs;return s;
    }
    Status verify_retirement(const RetiredReadyFacts& f,std::uint64_t left) noexcept {
        if(!held || !ready_workspace) return Status::unauthorized;
        return IntentJournal::verify_retired_claimed(*this,*ready_workspace,f.release,f.media.selected,f.running,left);
    }
    bool release_history(const InstallIntent& i,const std::array<std::uint8_t,1>& sig) noexcept {
        if(!retention || claim()!=ok) return false;
        struct Done {CheckpointOta& b;~Done(){b.release();}} done{*this};
        if(!history_matches(i.running.slot,i.ticket.before) || verify_signature(i.manifest,sig)!=ok ||
            facts.media.ticket!=OtaCodec::Ticket::Bytes{} ||
            IntentJournal::verify_retired_claimed(*this,*ready_workspace,facts.release,facts.media.selected,facts.running,100)!=ok) return false;
        recyclable[i.running.slot]=true;return true;
    }
};
static CheckpointOta device;
int integrated_checkpoint() {
    auto& b=device;CHECK(b.initialize_history());
    b.facts.running=b.facts.boot=slot0;b.facts.release={1,lineage,HistoryOtaBackend::same_schema_manifest(1)};
    b.facts.media.selected=b.selections[0];b.facts.media.floor=floor_of(b.selections[0]);b.facts.media.running=digest(1);
    b.facts.media.state=ImageState::valid;b.facts.boot_epoch=1;b.facts.policy_epoch=2;b.facts.maintenance=true;
    auto first=b.request(2);CHECK(InstallIntentCodec::valid_intent(first));b.seed(first);
    const std::array<std::uint8_t,1> sig{42};IntentJournal::Workspace journal;IntentWorkspace binding;OtaInstaller<1024>::Scratch scratch;
    b.ready_workspace=&journal;using Bound=IntentBoundOta<1024>;
    auto ready=[&]() noexcept {return RetiredReady::observe(b,b.facts.release,b.facts.media.selected,sig,100);};
    auto update=[&](const InstallIntent& i) noexcept -> bool {
        const auto start=b.anchor;const auto v=i.ticket.after.binding.image[0];
        if(IntentJournal::advance(b,journal,start,i,IntentPhase::active,sig,100)!=ok) return false;
        Source source{v};if(Bound::install(b,source,scratch,binding,i,sig,100)!=ok || source.offset!=image_size ||
            Bound::reconcile(b,binding,i,sig,100)!=ok || !b.reboot() || !b.stage_history(i)) return false;
        if(Bound::stage(b,binding,i,sig,100)!=ok) return false;
        for(unsigned phase=0;phase<4;++phase) {b.lost_step=true;auto r=Bound::step(b,binding,i,sig,100);b.lost_step=false;++b.facts.boot_epoch;
            if(r.status()!=Status::timeout || !b.history_matches(i.running.slot,i.ticket.before) || !b.history_matches(i.candidate.slot,i.ticket.after,true)) return false;}
        auto r=Bound::step(b,binding,i,sig,100);
        if(!r.ok() || r.get()->action!=BootAction::new_ready || b.facts.release!=completed(i)) return false;
        return IntentJournal::advance(b,journal,start+1,i,IntentPhase::retired,sig,100)==ok &&
            IntentJournal::clear_retired_ticket(b,journal,start+2,sig,100)==ok && ready().ok();
    };
    CHECK(update(first));auto retired=IntentJournal::inspect(b,journal,100);CHECK(retired.ok());
    IntentJournalCodec::Record::Bytes raw{};CHECK(IntentJournalCodec::encode(raw,*retired.get())==ok);
    raw[IntentJournalCodec::Record::marker_offset]=IntentJournalCodec::Record::committed;b.scope=sha(raw);
    auto& media=b.histories[b.facts.running.slot];Port port(media,b.history_scratch,lineage,capacity);Snapshot live{};
    CHECK(observe(port,live)==ok);b.origin=endpoint(live);ProofBackend proof{media,b.witness,b.scope,b.origin};
    CHECK(seal(port,proof,b.witness_work,b.origin,H::Action::save)==ok);
    Gate gate{proof,b.witness_work};media.gate=&Gate::check;media.gate_context=&gate;
    const auto original=live;
    auto edit=[&](unsigned step) noexcept {
        Store store(port,10+step,capacity,live.state.floor.generation);
        if(store.recover()!=ok) return false;
        auto st=store.stamp();if(!st.ok()) return false;
        if(step==0){auto r=store.create(*st.get(),scene(20));return r.ok() && r.get()->id==2;}
        if(step==2 || step==6){auto r=store.replace(*st.get(),2,scene(21));return r.ok();}
        auto r=store.erase(*st.get(),1);return r.ok();
    };
    for(unsigned step=0;step<8;++step){
        const auto action=step==1?H::Action::pin:step==4?H::Action::undo:step==5?H::Action::release:H::Action::save;
        if(action==H::Action::save){CHECK(edit(step));}
        else {CHECK(port.maintain(live.state.floor,action,[](H::Action) noexcept {return ok;})==ok);}
        CHECK(observe(port,live)==ok);CHECK(seal(port,proof,b.witness_work,endpoint(live),action)==ok);
        if(step==2){
            // Same floor and active catalog, substituted retained record with
            // a valid CRC. The anchored state hash must still veto it.
            auto& retained=media.bytes.data[live.state.retained];const auto saved=retained;
            Catalog changed{};for(std::size_t k=0;k<changed.size();++k) changed[k]=retained[H::Data::payload_offset+8+k];
            CHECK(Cat::replace(changed,1,scene(99),capacity)==ok);
            std::array<std::uint8_t,8+Cat::byte_size> payload{};
            for(std::size_t k=0;k<8;++k) payload[k]=retained[H::Data::payload_offset+k];
            for(std::size_t k=0;k<changed.size();++k) payload[k+8]=changed[k];
            CHECK(H::Data::encode(retained,live.state.retained_generation,1,payload)==ok);
            retained[H::Data::marker_offset]=H::Data::committed;
            CHECK(seal(port,proof,b.witness_work,endpoint(live),action,true)==Status::conflict); // retained identity veto
            const auto before=media.writes;CHECK(!edit(3) && media.writes==before);
            retained=saved;
        }
    }
    CHECK(live.state.floor.sequence==original.state.floor.sequence+8 && prove(port,original,live,H::Action::save)!=ok);
    const auto current=b.bind(2,live.state.floor,live.catalog);CHECK(valid(current));
    b.selections[b.facts.running.slot]=current;b.facts.media.selected=current;b.facts.media.floor=floor_of(current);
    CHECK(ready().ok() && b.continuity_proofs>0);
    {Store store(port,99,capacity,current.binding.generation);
        auto permit=[&](luma::storage::CatalogStamp stamp,std::span<const std::uint8_t> bytes) noexcept {
            if(stamp.epoch!=99 || stamp.generation!=current.binding.generation || sha(bytes)!=sha(live.catalog)) return Status::conflict;
            b.mount_owner=media.owner;b.mount_port=&port;b.mount_store=&store;
            const auto r=ready();b.mount_owner=nullptr;b.mount_port=nullptr;b.mount_store=nullptr;
            return r.ok()?ok:r.status();
        };
        CHECK(store.recover_committed_checked(permit)==ok);auto stamp=store.stamp();CHECK(stamp.ok());
        auto r=store.resolve(*stamp.get(),2);CHECK(r.ok() && *r.get()==scene(21));}
    CHECK(!b.release_history(first,sig));b.retention=true;CHECK(b.release_history(first,sig));
    const auto second=b.request(3);CHECK(InstallIntentCodec::valid_intent(second));
    auto saved=b.witness;b.witness.slots[b.witness.slot][0]^=1;
    CHECK(!ready().ok() && IntentJournal::advance(b,journal,2,second,IntentPhase::active,sig,100)!=ok && b.anchor==2);b.witness=saved;
    CHECK(update(second));media.gate=nullptr;media.gate_context=nullptr;CHECK(b.anchor==4 && b.boots==2 && b.chunks==2*((image_size+1023)/1024));
    const auto& final_media=b.histories[b.facts.running.slot];auto f=F::recover(final_media.floors,lineage);CHECK(f.ok());
    auto actual=H::read(final_media.bytes,f.get()->floor,capacity);CHECK(actual.ok() && *actual.get()==live.catalog);
    auto two=Cat::lookup_encoded(*actual.get(),2,capacity);CHECK(two.ok() && *two.get()==scene(21) && !Cat::lookup_encoded(*actual.get(),1,capacity).ok());
    CHECK(f.get()->floor.next_id==3 && b.claims==b.releases && !b.held);
    std::printf("two full OTA transitions, eight actual intervening catalog transitions, %u chunks, %u checkpoint proofs\n",b.chunks,b.continuity_proofs);
    return 0;
}
} // namespace
int main(){if(auto s=checkpoint_cases();s!=0) return s;return integrated_checkpoint();}
