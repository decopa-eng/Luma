#include "mqtt_initial_publication.hpp"
#include "mqtt_preset_ingress.hpp"
#include "mqtt_light_ingress.hpp"
#include "applied_light_observation.hpp"
#include "ledger_light_commit.hpp"
#include "luma/control/light_scene_owner.hpp"
#include <cstdio>

using namespace luma::app;
using namespace luma::contracts;
using namespace luma::control;
using namespace luma::storage;
using namespace luma::network;
using namespace luma::resources;
using Cat=PresetCatalog<3>;
using Owner=LightIntentOwner<>;
using Ledger=ReservationLedger<4>;
using K=PublicationKind;
using P=BootstrapPhase;
constexpr auto ok=Status::ok;
static unsigned checks{};
#define CHECK(...) do {++checks;if (!(__VA_ARGS__)) {std::fprintf(stderr,"check %u line %d\n",checks,__LINE__);return 2;}} while(false)
constexpr CatalogRequest request{{ControlTransport::home_assistant,1,10},7,100,{11,1},0};
// Native policy and medium fixtures, not TLS, durable storage or TX proof.
struct Gate {
    Owner owner{7,200,{1,2,3},300};
    std::uint64_t now{1};bool commands{},scope{true},catalog{true},quiescent{};
    std::uint64_t now_us() const noexcept {return now;}
    std::uint64_t epoch() const noexcept {return 7;}
    bool verified(std::uint64_t s,const MqttTopics&) const noexcept {return s==10;}
    bool closed(std::uint64_t s) const noexcept {return s==10 && quiescent;}
    bool ready(std::uint64_t s) const noexcept {return s==10 && commands;}
    bool permits_ingress(std::uint64_t s,TopicRole,std::string_view) const noexcept {return ready(s) && scope;}
    bool permits_publish(const CatalogRequest& r,K) const noexcept {return r.peer.principal==1 && r.peer.session==10 && scope;}
    bool permits_publish(std::uint64_t s,K,std::string_view) const noexcept {return s==10 && scope;}
    bool permits_subscribe(std::uint64_t s,TopicRole,std::string_view) const noexcept {return s==10 && scope;}
    bool permits(const CatalogRequest& r,CatalogAction) const noexcept {return r.peer.principal==1 && r.peer.session==10 && catalog;}
    bool write_ready(const CatalogRequest&) const noexcept {return true;}
};
struct Medium {
    Gate& gate;Cat::Bytes data{Cat::empty()};const void* owner{};std::uint64_t generation{1};
    bool off_on_read{},lost_ack{};unsigned reads{};
    bool claim(const void* p) noexcept {if(owner) return false;owner=p;return true;}
    void release(const void* p) noexcept {if(owner==p) owner=nullptr;}
    Status read(const void* p,Cat::Bytes& b,std::uint64_t& g) noexcept {
        if(owner!=p) return Status::unauthorized;
        ++reads;b=data;g=generation;
        if(off_on_read) {auto s=gate.owner.snapshot().stamp;(void)gate.owner.apply({PowerIntent::off,{},{}},{s.epoch,s.off_fence,s.revision});off_on_read=false;}
        return ok;
    }
    Status commit(const void* p,std::uint64_t g,const Cat::Bytes& b) noexcept {
        if(owner!=p || g!=generation) return Status::conflict;
        data=b;++generation;return lost_ack?Status::timeout:ok;
    }
    Status matches(const void* p,std::uint64_t g,const Cat::Bytes& b) noexcept {
        return owner==p && g==generation && b==data?ok:Status::driver_fault;
    }
};
using Store=PresetStore<3,Medium>;
using Access=PresetCatalogAccess<Store,Gate,4>;
struct Auth {
    Gate& gate;Access& access;
    bool permits(const OwnerCommand& c) const noexcept {return gate.ready(c.peer.session) && gate.scope && c.peer.principal==1;}
    bool permits_preset(const OwnerCommand& c) noexcept {return access.permits_preset(c);}
};
struct Mute {Status mute() noexcept {return ok;}};
// This fixture explicitly separates logical admission from a simulated
// scene boundary. It does not attest RuntimeControl's atomic transaction.
struct Commit {
    static constexpr bool supports_preset_reference=true,supports_manual_reference=true;
    LedgerLightCommit<Owner,Ledger> logical;std::optional<OwnerCommand> pending;ControlStamp pending_stamp{};
    Commit(Owner& o,Ledger& l) noexcept :logical(o,l,{60,20}) {}
    Status apply(Owner& o,const OwnerCommand& c,CommandExpectation e,std::uint64_t now) noexcept {
        const auto s=logical.apply(o,c,e,now);if(s==ok) {pending=c;pending_stamp=o.snapshot().stamp;}return s;
    }
};
struct AdmissionKey {ControlStamp request;std::uint64_t applied_revision;};
struct Admission {AdmissionKey scene;std::uint64_t model_generation,resource_generation,expires_us;};
struct Root {
    Gate& gate;Access& access;LightSceneOwner<> scene{gate.owner};Ledger ledger{7,{120,40}};
    Auth auth{gate,access};Commit commit{gate.owner,ledger};Mute mute{};
    ScopedRequestAdmission<2,2,1,Owner,Auth,Commit,Mute> queue{gate.owner,auth,commit,mute,0,100};
    auto intent() const noexcept {return std::optional{gate.owner.snapshot()};}
    struct Endpoint {Root& root;CommandPeer peer;
        AdmissionReceipt submit(OwnerCommand c,std::uint64_t id) const noexcept {
            if(c.peer.session!=peer.session || c.peer.principal!=peer.principal || c.peer.transport!=peer.transport || id) return {Status::invalid};
            return root.queue.submit(c,id,root.gate.now);
        }
    };
    std::optional<Endpoint> endpoint(CommandPeer p) noexcept {return Endpoint{*this,p};}
    bool selection_report_ready(std::uint64_t e) const noexcept {return e==7;}
    PresetReference reported_selection(std::uint64_t e,std::uint64_t g) const noexcept {return scene.reported_selection(e,g);}
    Result<AppliedLightReport> applied_light_report(std::uint64_t e) const noexcept {
        if(e!=7) return Result<AppliedLightReport>::failure(Status::conflict);
        // OFF-only fixture for output quiescence, never a hardware claim.
        return observe_applied_light(gate.owner.snapshot(),scene.last_committed(),std::optional<Admission>{},false,true,gate.now);
    }
    Status boundary() noexcept {
        if(!commit.pending) return Status::conflict;
        const auto c=*commit.pending;commit.pending.reset();const auto intent=gate.owner.snapshot();
        const auto permit=[&]() noexcept {return auth.permits(c) && access.permits_preset(c)?ok:Status::unauthorized;};
        if(c.operation==CommandOperation::preset_manual) return scene.clear_preset_reference(commit.pending_stamp,permit);
        auto prepared=PreparedLightScene::prepare(intent,0);if(!prepared.ok()) return prepared.status();
        return scene.commit_preset_at_boundary(*prepared.get(),commit.pending_stamp,c.preset,c.patch,permit);
    }
};
using Startup=MqttInitialPublication<1200,Root,Access,Gate,CatalogRequest>;
struct WirePort {
    PublicationTicket ticket{};SubscriptionTicket sub{};std::array<char,1200> bytes{};std::size_t size{};
    K kind{};unsigned sends{},subs{};
    Result<std::uint16_t> publish(std::string_view,PublicationView v) noexcept {
        if(v.payload.size()>bytes.size() || !v.retain || v.qos!=1) return Result<std::uint16_t>::failure(Status::invalid);
        ++sends;ticket=v.ticket;kind=v.kind;size=v.payload.size();for(std::size_t i=0;i<size;++i) bytes[i]=v.payload[i];
        return Result<std::uint16_t>::success(std::uint16_t{9});
    }
    Result<std::uint16_t> subscribe(std::string_view,SubscriptionTicket t,unsigned qos) noexcept {
        ++subs;sub=t;return qos==1?Result<std::uint16_t>::success(std::uint16_t{9}):Result<std::uint16_t>::failure(Status::invalid);
    }
    std::string_view payload() const noexcept {return {bytes.data(),size};}
};
struct Fixture {
    Gate gate;Medium medium{gate};Store store{medium,11,300,1};Access access{store,gate,100};Root root{gate,access};
    MqttPresetIngress<Root,Access,Gate> preset;MqttLightIngress<Root,Gate> light;Startup startup;WirePort port;
    TopicText preset_topic{},light_topic{};std::array<char,1200> scratch{};
    explicit Fixture(const MqttTopics& t) noexcept :preset(root,access,gate,t,request),light(root,gate,t,request.peer,7,100),startup(root,access,gate,request,t,100) {
        auto p=t.topic(TopicRole::preset_set),l=t.topic(TopicRole::light_set);preset_topic=*p.get();light_topic=*l.get();
    }
    bool init() noexcept {
        auto p=ScenePresetCodec::encode({120,{4,5,6},{}},300),q=ScenePresetCodec::encode({80,{7,8,9},{}},300);
        return p.ok() && q.ok() && Cat::create(medium.data,*p.get(),300).ok() && Cat::create(medium.data,*q.get(),300).ok() && store.recover()==ok;
    }
    Status select(std::string_view token) noexcept {return preset.submit(10,preset_topic.view(),token,false,gate.owner.snapshot().stamp);}
    Status edit() noexcept {auto p=ScenePresetCodec::encode({99,{},{}},300);return store.create(request.catalog,*p.get()).status();}
    bool pub() noexcept {return startup.stage(scratch)==ok && startup.send(port)==ok && startup.ack(port.ticket,9)==ok;}
    bool subscribed() noexcept {
        if(startup.begin()!=ok || !pub()) return false;
        for(unsigned i=0;i<3;++i) if(startup.subscribe(port)!=ok || startup.suback(port.sub,9,1)!=ok) return false;
        return true;
    }
    bool bound() noexcept {return subscribed() && startup.bind()==ok;}
    bool configured() noexcept {return bound() && pub() && pub();}
};
int main() {
    auto made=MqttTopics::make({1},"homeassistant");CHECK(made.ok());const auto& topics=*made.get();
    {Fixture f(topics);CHECK(f.init() && f.select("preset-0001")==Status::unauthorized);
     CHECK(f.light.submit_at_arrival(10,f.light_topic.view(),R"({"state":"ON"})",false,f.gate.owner.snapshot().stamp)==Status::unauthorized);
     CHECK(f.bound() && f.pub() && f.pub() && f.port.kind==K::preset_config);
     CHECK(f.port.payload().find(R"("options":["Manual","preset-0001","preset-0002"])")!=std::string_view::npos);
     CHECK(f.pub() && f.port.kind==K::light_state && f.port.payload()==R"({"state":"OFF"})");
     CHECK(f.pub() && f.port.kind==K::preset_state && f.port.payload()=="Manual" && !f.startup.ready());
     CHECK(f.pub() && f.port.kind==K::online && f.port.payload()=="online" && f.startup.ready() && f.port.sends==6 && f.port.subs==3);
     f.gate.commands=f.startup.ready();CHECK(f.select("preset-0001")==ok && f.root.reported_selection(11,1).empty());
     CHECK(f.root.queue.dispatch(1)==ok && f.root.reported_selection(11,1).empty() && !f.gate.owner.snapshot().requested_on);
     CHECK(f.root.boundary()==ok && f.root.reported_selection(11,1)==PresetReference{11,1,1} && !f.startup.ready());}
    {Fixture f(topics);CHECK(f.init());f.gate.commands=true;CHECK(f.select("preset-0001")==ok && f.root.queue.dispatch(1)==ok && f.root.boundary()==ok);
     CHECK(f.configured() && f.pub() && f.pub() && f.port.payload()=="preset-0001" && f.startup.stage()==ok && f.startup.send(f.port)==ok);
     const auto old=f.root.scene.last_committed();CHECK(old && f.select("Manual")==ok && f.root.queue.dispatch(1)==ok && f.root.boundary()==ok);
     CHECK(f.root.reported_selection(11,1).empty() && f.root.scene.last_committed()->applied_revision==old->applied_revision);
     CHECK(f.startup.ack(f.port.ticket,9)==Status::conflict && f.startup.phase()==P::close_required && !f.startup.ready());}
    {Fixture f(topics);CHECK(f.init() && f.bound() && f.startup.stage(f.scratch)==ok);const auto sends=f.port.sends;
     CHECK(f.edit()==ok && f.startup.send(f.port)==Status::conflict && f.port.sends==sends && f.startup.phase()==P::close_required);}
    {Fixture f(topics);CHECK(f.init() && f.configured() && f.startup.stage(f.scratch)==ok && f.startup.send(f.port)==ok);
     f.medium.lost_ack=true;CHECK(f.edit()==Status::timeout && !f.store.stamp().ok());
     CHECK(f.startup.ack(f.port.ticket,9)!=ok && f.startup.phase()==P::close_required && !f.startup.ready());}
    {Fixture f(topics);CHECK(f.init() && f.subscribed());f.medium.off_on_read=true;
     CHECK(f.startup.bind()==Status::conflict && !f.startup.ready() && f.gate.owner.snapshot().stamp.off_fence==1);}
    {Fixture f(topics);CHECK(f.init() && f.subscribed());f.gate.catalog=false;CHECK(f.startup.bind()==Status::unauthorized && !f.startup.ready());}
    {Fixture f(topics);CHECK(f.init());f.gate.commands=true;CHECK(f.select("preset-0001")==ok && f.root.queue.dispatch(1)==ok);
     const auto before=f.gate.owner.snapshot().stamp;
     CHECK(f.gate.owner.apply({PowerIntent::off,{},{}},{before.epoch,before.off_fence,before.revision})==ok);
     CHECK(f.root.boundary()==Status::conflict && f.root.reported_selection(11,1).empty());}
    {Fixture f(topics);CHECK(f.init());f.gate.commands=true;CHECK(f.select("preset-0001")==ok && f.root.queue.dispatch(1)==ok);
     f.medium.lost_ack=true;CHECK(f.edit()==Status::timeout && f.root.boundary()==Status::unauthorized && f.root.reported_selection(11,1).empty());}
    std::printf("%u actual catalog/startup integration checks (Root/medium/native/boundary fixtures)\n",checks);
}
