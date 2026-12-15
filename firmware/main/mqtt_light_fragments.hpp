#pragma once

#include "mqtt_light_ingress.hpp"

namespace luma::app {

struct LightFragmentReceipt {
    contracts::Status status;
    bool complete{}; // complete message passed to ingress; not applied or ACKed
};

// Single serialized owner, one owned assembly buffer. The trusted native
// adapter normalizes every fragment's exact topic/retain/total/offset and
// assigns a strictly increasing receive ordinal (NOT MQTT packet ID).
// No concurrent or reentrant calls. No native fragment or transport proof.
// One immutable session lease; no rebind, no automatic retry. Capacity is
// explicitly admitted by the caller; 4096 is a ceiling, not a target budget.
template<std::size_t Capacity,class Root,class Gate>
class MqttLightFragments final {
    static_assert(Capacity>0 && Capacity<=4096);
    using Status=contracts::Status;
public:
    MqttLightFragments(Root& root,Gate& gate,const network::MqttTopics& topics,CommandPeer peer,
            std::uint64_t epoch,std::uint64_t expires) noexcept
        :ingress_(root,gate,topics,peer,epoch,expires) {}
    MqttLightFragments(Root&,Gate&,const network::MqttTopics&&,CommandPeer,std::uint64_t,std::uint64_t)=delete;
    MqttLightFragments(const MqttLightFragments&)=delete;
    MqttLightFragments& operator=(const MqttLightFragments&)=delete;
    [[nodiscard]] bool pending() const noexcept {return total_!=0;}
    void disconnect() noexcept {clear();closed_=true;}
    [[nodiscard]] Status service() noexcept {
        if (closed_) return Status::conflict;
        if (!pending()) return ingress_.time();
        const auto topic=ingress_.topics_.topic(network::TopicRole::light_set);
        if (!topic.ok()) return reject(topic.status()).status;
        auto observed=ingress_.fragment_stamp(ingress_.peer_.session,topic.get()->view(),false);
        if (!observed.ok()) return reject(observed.status()).status;
        if (!same(*observed.get())) return reject(Status::conflict).status;
        return Status::ok;
    }
    [[nodiscard]] LightFragmentReceipt push(std::uint64_t session,std::uint64_t ordinal,std::string_view topic,
            bool retained,std::size_t total,std::size_t offset,std::string_view bytes) noexcept {
        return push_impl(session,ordinal,topic,retained,total,offset,bytes,{});
    }
    // Buffered delivery supplies the original first-fragment observation
    // on every fragment. It must not be reconstructed at dequeue time.
    [[nodiscard]] LightFragmentReceipt push_at_arrival(std::uint64_t session,std::uint64_t ordinal,std::string_view topic,
            bool retained,std::size_t total,std::size_t offset,std::string_view bytes,contracts::ControlStamp arrival) noexcept {
        return push_impl(session,ordinal,topic,retained,total,offset,bytes,arrival);
    }
private:
    [[nodiscard]] LightFragmentReceipt push_impl(std::uint64_t session,std::uint64_t ordinal,std::string_view topic,
            bool retained,std::size_t total,std::size_t offset,std::string_view bytes,
            std::optional<contracts::ControlStamp> arrival) noexcept {
        if (!session || session!=ingress_.peer_.session) return {Status::unauthorized};
        if (closed_ || !ordinal || ordinal<ordinal_) return {Status::conflict};
        if (ordinal>ordinal_) {
            ordinal_=ordinal;
            if (pending() || offset) return reject(Status::conflict);
        } else if (!pending()) return {Status::conflict};
        if (!total || total>Capacity || offset>total || bytes.empty() || bytes.size()>total-offset)
            return reject(Status::invalid);
        if (pending() && (total!=total_ || offset!=used_)) return reject(Status::conflict);
        auto observed=ingress_.fragment_stamp(session,topic,retained);
        if (!observed.ok()) return reject(observed.status());
        if (arrival && contracts::check_expectation(*observed.get(),{arrival->epoch,arrival->off_fence,arrival->revision})!=Status::ok)
            return reject(Status::conflict);
        if (!pending()) {stamp_=*observed.get();total_=static_cast<std::uint16_t>(total);}
        else if (!same(*observed.get())) return reject(Status::conflict);
        for (char c:bytes) buffer_[used_++]=c;
        if (used_!=total_) return {Status::ok,false};
        // Keep the captured first-fragment stamp through the final authority
        // and time checks inside the existing complete-message ingress.
        const auto status=ingress_.submit_impl(session,topic,{buffer_.data(),used_},retained,stamp_);
        clear();return {status,true};
    }
    [[nodiscard]] bool same(contracts::ControlStamp stamp) const noexcept {
        return contracts::check_expectation(stamp,{stamp_.epoch,stamp_.off_fence,stamp_.revision})==Status::ok;
    }
    void clear() noexcept {total_=used_=0;stamp_={};}
    [[nodiscard]] LightFragmentReceipt reject(Status s) noexcept {clear();return {s,false};}
    MqttLightIngress<Root,Gate> ingress_;
    std::array<char,Capacity> buffer_{};
    contracts::ControlStamp stamp_{};
    std::uint64_t ordinal_{};
    std::uint16_t total_{},used_{};
    bool closed_{};
};

} // namespace luma::app
