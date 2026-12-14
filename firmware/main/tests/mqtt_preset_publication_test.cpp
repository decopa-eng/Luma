#include "mqtt_preset_publication.hpp"
#include <cstdio>
#include <optional>

using namespace luma::app;
using namespace luma::network;
using luma::contracts::Status;
using luma::contracts::Result;
constexpr auto ok=Status::ok;
static unsigned checks{};
#define CHECK(c) do {++checks;if (!(c)) {std::fprintf(stderr,"check %u failed at %d\n",checks,__LINE__);return 2;}} while(false)
// Interface fixtures, not actual RuntimeRoot/PresetCatalogAccess or a broker.
enum class Transport { mqtt, home_assistant, rest };
struct Peer { Transport transport{Transport::home_assistant};std::uint64_t principal{1},session{10}; };
struct Catalog {std::uint64_t epoch{2},generation{3};bool operator==(const Catalog&) const noexcept=default;};
struct Request {Peer peer;std::uint64_t runtime_epoch{1},expires_us{100};Catalog catalog;std::uint32_t preset_id{};};
struct Stamp {std::uint64_t epoch{1},revision{4},off_fence{5};};
struct Intent {Stamp stamp;bool protection_latched{},terminal_fault{};};
struct Reference {std::uint64_t catalog_epoch{},generation{};std::uint32_t id{};bool empty() const noexcept {return id==0;}};
struct Root {
    Intent state{};bool ready{true},present{true};std::uint32_t selected{7};Catalog catalog{};
    auto intent() const noexcept {return present?std::optional{state}:std::optional<Intent>{};}
    bool selection_report_ready(std::uint64_t epoch) const noexcept {return ready && epoch==state.stamp.epoch;}
    Reference reported_selection(std::uint64_t epoch,std::uint64_t generation) const noexcept {
        return ready && catalog==Catalog{epoch,generation} && selected?Reference{epoch,generation,selected}:Reference{};
    }
};
struct Token {std::string_view bytes;std::string_view view() const noexcept {return bytes;}};
struct Snapshot {
    Catalog catalog;std::uint64_t runtime_epoch;std::uint32_t selected;std::string_view payload;
    Result<Token> state() const noexcept {return payload.empty()?Result<Token>::failure(Status::invalid):Result<Token>::success(Token{payload});}
};
struct Gate {
    std::uint64_t time{1};bool allowed{true};unsigned calls{},deny_at{};
    std::uint64_t now_us() const noexcept {return time;}
    bool permits_publish(const Request& r,PublicationKind k) noexcept {
        ++calls;return allowed && calls!=deny_at && r.peer.principal==1 && r.peer.session==10 && k==PublicationKind::preset_state;
    }
};
struct Access {
    Root& root;Gate& gate;unsigned reads{};Status outcome{ok};bool wrong_stamp{},wrong_selection{},empty_payload{},changed_bytes{};
    void (*during)(Root&,Gate&) noexcept {};
    Result<Snapshot> snapshot_selection(const Root&,Request r) noexcept {
        ++reads;
        if (outcome!=ok) return Result<Snapshot>::failure(outcome);
        if (r.catalog!=root.catalog) return Result<Snapshot>::failure(Status::conflict);
        Snapshot s{root.catalog,r.runtime_epoch,root.selected,root.selected?"preset-0007":"Manual"};
        if(wrong_stamp) ++s.catalog.generation;
        if(wrong_selection) ++s.selected;
        if(empty_payload) s.payload={};
        if(changed_bytes) s.payload="preset-0008";
        if(during) during(root,gate);
        return Result<Snapshot>::success(std::move(s));
    }
};
struct Port {
    unsigned calls{};PublicationTicket ticket{};PublicationVersion version{};std::array<char,32> bytes{};std::size_t size{};
    Result<std::uint16_t> publish(PublicationView v) noexcept {
        ++calls;ticket=v.ticket;version=v.version;size=v.payload.size();
        if (size>bytes.size()) return Result<std::uint16_t>::failure(Status::resource_limit);
        for(std::size_t i=0;i<size;++i) bytes[i]=v.payload[i];
        return Result<std::uint16_t>::success(std::uint16_t{9});
    }
    std::string_view payload() const noexcept {return {bytes.data(),size};}
};
struct Fixture {
    Root root;Gate gate;Access access{root,gate};Request req;MqttPublication<17> lane{100};Port port;
    auto bridge() noexcept {return MqttPresetPublication{root,access,gate,req,lane};}
    Status begin() noexcept {return lane.begin(10,gate.time);}
};
int main() {
    {Fixture f;auto b=f.bridge();CHECK(b.stage()==Status::conflict && f.access.reads==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);
    f.access.during=[](Root&,Gate& g) noexcept {g.time=30;};CHECK(b.send(f.port)==ok);
    f.access.during=nullptr;f.gate.time=20;CHECK(b.ack(f.port.ticket,9)==Status::conflict && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.access.during=[](Root&,Gate& g) noexcept {g.time=0;};
    CHECK(b.stage()==Status::conflict && !f.lane.active());f.gate.time=2;f.access.during=nullptr;CHECK(b.stage()==Status::conflict);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);CHECK(f.access.reads==1);
    CHECK(b.stage()==Status::busy && f.access.reads==1);CHECK(b.send(f.port)==ok && f.access.reads==2);
    CHECK(f.port.payload()=="preset-0007" && f.port.version==(PublicationVersion{1,4,2,3,5,7}));
    CHECK(b.ack({11,1},9)==Status::conflict && f.lane.pending());CHECK(b.ack(f.port.ticket,8)==Status::conflict && f.lane.pending());
    CHECK(b.ack(f.port.ticket,9)==ok && f.access.reads==3 && !f.lane.pending());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);f.root.selected=0;
    CHECK(b.send(f.port)==Status::conflict && !f.lane.active() && f.port.calls==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);f.root.selected=0;
    CHECK(b.ack(f.port.ticket,9)==Status::conflict && !f.lane.active());}
    {Fixture f;f.root.selected=0;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);
    CHECK(f.port.payload()=="Manual" && f.port.version.selected==0 && b.ack(f.port.ticket,9)==ok);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);++f.root.state.stamp.off_fence;
    CHECK(b.send(f.port)==Status::conflict && f.port.calls==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);++f.root.state.stamp.revision;
    CHECK(b.ack(f.port.ticket,9)==Status::conflict && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);++f.root.catalog.generation;
    CHECK(b.send(f.port)==Status::conflict && f.port.calls==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);f.access.outcome=Status::busy;
    CHECK(b.send(f.port)==Status::busy && !f.lane.active() && f.port.calls==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);f.access.outcome=Status::timeout;
    CHECK(b.ack(f.port.ticket,9)==Status::timeout && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.gate.allowed=false;
    CHECK(b.stage()==Status::unauthorized && f.access.reads==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);f.gate.allowed=false;
    CHECK(b.send(f.port)==Status::unauthorized && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);f.gate.deny_at=f.gate.calls+2;
    CHECK(b.ack(f.port.ticket,9)==Status::unauthorized && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.gate.deny_at=2;
    CHECK(b.stage()==Status::unauthorized && !f.lane.pending());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);f.root.state.protection_latched=true;
    CHECK(b.send(f.port)==Status::conflict && f.port.calls==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);f.root.ready=false;
    CHECK(b.ack(f.port.ticket,9)==Status::conflict && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.access.during=[](Root& r,Gate&) noexcept {++r.state.stamp.off_fence;};
    CHECK(b.stage()==Status::conflict && !f.lane.pending());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.access.during=[](Root& r,Gate&) noexcept {r.selected=0;};
    CHECK(b.stage()==Status::conflict && !f.lane.pending());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.access.during=[](Root&,Gate& g) noexcept {g.time=100;};
    CHECK(b.stage()==Status::timeout && !f.lane.pending());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);
    f.access.during=[](Root&,Gate& g) noexcept {g.time=100;};CHECK(b.send(f.port)==Status::timeout && f.port.calls==0 && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);
    f.access.during=[](Root&,Gate& g) noexcept {g.time=100;};CHECK(b.ack(f.port.ticket,9)==Status::timeout && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.access.during=[](Root&,Gate& g) noexcept {g.time=0;};
    CHECK(b.stage()==Status::conflict && !f.lane.pending());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.access.wrong_stamp=true;CHECK(b.stage()==Status::conflict);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.access.wrong_selection=true;CHECK(b.stage()==Status::conflict);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok);f.access.empty_payload=true;CHECK(b.stage()==Status::invalid);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);f.access.changed_bytes=true;
    CHECK(b.send(f.port)==Status::conflict && f.port.calls==0);}
    {Fixture f;f.req.peer.transport=Transport::rest;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==Status::unauthorized);}
    {Fixture f;f.req.peer.session=11;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==Status::unauthorized);}
    {Fixture f;f.req.preset_id=7;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==Status::invalid);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);f.gate.time=100;
    CHECK(b.send(f.port)==Status::timeout && f.port.calls==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);const auto ticket=f.port.ticket;
    f.lane.disconnect();CHECK(f.lane.begin(11,2)==ok && b.ack(ticket,9)==Status::conflict);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);f.root.present=false;
    CHECK(b.ack(f.port.ticket,9)==Status::conflict && !f.lane.active());}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok);f.root.state.terminal_fault=true;
    CHECK(b.send(f.port)==Status::conflict && f.port.calls==0);}
    {Fixture f;auto b=f.bridge();CHECK(f.begin()==ok && b.stage()==ok && b.send(f.port)==ok);++f.root.state.stamp.epoch;
    CHECK(b.ack(f.port.ticket,9)==Status::conflict && !f.lane.active());}
    {Fixture f;MqttPublication<5> short_lane(100);MqttPresetPublication b{f.root,f.access,f.gate,f.req,short_lane};
    CHECK(short_lane.begin(10,1)==ok && b.stage()==Status::resource_limit && !short_lane.pending());}
    std::printf("%u checks; bridge=%zu bytes; interface fixtures only\n",checks,sizeof(Fixture{}.bridge()));
}
