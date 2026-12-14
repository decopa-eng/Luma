#include "intent_journal_fixture.hpp"
int main() {
    const auto i=intent(1),j=intent(2);const std::array<std::uint8_t,1> sig{42};
    IntentJournal::Workspace w;Backend b;b.before(i);b.ready_workspace=&w;
    auto run=[&](std::uint64_t seq,const InstallIntent& x,IntentPhase p) noexcept {return IntentJournal::advance(b,w,seq,x,p,sig,100);};
    auto clean=[&]() noexcept {return !b.held && b.claims==b.releases;};
    auto ready=[&]() noexcept {return RetiredReady::observe(b,b.facts.release,b.facts.media.selected,sig,100);};
    const auto blank=b;
    R::Bytes encoded{};CHECK(C::encode(encoded,{1,IntentPhase::active,i})==ok);encoded[R::marker_offset]=R::committed;
    auto decoded=C::decode(encoded);CHECK(decoded.ok() && decoded.get()->intent==i);
    for(std::size_t k=0;k<encoded.size();++k) for(unsigned bit=0;bit<8;++bit){auto corrupt=encoded;corrupt[k]^=static_cast<std::uint8_t>(1U<<bit);CHECK(!C::decode(corrupt).ok());}
    CHECK(run(0,i,IntentPhase::retired)==Status::conflict && b.writes==0 && clean());
    for(std::size_t cut=0;cut<=R::marker_offset+2;++cut){b=blank;b.cut=cut;
        CHECK(run(0,i,IntentPhase::active)==Status::timeout && b.anchor==0 && clean());
        b.cut=SIZE_MAX;CHECK(run(0,i,IntentPhase::active)==ok && b.anchor==1 && clean());
        auto seen=IntentJournal::inspect(b,w,100);CHECK(seen.ok() && seen.get()->intent==i && seen.get()->phase==IntentPhase::active);
    }
    b=blank;b.false_record=true;CHECK(run(0,i,IntentPhase::active)==Status::conflict && b.anchor==0 && b.anchor_attempts==0 && clean());
    b=blank;b.short_read=true;CHECK(run(0,i,IntentPhase::active)==Status::conflict && b.writes==0 && clean());
    b=blank;b.bad_signature=true;CHECK(run(0,i,IntentPhase::active)==Status::unauthorized && b.writes==0 && clean());
    b=blank;b.false_anchor=true;CHECK(run(0,i,IntentPhase::active)==Status::conflict && b.anchor==0 && clean());
    b.false_anchor=false;CHECK(run(0,i,IntentPhase::active)==ok && b.writes==1 && b.anchor==1);
    b=blank;b.lost_anchor=true;CHECK(run(0,i,IntentPhase::active)==Status::timeout && b.anchor==1 && clean());
    b.lost_anchor=false;CHECK(run(0,i,IntentPhase::active)==Status::conflict && b.writes==1);
    auto reconciled=IntentJournal::inspect(b,w,100);CHECK(reconciled.ok() && reconciled.get()->intent==i && clean());
    const auto active=b;
    CHECK(run(1,i,IntentPhase::retired)==Status::conflict && b.anchor==1 && b.writes==1);
    CHECK(b.finish(i));const auto finished=b;
    auto changed=i;auto prior=ManifestCodec::decode(changed.predecessor.manifest);
    CHECK(prior.ok());--prior.get()->rev_min;auto prior_raw=ManifestCodec::encode(*prior.get());
    CHECK(prior_raw.ok());changed.predecessor.manifest=*prior_raw.get();
    CHECK(run(1,changed,IntentPhase::retired)==Status::conflict && b.anchor==1);
    for(std::size_t cut=0;cut<=R::marker_offset+2;++cut){b=finished;b.cut=cut;
        CHECK(run(1,i,IntentPhase::retired)==Status::timeout && b.anchor==1 && clean());
        b.cut=SIZE_MAX;CHECK(run(1,i,IntentPhase::retired)==ok && b.anchor==2 && clean());
        auto seen=IntentJournal::inspect(b,w,100);CHECK(seen.ok() && seen.get()->phase==IntentPhase::retired && seen.get()->intent==i);
    }
    b=finished;b.lost_anchor=true;CHECK(run(1,i,IntentPhase::retired)==Status::timeout && b.anchor==2 && clean());
    b.lost_anchor=false;CHECK(!ready().ok()); // actual ticket clear is separate
    const auto preclear=b;
    b.false_clear=true;CHECK(IntentJournal::clear_retired_ticket(b,w,2,sig,100)==Status::conflict && !ready().ok());
    b=preclear;b.partial_clear=true;CHECK(IntentJournal::clear_retired_ticket(b,w,2,sig,100)==Status::timeout && !ready().ok());
    b.partial_clear=false;CHECK(IntentJournal::clear_retired_ticket(b,w,2,sig,100)==Status::conflict);
    b=preclear;b.lost_clear=true;CHECK(IntentJournal::clear_retired_ticket(b,w,2,sig,100)==Status::timeout && ready().ok());
    b.lost_clear=false;CHECK(IntentJournal::clear_retired_ticket(b,w,2,sig,100)==ok && b.clears==1 && clean());
    const auto retired=b;const auto writes=b.writes,anchors=b.anchors;
    for(unsigned n=0;n<16;++n) CHECK(ready().ok() && b.writes==writes && b.anchors==anchors && clean());
    CHECK(run(2,j,IntentPhase::active)==Status::unauthorized && b.writes==writes && b.anchor==2);
    b.retention=true;changed=j;++changed.ticket.before.binding.next_id;
    b.facts.media.selected=changed.ticket.before;b.facts.media.floor=floor_of(changed.ticket.before);
    CHECK(run(2,changed,IntentPhase::active)==Status::conflict && b.writes==writes);
    b=retired;b.retention=true;
    const auto rotatable=b;
    for(std::size_t cut=0;cut<=R::marker_offset+2;++cut){b=rotatable;b.cut=cut;
        CHECK(run(2,j,IntentPhase::active)==Status::timeout && b.anchor==2 && clean());
        // Prior active record untouched only at cut 0. A staged replacement
        // vetoes readiness until the exact journal operation is reconciled.
        CHECK(ready().ok()==(cut==0));
        b.cut=SIZE_MAX;b.retention=false;CHECK(run(2,j,IntentPhase::active)==Status::unauthorized && b.anchor==2);
        b.retention=true;CHECK(run(2,j,IntentPhase::active)==ok && b.anchor==3 && clean());
        auto seen=IntentJournal::inspect(b,w,100);CHECK(seen.ok() && seen.get()->phase==IntentPhase::active && seen.get()->intent==j);
    }
    b=rotatable;b.lost_record=true;CHECK(run(2,j,IntentPhase::active)==Status::timeout && b.anchor==2 && !ready().ok());
    changed=j;++changed.ticket.after.binding.next_id; b.lost_record=false;
    CHECK(run(2,changed,IntentPhase::active)==Status::conflict && b.anchor==2);
    CHECK(run(2,j,IntentPhase::active)==ok && b.anchor==3);
    CHECK(!ready().ok());CHECK(b.finish(j));CHECK(run(3,j,IntentPhase::retired)==ok && b.anchor==4);
    CHECK(IntentJournal::clear_retired_ticket(b,w,4,sig,100)==ok);CHECK(ready().ok() && b.facts.media.selected==j.ticket.after && clean());
    // Same persistent journal across both modeled transitions; no firmware
    // bytes were written, and finish() supplies synthetic completion facts.
    const auto second_retired=b;
    b.slots[0][R::crc_offset]^=1;CHECK(!ready().ok());b=second_retired;
    b.slots[1][R::crc_offset]^=1;CHECK(!ready().ok());b=second_retired;
    auto alternate=j;++alternate.ticket.after.binding.next_id;R::Bytes raw{};
    CHECK(C::encode(raw,{4,IntentPhase::retired,alternate})==ok);raw[R::marker_offset]=R::committed;b.slots[0]=raw;
    CHECK(!IntentJournal::inspect(b,w,100).ok());b=second_retired;
    b.deny_anchor=true;CHECK(!ready().ok());b=second_retired;b.deny_current=true;CHECK(!ready().ok());
    b=active;b.facts.policy_epoch=0;CHECK(run(1,i,IntentPhase::retired)==Status::unauthorized && clean());
    b=finished;b.facts.media.floor.next_id--;CHECK(run(1,i,IntentPhase::retired)==Status::conflict && clean());
    b=finished;b.facts.media.ticket={};CHECK(run(1,i,IntentPhase::retired)==Status::conflict && clean());
    b=finished;b.facts.maintenance=false;CHECK(run(1,i,IntentPhase::retired)==Status::busy && clean());
    for(unsigned phase=1;phase<=3;++phase){b=finished;b.revoke_at=b.authorizations+phase;
        CHECK(run(1,i,IntentPhase::retired)==Status::conflict && b.anchor==1 && clean());
        b=finished;b.late_at=b.authorizations+phase;CHECK(run(1,i,IntentPhase::retired)==Status::timeout && b.anchor==1 && clean());}
    b=retired;CHECK(run(1,i,IntentPhase::retired)==Status::conflict && clean());
    CHECK(run(UINT64_MAX,j,IntentPhase::active)==Status::invalid && clean());
    std::printf("intent journal: %zu cuts x3 with exact retry, %zu bit corruptions, two modeled journal cycles, 16 repeated ready reads; record=%zu workspace=%zu entry=%zu facts=%zu B\n",R::marker_offset+3,encoded.size()*8,sizeof(R::Bytes),sizeof(w),sizeof(IntentJournalEntry),sizeof(IntentJournalFacts));
}
