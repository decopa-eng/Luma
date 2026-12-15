#pragma once

#include "mqtt_initial_publication.hpp"
#include "mqtt_command_fragments.hpp"

namespace luma::app {

// Serialized bootstrap and explicit bounded refresh composition. One immutable peer/catalog/deadline
// binds publication and checked command assembly. A successful final online
// ACK is necessary, not sufficient: reobserve the coherent startup lease and
// live native authority at ingress. Changed snapshots close unless a trusted
// owner explicitly starts refresh before the old lease is checked. Not native
// close proof or general steady-state availability.
// Native adapter must separately revoke queued-command authority on disconnect.
// Gate callbacks are same-domain, bounded, serialized and non-reentrant;
// readiness reobservations are cold-path work, not a per-frame operation.
template<std::size_t MaxPayload,std::size_t Capacity,class Root,class Access,class NativeGate>
class MqttStartupCommands final {
    using Status=contracts::Status;
    using Phase=network::BootstrapPhase;
    using Startup=MqttInitialPublication<MaxPayload,Root,Access,NativeGate,CatalogRequest>;
    struct IngressGate {
        Startup& startup;
        NativeGate& native;
        [[nodiscard]] std::uint64_t now_us() const noexcept {return native.now_us();}
        [[nodiscard]] bool ready(std::uint64_t session) noexcept {
            if (!native_ready(session)) return false;
            return startup.ready() && native_ready(session);
        }
        [[nodiscard]] bool native_ready(std::uint64_t session) noexcept {
            if (native.ready(session)) return true;
            startup.disconnect();return false;
        }
        [[nodiscard]] bool permits_ingress(std::uint64_t session,network::TopicRole role,std::string_view topic) noexcept {
            return native.permits_ingress(session,role,topic);
        }
    };
    using Fragments=MqttCommandFragments<Capacity,Root,Access,IngressGate>;
public:
    MqttStartupCommands(Root& root,Access& access,NativeGate& native,CatalogRequest request,
            const network::MqttTopics& topics,std::uint64_t max_ttl) noexcept
        :startup_(root,access,native,request,topics,max_ttl),gate_{startup_,native},
         fragments_(root,gate_,topics,request.peer,request.runtime_epoch,request.expires_us,{access,request.catalog}) {}
    MqttStartupCommands(Root&,Access&,NativeGate&,CatalogRequest,const network::MqttTopics&&,std::uint64_t)=delete;
    MqttStartupCommands(const MqttStartupCommands&)=delete;
    MqttStartupCommands& operator=(const MqttStartupCommands&)=delete;
    [[nodiscard]] Phase phase() noexcept {return startup_.phase();}
    [[nodiscard]] bool fragment_pending() const noexcept {return fragments_.pending();}
    [[nodiscard]] Status begin() noexcept {return fragments_.closed()?Status::conflict:fence(startup_.begin());}
    [[nodiscard]] Status bind() noexcept {
        const auto s=fence(startup_.bind());
        if (refreshing_ && s!=Status::ok && phase()==Phase::light_config) disconnect();
        return s;
    }
    // Trusted serialized native owner must supply its receive high-water at
    // both boundaries. No command observed during refresh is replayable after
    // resume. This does not extend the session lease or prove native capture.
    [[nodiscard]] Status refresh(std::uint64_t arrival_floor) noexcept {
        if (refreshing_ || phase()!=Phase::ready) return Status::conflict;
        if (!gate_.native_ready(startup_.session())) return fence(Status::unauthorized);
        if (auto s=fragments_.discard_through(arrival_floor);s!=Status::ok) {disconnect();return s;}
        const auto s=fence(startup_.refresh());
        if (s==Status::ok) refreshing_=true;
        else disconnect();
        return s;
    }
    // Normal applied-state refresh: no availability or discovery writes.
    // Coalesce observations before binding. The trusted caller still fences
    // buffered ingress even on an unchanged-state no-op. If state changes
    // after binding, existing freshness checks fail closed; no blind retry.
    [[nodiscard]] Status refresh_states(std::uint64_t arrival_floor) noexcept {
        if (refreshing_ || phase()!=Phase::ready) return Status::conflict;
        if (!gate_.native_ready(startup_.session())) return fence(Status::unauthorized);
        if (auto s=fragments_.discard_through(arrival_floor);s!=Status::ok) {disconnect();return s;}
        const auto s=fence(startup_.refresh_states());
        if (s==Status::ok) refreshing_=phase()!=Phase::ready;
        else disconnect();
        return s;
    }
    [[nodiscard]] Status resume(std::uint64_t arrival_floor) noexcept {
        if (!refreshing_ || phase()!=Phase::ready) return Status::conflict;
        if (!gate_.ready(startup_.session())) {disconnect();return Status::conflict;}
        if (auto s=fragments_.discard_through(arrival_floor);s!=Status::ok) {disconnect();return s;}
        refreshing_=false;return Status::ok;
    }
    [[nodiscard]] Status stage(std::span<char> scratch={}) noexcept {return fence(startup_.stage(scratch));}
    template<class Port> [[nodiscard]] Status send(Port& port) noexcept {return fence(startup_.send(port));}
    [[nodiscard]] Status ack(network::PublicationTicket t,std::uint16_t packet) noexcept {return fence(startup_.ack(t,packet));}
    template<class Port> [[nodiscard]] Status subscribe(Port& port) noexcept {return fence(startup_.subscribe(port));}
    [[nodiscard]] Status suback(network::SubscriptionTicket t,std::uint16_t packet,unsigned qos) noexcept {
        return fence(startup_.suback(t,packet,qos));
    }
    [[nodiscard]] Status service() noexcept {
        if (auto s=fence(startup_.service());s!=Status::ok) return s;
        if (phase()!=Phase::ready) return Status::ok;
        if (!gate_.native_ready(startup_.session())) return fence(Status::unauthorized);
        if (refreshing_) return Status::ok;
        const auto status=fragments_.service();
        if (status!=Status::ok) disconnect();
        return status;
    }
    void disconnect() noexcept {fragments_.disconnect();startup_.disconnect();}
    [[nodiscard]] Status confirm_closed(std::uint64_t session) noexcept {return startup_.confirm_closed(session);}
    [[nodiscard]] LightFragmentReceipt push_at_arrival(std::uint64_t session,std::uint64_t ordinal,
            std::string_view topic,bool retained,std::size_t total,std::size_t offset,std::string_view bytes,
            contracts::ControlStamp arrival) noexcept {
        if (phase()!=Phase::ready || refreshing_) return {Status::unauthorized};
        const auto r=fragments_.push_at_arrival(session,ordinal,topic,retained,total,offset,bytes,arrival);
        (void)fence(r.status);return r;
    }
private:
    [[nodiscard]] Status fence(Status status) noexcept {
        if (phase()==Phase::close_required) fragments_.disconnect();
        return status;
    }
    Startup startup_;
    IngressGate gate_;
    Fragments fragments_;
    bool refreshing_{};
};

} // namespace luma::app
