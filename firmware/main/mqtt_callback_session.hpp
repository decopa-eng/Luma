#pragma once

#include "mqtt_native_receive.hpp"
#include "luma/network/mqtt_bootstrap.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

namespace luma::app {

// Immutable registration identity issued by the trusted native session owner.
// The handle is compared only, never dereferenced. The session must belong to
// that particular registration, NOT be sampled from a current global session.
// Global monotone session issuance/exhaustion belongs to the native owner;
// this one-shot bridge neither increments nor resets the session identifier.
struct MqttCallbackIdentity {
    const void* client{};
    std::uint64_t session{};
    bool operator==(const MqttCallbackIdentity&) const noexcept = default;
};

// Portable single-session candidate for exact callback/transaction binding.
// All methods require the *same*, externally serialized owner context; the
// reentry latch below is not a lock or a cross-task synchronization proof.
// No MQTT/TLS call, payload copy, timer, dynamic allocation, queue, or task.
// A future native adapter must independently prove callback serialization,
// immutable registration and session issuance, clean session/TLS/ACL/LWT,
// synchronous submission and readable callback extents. No owner authority is
// granted here. On local retirement it must close/revoke the actual owner and
// quarantine transport. This object and registration context must survive
// every callback (including rejected ones) until separate unregister/stop and
// all-invocations-returned evidence. Local idle is NOT that evidence.
//
// SDK 3.1.1 PUBACK/SUBACK callbacks expose a packet ID, not the original Luma
// ticket. Remember the submitted ticket, not a reconstructed current ticket.
// Packet IDs can repeat in one session. Reject reuse across BOTH operation
// kinds and fail closed on finite history exhaustion BEFORE another send.
// Explicit capacity is an experiment input, not a product budget/default.
template<std::size_t MaxPackets>
requires (MaxPackets>0 && MaxPackets<=256)
class MqttCallbackSession final {
    using Status=contracts::Status;
    using PacketResult=contracts::Result<std::uint16_t>;
    using PublicationTicket=network::PublicationTicket;
    using SubscriptionTicket=network::SubscriptionTicket;
    using TopicRole=network::TopicRole;
    enum class State : std::uint8_t { dormant, open, retired };
    enum class Kind : std::uint8_t { none, publication, subscription };
    struct CallExit {
        bool& active;
        ~CallExit() noexcept {active=false;}
    };
public:
    explicit MqttCallbackSession(MqttCallbackIdentity identity) noexcept :identity_(identity) {}
    MqttCallbackSession(const MqttCallbackSession&)=delete;
    MqttCallbackSession& operator=(const MqttCallbackSession&)=delete;
    [[nodiscard]] Status open_local() noexcept {
        if (!identity_.client || !identity_.session) return Status::invalid;
        if (state_!=State::dormant) return Status::conflict;
        state_=State::open;
        return Status::ok;
    }
    [[nodiscard]] MqttCallbackIdentity identity() const noexcept {return identity_;}
    [[nodiscard]] bool retired() const noexcept {return state_==State::retired;}
    [[nodiscard]] bool pending() const noexcept {return kind_!=Kind::none;}
    [[nodiscard]] bool local_retired_idle() const noexcept {return retired() && !call_active_;}
    [[nodiscard]] std::size_t used_packets() const noexcept {return used_;}
    // Disconnect or synchronous authority revocation may retire during a call.
    // The outer call must NOT subsequently return success or bind an ID.
    void retire_local() noexcept {
        state_=State::retired;
        kind_=Kind::none;
        packet_=0;
    }

    // Invoke returns the actual SDK-shaped signed packet ID (not a success
    // boolean or an arbitrary synthetic ID in production). Submit only after
    // live authority checked by the existing lane; this never checks ACL.
    template<class Invoke>
    [[nodiscard]] PacketResult submit_publish(PublicationTicket ticket,Invoke&& invoke) noexcept {
        if (!ticket.session || ticket.session!=identity_.session) return PacketResult::failure(Status::unauthorized);
        if (const auto s=admit_call(identity_);s!=Status::ok) return PacketResult::failure(s);
        CallExit end{call_active_};
        if (pending()) return PacketResult::failure(Status::busy);
        if (publication_sequence_==UINT64_MAX) {retire_local();return PacketResult::failure(Status::resource_limit);}
        if (!ticket.sequence || ticket.sequence<=publication_sequence_) return PacketResult::failure(Status::conflict);
        auto result=submit_packet(invoke);
        if (!result.ok()) return result;
        publication_sequence_=ticket.sequence;
        kind_=Kind::publication;
        return result;
    }
    template<class Invoke>
    [[nodiscard]] PacketResult submit_subscribe(SubscriptionTicket ticket,Invoke&& invoke) noexcept {
        if (!ticket.session || ticket.session!=identity_.session) return PacketResult::failure(Status::unauthorized);
        if (const auto s=admit_call(identity_);s!=Status::ok) return PacketResult::failure(s);
        CallExit end{call_active_};
        if (pending()) return PacketResult::failure(Status::busy);
        const auto role=role_bit(ticket.role);
        if (!role) return PacketResult::failure(Status::invalid);
        if ((subscription_roles_&role)!=0) return PacketResult::failure(Status::conflict);
        auto result=submit_packet(invoke);
        if (!result.ok()) return result;
        subscription_roles_=static_cast<std::uint8_t>(subscription_roles_|role);
        subscription_role_=ticket.role;
        kind_=Kind::subscription;
        return result;
    }

    template<class Ack>
    [[nodiscard]] Status published(MqttCallbackIdentity source,int packet,Ack&& ack) noexcept {
        if (const auto s=admit_call(source);s!=Status::ok) return s;
        CallExit end{call_active_};
        if (!matches(Kind::publication,packet)) return Status::conflict;
        static_assert(noexcept(ack(PublicationTicket{identity_.session,publication_sequence_},packet_)));
        return finish_ack(ack(PublicationTicket{identity_.session,publication_sequence_},packet_));
    }

    // Only the one-topic, MQTT 3.1.1 subscribe admitted by the owner is
    // supported. A return code byte must have independently proven readable
    // extent; never build a span using unvalidated SDK data_len.
    // The adapter supplies separate native no-error/protocol evidence.
    template<class Ack>
    [[nodiscard]] Status subscribed(MqttCallbackIdentity source,int packet,bool protocol_311,
            bool native_no_error,std::span<const std::uint8_t> grants,int grant_len,Ack&& ack) noexcept {
        if (const auto s=admit_call(source);s!=Status::ok) return s;
        CallExit end{call_active_};
        if (!matches(Kind::subscription,packet)) return Status::conflict;
        if (!protocol_311 || !native_no_error || grant_len!=1 || grants.empty() || grants[0]!=1) {
            retire_local();return Status::invalid;
        }
        static_assert(noexcept(ack(SubscriptionTicket{identity_.session,subscription_role_},packet_,1U)));
        return finish_ack(ack(SubscriptionTicket{identity_.session,subscription_role_},packet_,1U));
    }

    // Source session belongs to the immutable registration; event carries the
    // same capture identity. No raw pointer conversion or topic routing here.
    // Existing MqttNativeReceive / MqttStartupCommands remain responsible for
    // metadata, arrival stamp, ordinal, fragment ownership and command scope.
    // Caller must route actual complete birth via the existing exact topic
    // and authorization checks; no alternate externally stamped path.
    template<class Receive>
    [[nodiscard]] auto data(MqttCallbackIdentity source,const NativeMqttData& event,Receive&& receive) noexcept
        -> decltype(receive(event)) {
        using Receipt=decltype(receive(event));
        static_assert(noexcept(receive(event)));
        if (event.session!=source.session) return Receipt{Status::unauthorized};
        if (const auto s=admit_call(source);s!=Status::ok) return Receipt{s};
        CallExit end{call_active_};
        const auto result=receive(event);
        // Invalid application payloads are not a broken transport by
        // themselves. Existing owner decides authority; retirement is latched.
        if (retired()) return Receipt{Status::conflict};
        return result;
    }
    template<class Receive>
    [[nodiscard]] Status birth(MqttCallbackIdentity source,const NativeMqttData& event,Receive&& receive) noexcept {
        static_assert(noexcept(receive(event)));
        if (event.session!=source.session) return Status::unauthorized;
        if (const auto s=admit_call(source);s!=Status::ok) return s;
        CallExit end{call_active_};
        const auto result=receive(event);
        return retired()?Status::conflict:result;
    }

private:
    [[nodiscard]] Status admit_call(MqttCallbackIdentity source) noexcept {
        if (!identity_.client || !identity_.session || source!=identity_) return Status::unauthorized;
        if (state_!=State::open) return Status::conflict;
        // A callback reentering the owner while native submission has not
        // returned is ambiguous. Retire; never guess an original ticket.
        if (call_active_) {retire_local();return Status::driver_fault;}
        call_active_=true;
        return Status::ok;
    }
    [[nodiscard]] static std::uint8_t role_bit(TopicRole role) noexcept {
        switch(role) {
        case TopicRole::light_set:return 1;
        case TopicRole::preset_set:return 2;
        case TopicRole::birth:return 4;
        default:return 0;
        }
    }
    [[nodiscard]] static bool valid_packet(int packet) noexcept {
        return packet>0 && packet<=65535;
    }
    template<class Invoke>
    [[nodiscard]] PacketResult submit_packet(Invoke& invoke) noexcept {
        static_assert(noexcept(invoke()) && std::is_same_v<decltype(invoke()),int>);
        if (used_==MaxPackets) {retire_local();return PacketResult::failure(Status::resource_limit);}
        const int id=invoke();
        if (retired()) return PacketResult::failure(Status::conflict);
        if (!valid_packet(id)) {retire_local();return PacketResult::failure(Status::driver_fault);}
        const auto packet=static_cast<std::uint16_t>(id);
        for (std::size_t i=0;i<used_;++i) {
            // A real submission may already have escaped. This is only a
            // local veto, not cancellation; native teardown is required.
            if (used_packets_[i]==packet) {retire_local();return PacketResult::failure(Status::driver_fault);}
        }
        used_packets_[used_++]=packet;
        packet_=packet;
        return PacketResult::success(std::uint16_t{packet});
    }
    [[nodiscard]] bool matches(Kind expected,int packet) const noexcept {
        return kind_==expected && valid_packet(packet) && packet_==static_cast<std::uint16_t>(packet);
    }
    [[nodiscard]] Status finish_ack(Status status) noexcept {
        if (retired()) return Status::conflict;
        if (status!=Status::ok) {retire_local();return status;}
        kind_=Kind::none;packet_=0;
        return Status::ok;
    }
    const MqttCallbackIdentity identity_;
    std::array<std::uint16_t,MaxPackets> used_packets_{};
    std::uint64_t publication_sequence_{};
    std::size_t used_{};
    std::uint16_t packet_{};
    TopicRole subscription_role_{};
    std::uint8_t subscription_roles_{};
    State state_{State::dormant};
    Kind kind_{Kind::none};
    bool call_active_{};
};

} // namespace luma::app
