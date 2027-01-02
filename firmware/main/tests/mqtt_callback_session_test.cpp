#include "mqtt_callback_session.hpp"
#include <cstdio>

using namespace luma::app;
using namespace luma::contracts;
using namespace luma::network;
constexpr auto ok=Status::ok;
static unsigned checks{}, submissions{}, callback_calls{};
#define CHECK(x) do {++checks;if (!(x)) {std::fprintf(stderr,"check %u line %d\n",checks,__LINE__);return 2;}} while(false)
static const int handle_one{}, handle_two{};
const MqttCallbackIdentity callback_identity{&handle_one,10}, foreign_client{&handle_two,10}, foreign_session{&handle_one,11};
constexpr PublicationTicket p1{10,1},p2{10,2},p3{10,3};
constexpr SubscriptionTicket s1{10,TopicRole::light_set},s2{10,TopicRole::preset_set};
constexpr std::array<std::uint8_t,1> grant{1},reject{0x80},zero{0};
static int result_packet=9;
int submit() noexcept {++submissions;return result_packet;}
static PublicationTicket last_pub{};
static SubscriptionTicket last_sub{};
static std::uint16_t last_packet{};
Status ack(PublicationTicket t,std::uint16_t packet) noexcept {++callback_calls;last_pub=t;last_packet=packet;return ok;}
Status suback(SubscriptionTicket t,std::uint16_t packet,unsigned qos) noexcept {
    ++callback_calls;last_sub=t;last_packet=packet;return qos==1?ok:Status::conflict;
}
void reset() noexcept {submissions=callback_calls=0;last_pub={};last_sub={};last_packet=0;result_packet=9;}
struct FragmentReceipt {Status status;bool complete{};};
constexpr std::array<char,3> fixture_topic_bytes{'a','b','c'};
constexpr std::array<char,2> fixture_payload_bytes{'{','}'};
const NativeMqttData event{10,17,1,fixture_topic_bytes,fixture_payload_bytes,3,2,2,0,false};
const NativeMqttData stale_event{11,17,1,fixture_topic_bytes,fixture_payload_bytes,3,2,2,0,false};
FragmentReceipt receive(const NativeMqttData& e) noexcept {
    ++callback_calls;
    return {e.session==10 && e.topic.data()==fixture_topic_bytes.data() && e.data.data()==fixture_payload_bytes.data() &&
        e.topic_len==3 && e.data_len==2 && e.packet_id==17 && e.offset==0 && e.total==2?ok:Status::invalid,true};
}
Status birth(const NativeMqttData& e) noexcept {return receive(e).status;}
using Bridge=MqttCallbackSession<16>;
static_assert(!std::is_copy_constructible_v<Bridge> && !std::is_move_constructible_v<Bridge>);
struct Gate {
    bool close_proved{};
    std::uint64_t now_us() const noexcept {return 1;}
    bool verified(std::uint64_t s,const MqttTopics&) const noexcept {return s==10;}
    bool closed(std::uint64_t s) const noexcept {return s==10 && close_proved;}
    Status fresh(std::uint64_t,PublicationVersion) const noexcept {return ok;}
    bool permits_publish(std::uint64_t,PublicationKind,std::string_view) const noexcept {return true;}
    bool permits_subscribe(std::uint64_t,TopicRole,std::string_view) const noexcept {return true;}
};
struct Validate {Status operator()(PublicationView) noexcept {return ok;}};
struct Port {
    Bridge& bridge;
    int last_id{};
    unsigned pub_calls{},sub_calls{};
    // No MQTT invocation: SDK-shaped return values are synthetic.
    Result<std::uint16_t> publish(std::string_view,PublicationView v) noexcept {
        return bridge.submit_publish(v.ticket,[&]() noexcept {++pub_calls;return ++last_id;});
    }
    Result<std::uint16_t> subscribe(std::string_view,SubscriptionTicket t,unsigned qos) noexcept {
        if(qos!=1) return Result<std::uint16_t>::failure(Status::invalid);
        return bridge.submit_subscribe(t,[&]() noexcept {++sub_calls;return ++last_id;});
    }
};

int main() {
    {Bridge a{{nullptr,10}},b{{&handle_one,0}};
     CHECK(a.open_local()==Status::invalid && b.open_local()==Status::invalid);
     CHECK(a.submit_publish(p1,submit).status()==Status::unauthorized);}
    {
        reset();Bridge a{callback_identity};
        CHECK(a.published(callback_identity,9,ack)==Status::conflict && !a.pending());
        CHECK(a.open_local()==ok && a.open_local()==Status::conflict);
        CHECK(a.identity()==callback_identity && a.submit_publish({11,1},submit).status()==Status::unauthorized);
        CHECK(a.submit_publish({10,0},submit).status()==Status::conflict && submissions==0);
        const auto r=a.submit_publish(p1,submit);
        CHECK(r.ok() && *r.get()==9 && a.pending() && a.used_packets()==1 && submissions==1);
        CHECK(a.submit_publish(p2,submit).status()==Status::busy && a.submit_subscribe(s1,submit).status()==Status::busy);
        CHECK(a.published(foreign_client,9,ack)==Status::unauthorized && a.published(foreign_session,9,ack)==Status::unauthorized);
        CHECK(a.published(callback_identity,0,ack)==Status::conflict && a.published(callback_identity,-1,ack)==Status::conflict);
        CHECK(a.published(callback_identity,65545,ack)==Status::conflict && a.published(callback_identity,8,ack)==Status::conflict);
        CHECK(a.subscribed(callback_identity,9,true,true,grant,1,suback)==Status::conflict);
        CHECK(a.pending() && !a.retired() && callback_calls==0 && submissions==1);
        CHECK(a.published(callback_identity,9,ack)==ok && last_pub==p1 && last_packet==9 && !a.pending());
        CHECK(a.published(callback_identity,9,ack)==Status::conflict && callback_calls==1);
        CHECK(a.submit_publish(p1,submit).status()==Status::conflict && submissions==1);
        result_packet=31;
        CHECK(a.submit_subscribe({10,TopicRole::availability},submit).status()==Status::invalid);
        CHECK(a.submit_subscribe({11,TopicRole::light_set},submit).status()==Status::unauthorized);
        CHECK(a.submit_subscribe(s1,submit).ok() && a.used_packets()==2);
        CHECK(a.subscribed(callback_identity,9,false,false,{},-1,suback)==Status::conflict && a.pending() && !a.retired());
        CHECK(a.published(callback_identity,31,ack)==Status::conflict);
        CHECK(a.subscribed(callback_identity,31,true,true,grant,1,suback)==ok && last_sub==s1 && last_packet==31);
        CHECK(a.submit_subscribe(s1,submit).status()==Status::conflict && submissions==2);
        result_packet=65535;
        CHECK(a.submit_publish(p3,submit).ok());
        CHECK(a.published(callback_identity,9,ack)==Status::conflict && a.pending());
        CHECK(a.published(callback_identity,65535,ack)==ok && last_pub==p3 && callback_calls==3);
        a.retire_local();
        CHECK(a.local_retired_idle() && a.retired() && a.open_local()==Status::conflict);
        CHECK(a.data(callback_identity,event,receive).status==Status::conflict && a.birth(callback_identity,event,birth)==Status::conflict && callback_calls==3);
    }
    {
        reset();Bridge a{{&handle_one,UINT64_MAX}};
        CHECK(a.open_local()==ok);
        CHECK(a.submit_publish({UINT64_MAX,UINT64_MAX},submit).ok());
        CHECK(a.published({&handle_one,UINT64_MAX},9,ack)==ok &&
              last_pub==(PublicationTicket{UINT64_MAX,UINT64_MAX}));
        CHECK(a.submit_publish({UINT64_MAX,1},submit).status()==Status::resource_limit &&
              a.local_retired_idle() && submissions==1);
        CHECK(a.open_local()==Status::conflict);
    }
    {
        Bridge a{callback_identity};a.retire_local();
        CHECK(a.local_retired_idle() && a.open_local()==Status::conflict);
    }
    for (const int bad:{-2,-1,0,65536,65545}) {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok);result_packet=bad;
        CHECK(a.submit_publish(p1,submit).status()==Status::driver_fault && submissions==1);
        CHECK(a.local_retired_idle() && !a.pending() && a.used_packets()==0 && a.published(callback_identity,9,ack)==Status::conflict);
    }
    for (bool cross_kind:{false,true}) {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok && a.submit_publish(p1,submit).ok() && a.published(callback_identity,9,ack)==ok);
        const auto r=cross_kind?a.submit_subscribe(s1,submit):a.submit_publish(p2,submit);
        CHECK(r.status()==Status::driver_fault && a.used_packets()==1 && a.local_retired_idle() && !a.pending());
        CHECK(a.published(callback_identity,9,ack)==Status::conflict && a.subscribed(callback_identity,9,true,true,grant,1,suback)==Status::conflict && callback_calls==1);
    }
    {
        reset();MqttCallbackSession<3> a{callback_identity};CHECK(a.open_local()==ok);
        CHECK(a.submit_subscribe(s1,submit).ok() && a.subscribed(callback_identity,9,true,true,grant,1,suback)==ok);
        result_packet=10;CHECK(a.submit_publish(p1,submit).ok() && a.published(callback_identity,10,ack)==ok);
        result_packet=11;CHECK(a.submit_subscribe(s2,submit).ok() && a.subscribed(callback_identity,11,true,true,grant,1,suback)==ok);
        CHECK(a.used_packets()==3 && submissions==3);
        CHECK(a.submit_publish(p2,submit).status()==Status::resource_limit && a.local_retired_idle() && submissions==3);
    }
    for (unsigned mode=0;mode<8;++mode) {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok && a.submit_subscribe(s1,submit).ok());
        auto data=std::span<const std::uint8_t>{grant};int len=1;
        bool protocol=true,no_error=true;
        if(mode==0) data={};
        if(mode==1) len=-1;
        if(mode==2) len=0;
        if(mode==3) len=2;
        if(mode==4) data=reject;
        if(mode==5) data=zero;
        if(mode==6) protocol=false;
        if(mode==7) no_error=false;
        CHECK(a.subscribed(callback_identity,8,protocol,no_error,data,len,suback)==Status::conflict && !a.retired());
        CHECK(a.subscribed(callback_identity,9,protocol,no_error,data,len,suback)==Status::invalid && a.local_retired_idle());
        CHECK(callback_calls==0 && !a.pending() && a.used_packets()==1);
    }
    {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok);
        CHECK(a.data(foreign_client,event,receive).status==Status::unauthorized &&
              a.data(foreign_session,stale_event,receive).status==Status::unauthorized &&
              a.data(callback_identity,stale_event,receive).status==Status::unauthorized);
        CHECK(a.birth(foreign_client,event,birth)==Status::unauthorized && a.birth(callback_identity,stale_event,birth)==Status::unauthorized);
        CHECK(callback_calls==0 && a.data(callback_identity,event,receive).status==ok && a.birth(callback_identity,event,birth)==ok && callback_calls==2);
        CHECK(a.data(callback_identity,event,[](const NativeMqttData&) noexcept {return FragmentReceipt{Status::invalid};}).status==Status::invalid);
        CHECK(!a.retired());
        bool idle_inside=true;
        CHECK(a.data(callback_identity,event,[&](const NativeMqttData&) noexcept {
            a.retire_local();idle_inside=a.local_retired_idle();return FragmentReceipt{ok,true};
        }).status==Status::conflict && !idle_inside && a.local_retired_idle());
    }
    {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok);Status nested=Status::invalid;
        CHECK(a.submit_publish(p1,[&]() noexcept {nested=a.published(callback_identity,9,ack);return submit();}).status()==Status::conflict);
        CHECK(nested==Status::driver_fault && callback_calls==0 && a.local_retired_idle() && a.used_packets()==0);
    }
    {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok);Status nested=Status::invalid;
        CHECK(a.submit_publish(p1,[&]() noexcept {nested=a.published(foreign_session,9,ack);return submit();}).ok());
        CHECK(nested==Status::unauthorized && a.pending() && !a.retired());
        CHECK(a.published(callback_identity,9,[&](PublicationTicket,std::uint16_t) noexcept {nested=a.birth(callback_identity,event,birth);return ok;})==Status::conflict);
        CHECK(nested==Status::driver_fault && callback_calls==0 && a.local_retired_idle());
    }
    {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok);Status nested=Status::invalid;
        CHECK(a.birth(callback_identity,event,[&](const NativeMqttData&) noexcept {nested=a.submit_subscribe(s1,submit).status();return ok;})==Status::conflict);
        CHECK(nested==Status::driver_fault && a.local_retired_idle() && submissions==0);
    }
    {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok && a.submit_publish(p1,submit).ok());
        CHECK(a.published(callback_identity,9,[](PublicationTicket,std::uint16_t) noexcept {return Status::unauthorized;})==Status::unauthorized);
        CHECK(a.local_retired_idle() && a.open_local()==Status::conflict);
    }
    {
        reset();Bridge a{callback_identity};CHECK(a.open_local()==ok);
        CHECK(a.submit_subscribe(s1,[&]() noexcept {a.retire_local();return submit();}).status()==Status::conflict);
        CHECK(a.local_retired_idle() && !a.pending() && a.used_packets()==0);
    }
    // Real typed bootstrap lane, synthetic port only; no actual client/session.
    {
        using P=BootstrapPhase;Bridge a{callback_identity};Gate gate;Validate validate;
        auto topics=MqttTopics::make({1},"homeassistant");CHECK(topics.ok());
        MqttBootstrap<32,Gate> boot{*topics.get(),gate,100};Port port{a};
        CHECK(a.open_local()==ok && boot.begin(10,100,1)==ok);
        auto typed_pub=[&](PublicationTicket t,std::uint16_t p) noexcept {return boot.ack(t,p,1,validate);};
        auto typed_sub=[&](SubscriptionTicket t,std::uint16_t p,unsigned q) noexcept {return boot.suback(t,p,q);};
        auto pub=[&](PublicationKind kind,PublicationVersion version,std::string_view bytes) noexcept {
            return boot.stage(10,kind,version,bytes,100,1)==ok && boot.send(10,1,validate,port)==ok &&
                a.published(callback_identity,port.last_id,typed_pub)==ok;
        };
        CHECK(pub(PublicationKind::offline,{},"offline") && boot.phase()==P::light_sub);
        for(unsigned i=0;i<3;++i) {
            CHECK(boot.subscribe(10,port)==ok);
            CHECK(a.subscribed(callback_identity,port.last_id-1,true,true,grant,1,typed_sub)==Status::conflict && boot.pending());
            CHECK(a.subscribed(callback_identity,port.last_id,true,true,grant,1,typed_sub)==ok);
        }
        CHECK(boot.phase()==P::light_config);
        constexpr PublicationVersion v{4,3,2,1,0,7};
        CHECK(pub(PublicationKind::light_config,v,"config") && pub(PublicationKind::preset_config,v,"config"));
        CHECK(pub(PublicationKind::light_state,v,"state") && pub(PublicationKind::preset_state,v,"preset-0007"));
        CHECK(pub(PublicationKind::online,v,"online") && boot.phase()==P::ready);
        CHECK(boot.commands_ready(10) && port.pub_calls==6 && port.sub_calls==3 && a.used_packets()==9);
        a.retire_local();boot.disconnect();
        CHECK(a.local_retired_idle() && boot.confirm_closed(10)==Status::busy);
        gate.close_proved=true;CHECK(boot.confirm_closed(10)==ok && a.open_local()==Status::conflict);
    }
    std::printf("%u inert MQTT callback-session checks; host bridge<16>=%zu B, bridge<3>=%zu B, 6 publication/3 subscription bootstrap operations; native NOT RUN\n",checks,sizeof(Bridge),sizeof(MqttCallbackSession<3>));
}
