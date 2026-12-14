#pragma once

#include "luma/network/mqtt_publication.hpp"

namespace luma::app {

// App-private cold bridge for one retained preset-state publication. Root and
// Access are the actual RuntimeRoot/PresetCatalogAccess interfaces; the trusted
// transport gate binds the request's peer.session to a live clean MQTT session
// and exact preset/state publish scope. The immutable request is not wire data.
// All calls share the serialized owner boundary; no callback may reenter or
// mutate the catalog/root. No borrowed snapshot, token or bytes survive a call.
// Keep this bridge/request for the entire stage/send/ACK transaction. A failed
// send/ACK fences the lane; native disconnect and retained repair are separate.
template<class Root,class Access,class Gate,class Request,class Lane>
class MqttPresetPublication final {
    using Status=contracts::Status;
    using Kind=network::PublicationKind;
public:
    MqttPresetPublication(const Root& root,Access& access,Gate& gate,Request request,Lane& lane) noexcept
        : root_(root),access_(access),gate_(gate),request_(request),lane_(lane) {}
    MqttPresetPublication(const MqttPresetPublication&)=delete;
    MqttPresetPublication& operator=(const MqttPresetPublication&)=delete;

    [[nodiscard]] Status stage() noexcept {
        if (!lane_.active()) return Status::conflict;
        if (lane_.pending()) return Status::busy;
        const auto status=observe([&](network::PublicationVersion v,std::string_view token,std::uint64_t now) noexcept {
            return lane_.stage(request_.peer.session,Kind::preset_state,v,token,request_.expires_us,now);
        });
        if (clock_fault_) lane_.disconnect();
        return status;
    }
    template<class Port>
    [[nodiscard]] Status send(Port& port) noexcept {
        auto validator=[this](network::PublicationView v) noexcept {return validate(v);};
        return lane_.send(request_.peer.session,gate_.now_us(),validator,port);
    }
    [[nodiscard]] Status ack(network::PublicationTicket ticket,std::uint16_t packet) noexcept {
        if (ticket.session!=request_.peer.session) return Status::conflict;
        auto validator=[this](network::PublicationView v) noexcept {return validate(v);};
        return lane_.ack(ticket,packet,gate_.now_us(),validator);
    }
private:
    [[nodiscard]] Status validate(network::PublicationView view) noexcept {
        if (view.kind!=Kind::preset_state || view.ticket.session!=request_.peer.session ||
            view.expires_us!=request_.expires_us) return Status::conflict;
        return observe([&](network::PublicationVersion v,std::string_view token,std::uint64_t) noexcept {
            return view.version==v && view.payload==token?Status::ok:Status::conflict;
        });
    }
    [[nodiscard]] bool permitted() noexcept {
        using Transport=decltype(request_.peer.transport);
        return request_.peer.principal && request_.peer.session &&
            (request_.peer.transport==Transport::mqtt || request_.peer.transport==Transport::home_assistant) &&
            gate_.permits_publish(request_,Kind::preset_state);
    }
    template<class Consume>
    [[nodiscard]] Status observe(Consume consume) noexcept {
        static_assert(noexcept(gate_.now_us()) && noexcept(gate_.permits_publish(request_,Kind::preset_state)) &&
                      noexcept(access_.snapshot_selection(root_,request_)));
        if (request_.preset_id || !request_.runtime_epoch || !request_.catalog.epoch || !request_.catalog.generation)
            return Status::invalid;
        if (!permitted()) return Status::unauthorized;
        const auto now=gate_.now_us();
        if (!clock(now)) return Status::conflict;
        if (now>=request_.expires_us) return Status::timeout;
        if (!root_.selection_report_ready(request_.runtime_epoch)) return Status::conflict;
        const auto before=root_.intent();
        if (!before || before->stamp.epoch!=request_.runtime_epoch || before->protection_latched || before->terminal_fault)
            return Status::conflict;
        // The access owner performs the actual authorized cold catalog read,
        // verifies the ready generation, and returns committed association.
        auto snapshot=access_.snapshot_selection(root_,request_);
        if (!snapshot.ok()) return snapshot.status();
        const auto& s=*snapshot.get();
        if (s.runtime_epoch!=request_.runtime_epoch || s.catalog!=request_.catalog) return Status::conflict;
        auto token=s.state();
        if (!token.ok()) return token.status();
        if (!permitted()) return Status::unauthorized;
        const auto after_time=gate_.now_us();
        if (!clock(after_time)) return Status::conflict;
        if (after_time>=request_.expires_us) return Status::timeout;
        const auto after=root_.intent();
        if (!after || after->stamp.epoch!=before->stamp.epoch || after->stamp.revision!=before->stamp.revision ||
            after->stamp.off_fence!=before->stamp.off_fence || after->protection_latched || after->terminal_fault ||
            !root_.selection_report_ready(request_.runtime_epoch)) return Status::conflict;
        const auto selected=root_.reported_selection(s.catalog.epoch,s.catalog.generation);
        if ((s.selected==0 && !selected.empty()) || (s.selected!=0 && (selected.empty() || selected.id!=s.selected ||
            selected.catalog_epoch!=s.catalog.epoch || selected.generation!=s.catalog.generation)) ||
            !root_.selection_report_ready(request_.runtime_epoch)) return Status::conflict;
        // Requested intent is used only as a fence, never as applied light state.
        return consume(network::PublicationVersion{s.runtime_epoch,after->stamp.revision,s.catalog.epoch,
            s.catalog.generation,after->stamp.off_fence,s.selected},token.get()->view(),after_time);
    }
    [[nodiscard]] bool clock(std::uint64_t now) noexcept {
        if (clock_fault_ || now<last_) {clock_fault_=true;return false;}
        last_=now;return true;
    }
    const Root& root_;Access& access_;Gate& gate_;const Request request_;Lane& lane_;
    std::uint64_t last_{};bool clock_fault_{};
};

} // namespace luma::app
