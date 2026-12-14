#pragma once
#include "luma/lifecycle/ota_install.hpp"
#include "luma/lifecycle/signed_ota_handoff.hpp"

namespace luma::lifecycle {
// Immutable original intent. Not an authorization or proof of signature.
struct InstallIntent {
    ReleaseState predecessor{};
    ManifestCodec::Bytes manifest{};
    OtaTicket ticket{};
    OtaPartition running{},candidate{};
    constexpr bool operator==(const InstallIntent&) const noexcept=default;
};
class InstallIntentCodec final {
    template<class B> static void put(B& b,std::size_t o,std::uint64_t v,unsigned n) noexcept {
        for(unsigned i=0;i<n;++i) b[o+i]=static_cast<std::uint8_t>(v>>(8U*i));
    }
    template<class B> static std::uint64_t get(const B& b,std::size_t o,unsigned n) noexcept {
        std::uint64_t v=0;for(unsigned i=0;i<n;++i) v|=std::uint64_t{b[o+i]}<<(8U*i);return v;
    }
    static bool partition(OtaPartition p) noexcept {
        return p.slot<2 && p.offset && p.size && p.size<=UINT32_MAX-p.offset;
    }
public:
    // Canonical LE predecessor (120), manifest (104), nested committed ticket
    // (205), running and candidate partitions (9 each). No object padding.
    using Record=contracts::StorageRecord<447>;
    static bool valid_intent(const InstallIntent& i) noexcept {
        if(!valid(i.ticket) || !release_valid(i.predecessor) || i.predecessor.sequence==UINT64_MAX ||
           i.predecessor.lineage!=i.ticket.before.binding.lineage || !partition(i.running) || !partition(i.candidate) ||
           i.running.slot==i.candidate.slot || !(i.running.offset+i.running.size<=i.candidate.offset ||
               i.candidate.offset+i.candidate.size<=i.running.offset)) return false;
        auto before=ManifestCodec::decode(i.predecessor.manifest);auto after=ManifestCodec::decode(i.manifest);
        if(!before.ok() || !after.ok()) return false;
        const auto& a=*before.get();const auto& b=*after.get();
        return release_advances(i.predecessor,{i.predecessor.sequence+1,i.predecessor.lineage,i.manifest}) &&
            a.image==i.ticket.before.binding.image && a.write_schema==i.ticket.before.binding.schema && a.bytes<=i.running.size &&
            b.image==i.ticket.after.binding.image && b.write_schema==i.ticket.after.binding.schema && b.bytes<=i.candidate.size &&
            a.write_schema>=b.read_min && a.write_schema<=b.read_max;
    }
    static Status encode(Record::Bytes& out,const InstallIntent& i) noexcept {
        if(!valid_intent(i)) return Status::invalid;
        std::array<std::uint8_t,447> p{};put(p,0,i.predecessor.sequence,8);put(p,8,i.predecessor.lineage,8);
        for(std::size_t k=0;k<104;++k) {p[16+k]=i.predecessor.manifest[k];p[120+k]=i.manifest[k];}
        OtaCodec::Ticket::Bytes ticket{};if(auto s=OtaCodec::encode(ticket,i.ticket);s!=Status::ok) return s;
        ticket[OtaCodec::Ticket::marker_offset]=OtaCodec::Ticket::committed;
        for(std::size_t k=0;k<ticket.size();++k) p[224+k]=ticket[k];
        put(p,429,i.running.offset,4);put(p,433,i.running.size,4);p[437]=i.running.slot;
        put(p,438,i.candidate.offset,4);put(p,442,i.candidate.size,4);p[446]=i.candidate.slot;
        return Record::encode(out,i.predecessor.sequence+1,1,p);
    }
    static Result<InstallIntent> decode(const Record::Bytes& b) noexcept {
        using R=Result<InstallIntent>;auto meta=Record::inspect(b,true);if(!meta.ok()) return R::failure(meta.status());
        if(meta.get()->schema!=1 || meta.get()->length!=447) return R::failure(Status::unsupported);
        const auto p=std::span<const std::uint8_t>(b).subspan(Record::payload_offset,447);
        InstallIntent i{};i.predecessor.sequence=get(p,0,8);i.predecessor.lineage=get(p,8,8);
        for(std::size_t k=0;k<104;++k) {i.predecessor.manifest[k]=p[16+k];i.manifest[k]=p[120+k];}
        OtaCodec::Ticket::Bytes raw{};for(std::size_t k=0;k<raw.size();++k) raw[k]=p[224+k];
        auto t=OtaCodec::decode(raw);if(!t.ok()) return R::failure(t.status());i.ticket=*t.get();
        i.running={static_cast<std::uint32_t>(get(p,429,4)),static_cast<std::uint32_t>(get(p,433,4)),p[437]};
        i.candidate={static_cast<std::uint32_t>(get(p,438,4)),static_cast<std::uint32_t>(get(p,442,4)),p[446]};
        if(!valid_intent(i) || meta.get()->generation!=i.predecessor.sequence+1) return R::failure(Status::conflict);
        return R::success(std::move(i));
    }
};
// One immutable committed record, no retirement/overwrite API. Caller-owned
// scratch, same-task serialized. Trusted backend read_intent must read every
// byte, commit_intent must compare full expected raw bytes and actual facts,
// hold resource/maintenance/trust proof and verify staged then committed bytes.
// An uncommitted record is NOT proof that a prior committed record never existed;
// backend must separately authorize initial/torn-initial reuse. No autoformat.
class IntentWorkspace final {
    friend class IntentLease;
    friend class IntentPolicy;
    InstallIntentCodec::Record::Bytes staged_{},observed_{};
    bool busy_{};
public:
    IntentWorkspace() noexcept=default;
    IntentWorkspace(const IntentWorkspace&)=delete;
    IntentWorkspace& operator=(const IntentWorkspace&)=delete;
};
class IntentLease final {
    IntentWorkspace& w_;
public:
    const bool acquired;
    explicit IntentLease(IntentWorkspace& w) noexcept:w_(w),acquired(!w.busy_) {if(acquired) w.busy_=true;}
    ~IntentLease(){if(acquired) w_.busy_=false;}
    IntentLease(const IntentLease&)=delete;
    IntentLease& operator=(const IntentLease&)=delete;
};
class IntentPolicy final {
    using R=InstallIntentCodec::Record;
    const InstallIntent& i_;
    IntentWorkspace& w_;
    bool exact() const noexcept {
        if(w_.observed_[R::marker_offset]!=R::committed) return false;
        for(std::size_t k=0;k<R::marker_offset;++k) if(w_.observed_[k]!=w_.staged_[k]) return false;
        return true;
    }
    bool matches(const InstallFacts& f,const ManifestCodec::Bytes& raw) const noexcept {
        return raw==i_.manifest && f.release==i_.predecessor && f.selected==i_.ticket.before &&
            f.running==i_.running && f.candidate==i_.candidate;
    }
    template<class B> Status read(B& b) noexcept {
        static_assert(noexcept(b.read_intent(w_.observed_)));
        // Complement the expected committed record to catch short/false reads.
        for(std::size_t k=0;k<R::marker_offset;++k) w_.observed_[k]=static_cast<std::uint8_t>(w_.staged_[k]^0xffU);
        w_.observed_[R::marker_offset]=static_cast<std::uint8_t>(R::committed^0xffU);
        return b.read_intent(w_.observed_);
    }
public:
    IntentPolicy(const InstallIntent& i,IntentWorkspace& w) noexcept:i_(i),w_(w) {}
    Status encode() noexcept {return InstallIntentCodec::encode(w_.staged_,i_);}
    constexpr std::size_t workspace_bytes() const noexcept {return sizeof(IntentWorkspace);}
    template<class B> Status check_record(B& b) noexcept {
        if(auto s=read(b);s!=Status::ok) return s;
        return exact()?Status::ok:Status::conflict;
    }
    template<class B> Status check(B& b,const InstallFacts& f,const ManifestCodec::Bytes& raw) noexcept {
        if(!matches(f,raw)) return Status::conflict;
        return check_record(b);
    }
    template<class B> Status prepare(B& b,const InstallFacts& f,const ManifestCodec::Bytes& raw,std::uint64_t left) noexcept {
        static_assert(noexcept(b.commit_intent(f,w_.observed_,w_.staged_,left)));
        if(!matches(f,raw)) return Status::conflict;
        if(auto s=read(b);s!=Status::ok) return s;
        if(exact()) return Status::ok;
        if(w_.observed_[R::marker_offset]!=0) return Status::conflict;
        // The backend, not the marker alone, authorizes an initial write.
        if(auto s=b.commit_intent(f,w_.observed_,w_.staged_,left);s!=Status::ok) return s;
        return check_record(b);
    }
};
// Explicit higher-level composition. Legacy lower-level primitives are not
// qualified as a product path. No intent is a cached grant.
class BoundHandoffPolicy final {
    const InstallIntent& i_;
    IntentPolicy intent_;
    SignedHandoffPolicy signed_;
    std::uint64_t budget_,start_{},last_{};
    OtaAdmissionFacts authorized_{};
    template<class B> bool within(B& b) noexcept {
        const auto now=b.now_us();
        if(now<last_ || now-start_>=budget_) return false;
        last_=now;return true;
    }
    template<class B> Status binding(B& b,const OtaFacts& f,const OtaTicket& t,OtaAdmissionFacts& observed) noexcept {
        if(t!=i_.ticket) return Status::conflict;
        if(auto s=intent_.check_record(b);s!=Status::ok) return s;
        auto r=b.observe_release();if(!r.ok()) return r.status();
        const ReleaseState next{i_.predecessor.sequence+1,i_.predecessor.lineage,i_.manifest};
        if(*r.get()!=i_.predecessor && !(*r.get()==next && f.state==ImageState::valid &&
            f.selected==t.after && f.floor==floor_of(t.after))) return Status::conflict;
        auto a=b.observe();if(!a.ok()) return a.status();
        if(a.get()->previous!=i_.running || a.get()->candidate!=i_.candidate) return Status::conflict;
        OtaFacts live{};if(auto s=b.observe(live);s!=Status::ok) return s;
        if(live!=f) return Status::conflict;
        observed=*a.get();return Status::ok;
    }
public:
    BoundHandoffPolicy(const InstallIntent& i,IntentPolicy p,std::span<const std::uint8_t> sig,std::uint64_t budget) noexcept
        :i_(i),intent_(p),signed_(i.manifest,sig,i.ticket,budget),budget_(budget) {}
    constexpr std::size_t workspace_bytes() const noexcept {return intent_.workspace_bytes();}
    template<class B> Status authorize(B& b,const OtaFacts& f,const OtaTicket& t) noexcept {
        start_=last_=b.now_us();
        if(auto s=binding(b,f,t,authorized_);s!=Status::ok) return s;
        if(!within(b)) return Status::timeout;
        if(auto s=signed_.authorize(b,f,t);s!=Status::ok) return s;
        OtaAdmissionFacts latest{};if(auto s=binding(b,f,t,latest);s!=Status::ok) return s;
        if(latest!=authorized_) return Status::conflict;
        return within(b)?Status::ok:Status::timeout;
    }
    template<class B> Result<bool> finish(B& b,const OtaFacts& f,const OtaTicket& t) noexcept {
        OtaAdmissionFacts latest{};if(auto s=binding(b,f,t,latest);s!=Status::ok) return Result<bool>::failure(s);
        if(latest!=authorized_) return Result<bool>::failure(Status::conflict);
        if(!within(b)) return Result<bool>::failure(Status::timeout);
        auto done=signed_.finish(b,f,t);if(!done.ok()) return done;
        if(!*done.get()) {
            auto m=ManifestCodec::decode(i_.manifest);if(!m.ok()) return Result<bool>::failure(m.status());
            authorized_.release_floor=m.get()->release;authorized_.security_floor=m.get()->security_version;
        }
        if(auto s=binding(b,f,t,latest);s!=Status::ok) return Result<bool>::failure(s);
        if(latest!=authorized_) return Result<bool>::failure(Status::conflict);
        if(!within(b)) return Result<bool>::failure(Status::timeout);
        return done;
    }
};
// Workspace lifetime covers each synchronous call. Installer claim budgets
// both scratch objects; handoff claim receives IntentWorkspace bytes and must budget
// all other simultaneous cold-path resources before returning success.
template<std::size_t Chunk=1024> class IntentBoundOta final {
    using I=OtaInstaller<Chunk>;
public:
    template<class B,class S> static Status install(B& b,S& source,typename I::Scratch& scratch,IntentWorkspace& w,
            const InstallIntent& i,std::span<const std::uint8_t> sig,std::uint64_t budget) noexcept {
        IntentLease l(w);if(!l.acquired) return Status::busy;
        IntentPolicy p(i,w);if(auto s=p.encode();s!=Status::ok) return s;
        return I::install(b,source,scratch,i.manifest,sig,budget,p);
    }
    template<class B> static Status reconcile(B& b,IntentWorkspace& w,const InstallIntent& i,
            std::span<const std::uint8_t> sig,std::uint64_t budget) noexcept {
        IntentLease l(w);if(!l.acquired) return Status::busy;
        IntentPolicy p(i,w);if(auto s=p.encode();s!=Status::ok) return s;
        return I::reconcile(b,i.manifest,sig,i.ticket,i.predecessor,i.candidate,budget,p);
    }
    template<class B> static Status stage(B& b,IntentWorkspace& w,const InstallIntent& i,
            std::span<const std::uint8_t> sig,std::uint64_t budget) noexcept {
        IntentLease l(w);if(!l.acquired) return Status::busy;
        IntentPolicy p(i,w);if(auto s=p.encode();s!=Status::ok) return s;
        OtaHandoff<B,BoundHandoffPolicy> h(b,{i,p,sig,budget});return h.stage(i.ticket);
    }
    template<class B> static Result<BootDecision> step(B& b,IntentWorkspace& w,const InstallIntent& i,
            std::span<const std::uint8_t> sig,std::uint64_t budget) noexcept {
        using R=Result<BootDecision>;
        IntentLease l(w);if(!l.acquired) return R::failure(Status::busy);
        IntentPolicy p(i,w);if(auto s=p.encode();s!=Status::ok) return R::failure(s);
        OtaHandoff<B,BoundHandoffPolicy> h(b,{i,p,sig,budget});return h.step();
    }
};
} // namespace luma::lifecycle
