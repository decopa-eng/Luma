#include "mqtt_native_receive.hpp"
#include <cstdio>
#include <string_view>

using namespace luma::app;
using namespace luma::contracts;
struct Receipt {Status status;bool complete{};};
// Narrow interface fixture, NOT RuntimeRoot, SDK or broker evidence.
struct Fragments {
    std::uint64_t floor{};
    ControlStamp current{1,2,3},original{},forwarded{};
    bool assembling{},shut{},change_on_push{},no_intent{},malformed{};
    unsigned reads{},pushes{},discards{},closes{};
    int used{},total{};
    bool closed() const noexcept {return shut;}
    bool pending() const noexcept {return assembling;}
    std::uint64_t receive_floor() const noexcept {return floor;}
    std::optional<ControlStamp> observe_arrival() noexcept {++reads;return no_intent?std::nullopt:std::optional{current};}
    std::optional<ControlStamp> pending_arrival() const noexcept {return assembling?std::optional{original}:std::nullopt;}
    Status discard_through(std::uint64_t n) noexcept {++discards;floor=n;assembling=false;return Status::ok;}
    Receipt reject(Status s) noexcept {assembling=false;return {s};}
    Receipt push(std::uint64_t,std::uint64_t n,const char* topic,int topic_len,bool retained,int size,int offset,
            const char* data,int count,ControlStamp stamp) noexcept {
        ++pushes;forwarded=stamp;
        malformed=!size && !count && !topic && !data;
        if (change_on_push) ++current.off_fence;
        if (n>floor) {floor=n;if (assembling || offset) return reject(Status::conflict);}
        else if (!assembling) return reject(Status::conflict);
        if (malformed || retained || size>256) return reject(Status::invalid);
        if (check_expectation(current,{stamp.epoch,stamp.off_fence,stamp.revision})!=Status::ok) return reject(Status::conflict);
        if (!assembling) {if (!topic_len) return reject(Status::invalid);original=stamp;used=0;total=size;assembling=true;}
        if (used!=offset || total!=size) return reject(Status::conflict);
        used+=count;
        if (used==total) {assembling=false;return {Status::ok,true};}
        return {Status::ok};
    }
};
#define CHECK(x,n) do {if (!(x)) {std::fprintf(stderr,"assertion %d\n",n);return n;}} while(false)
int main() {
    constexpr std::string_view name="command",payload="abcdef";
    for (unsigned mode=0;mode<22;++mode) {
        Fragments f;MqttNativeReceive capture;
        NativeMqttData first{10,42,1,{name.data(),name.size()},{payload.data(),3},7,3,6,0,false};
        NativeMqttData next{10,42,1,{}, {payload.data()+3,3},0,3,6,3,false};
        auto receive=[&](const NativeMqttData& e,bool active=true) noexcept {
            return capture.receive(10,active,f,e,[&](auto... args) noexcept {return f.push(args...);},
                [&]() noexcept {++f.closes;f.shut=true;f.assembling=false;});
        };
        if (mode==0) {
            CHECK(receive(first).status==Status::ok && f.pending() && f.floor==1 && f.reads==1,1);
            CHECK(receive(next).complete && f.floor==1 && f.reads==1 && !f.pending(),2);
            CHECK(receive(first).status==Status::ok && f.floor==2 && f.reads==2,3); // packet id reused
        } else if (mode==1) {
            CHECK(receive(first).status==Status::ok,4);
            next.session=11;CHECK(receive(next).status==Status::unauthorized && f.pending() && f.pushes==1 && f.reads==1,5);
            next.session=10;CHECK(receive(next).complete,6);
        } else if (mode==2 || mode==3 || mode==4 || mode==5 || mode==6) {
            CHECK(receive(first).status==Status::ok,7);
            if (mode==2) ++next.packet_id;
            if (mode==3) {next.qos=0;next.packet_id=0;}
            if (mode==4) next.data=next.data.first(2);
            if (mode==5) next.offset=-1;
            if (mode==6) next.topic_len=1;
            CHECK(receive(next).status==Status::invalid && !f.pending() && f.floor==1 && f.malformed,8);
            CHECK(receive(next).status==(mode==5?Status::invalid:Status::conflict) && f.pushes==2,9);
        } else if (mode==7) {
            f.change_on_push=true;
            CHECK(receive(first).status==Status::conflict && f.forwarded.off_fence==3 && f.current.off_fence==4 && f.reads==1,10);
        } else if (mode==8) {
            CHECK(receive(first).status==Status::ok,11);++f.current.revision;
            CHECK(receive(next).status==Status::conflict && f.forwarded.revision==2 && f.reads==1,12);
        } else if (mode==9) {
            CHECK(receive(first,false).status==Status::unauthorized && f.floor==1 && f.reads==0 && f.pushes==0,13);
            CHECK(receive(next).status==Status::conflict && f.floor==1,14);
            CHECK(receive(first).status==Status::ok && f.floor==2,15);
        } else if (mode==10) {
            CHECK(receive(first).status==Status::ok,16);
            CHECK(receive(next,false).status==Status::unauthorized && !f.pending() && f.floor==1,17);
            CHECK(receive(next).status==Status::conflict,18);
        } else if (mode==11) {
            f.floor=UINT64_MAX;
            CHECK(receive(first).status==Status::resource_limit && f.closes==1 && f.floor==UINT64_MAX && f.reads==0,19);
            CHECK(receive(first).status==Status::conflict && f.closes==1,20);
        } else if (mode==12) {
            first.packet_id=65536;
            CHECK(receive(first).status==Status::invalid && f.floor==1 && f.malformed,21);
        } else if (mode==13) {
            first.qos=0;first.packet_id=0;next.qos=0;next.packet_id=0;
            CHECK(receive(first).status==Status::ok && receive(next).complete,22);
        } else if (mode==14) {
            CHECK(receive(first).status==Status::ok,23);
            CHECK(receive(first).status==Status::conflict && f.floor==2 && !f.pending(),24);
            CHECK(receive(next).status==Status::conflict,25);
        } else if (mode==15) {
            f.no_intent=true;
            CHECK(receive(first).status==Status::conflict && f.forwarded.epoch==0 && f.floor==1,26);
        } else if (mode==16) {
            first.topic_len=8;
            CHECK(receive(first).status==Status::invalid && f.malformed && f.floor==1,27);
        } else if (mode==17) {
            CHECK(receive(first).status==Status::ok,28);
            CHECK(f.discard_through(5)==Status::ok,29);
            CHECK(receive(next).status==Status::conflict && f.floor==5,30);
            CHECK(receive(first).status==Status::ok && f.floor==6,31);
        } else if (mode==18) {
            CHECK(capture.admit_legacy(10,10)==Status::ok,32);
            CHECK(receive(first).status==Status::conflict && !f.pending() && f.floor==0 && f.reads==0 && f.pushes==0,33);
            CHECK(capture.admit_legacy(10,10)==Status::ok,34);
        } else if (mode==19) {
            CHECK(receive(first).status==Status::ok && capture.native_owned(),35);
            CHECK(capture.admit_legacy(10,10)==Status::conflict && f.pending() && f.floor==1 && f.pushes==1,36);
            CHECK(receive(next).complete && capture.admit_legacy(10,10)==Status::conflict,37);
        } else if (mode==20) {
            CHECK(receive(first,false).status==Status::unauthorized && capture.native_owned() && f.floor==1,38);
            CHECK(capture.admit_legacy(10,10)==Status::conflict && f.floor==1 && f.pushes==0,39);
        } else {
            CHECK(capture.admit_legacy(10,11)==Status::unauthorized && !capture.native_owned() && f.floor==0,40);
            CHECK(capture.admit_legacy(0,0)==Status::unauthorized && !capture.native_owned(),41);
            CHECK(receive(first).status==Status::ok && f.pending() && f.floor==1,42);
            CHECK(capture.admit_legacy(10,11)==Status::unauthorized && capture.native_owned() && f.pending(),43);
            CHECK(receive(next).complete && f.floor==1,44);
        }
    }
    std::printf("production native receive capture interface: 22 groups, cursor=%zu event=%zu bytes (host only)\n",sizeof(MqttNativeReceive),sizeof(NativeMqttData));
}
