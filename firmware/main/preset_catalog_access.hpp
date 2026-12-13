#pragma once

#include "scoped_request_admission.hpp"
#include "luma/storage/preset_store.hpp"

namespace luma::app {

enum class CatalogAction : std::uint8_t { select, create, replace, erase };
// Peer is supplied by a trusted authenticated adapter, not decoded from data.
// Runtime and storage epochs/revisions are independent freshness domains.
struct CatalogRequest {
    CommandPeer peer;
    std::uint64_t runtime_epoch{}, expires_us{};
    storage::CatalogStamp catalog;
    std::uint32_t preset_id{};
};

// App-private cold-path composition, single owner task, no retained request or
// endpoint. Gate/Store/Root outlive calls; no callbacks may reenter them.
// Gate: monotonic now_us(), live epoch(), permits(request, action), and
// write_ready(request) (maintenance + resource proof for the entire write).
// All are bounded/noexcept. Gate is a trusted policy, not TLS/identity proof.
// Native storage port must independently hold the maintenance proof through
// actual commit. A synchronous committed write cannot be undone by revocation.
// No optimistic selected-preset state; select returns admission receipt only.
template<class Store,class Gate>
class PresetCatalogAccess final {
    using Status=contracts::Status;
    using Receipt=contracts::Result<storage::CatalogReceipt>;
public:
    PresetCatalogAccess(Store& store,Gate& gate,std::uint64_t max_ttl) noexcept
        : store_(store),gate_(gate),max_ttl_(max_ttl) {}
    PresetCatalogAccess(const PresetCatalogAccess&)=delete;
    PresetCatalogAccess& operator=(const PresetCatalogAccess&)=delete;

    // Explicit selection resolves an owned immutable scene, then invokes the
    // existing common endpoint. Catalog auth is rechecked after cold IO.
    // The normal gateway owns light auth, revision, TTL, dedup and OFF fences.
    template<class Root>
    [[nodiscard]] AdmissionReceipt select(Root& root,CatalogRequest request,
            std::optional<std::uint64_t> light_revision,std::uint64_t request_id) noexcept {
        if (auto s=check(request,CatalogAction::select);s!=Status::ok) return {s};
        const bool native=is_native(request.peer.transport);
        if (native!=static_cast<bool>(request_id) || (native && !light_revision)) return {Status::invalid};
        const auto endpoint=root.endpoint(request.peer);
        if (!endpoint) return {Status::conflict};
        {
            const auto live=root.intent();
            if (!live || live->stamp.epoch!=request.runtime_epoch) return {Status::conflict};
        }
        auto bytes=store_.resolve(request.catalog,request.preset_id);
        if (!bytes.ok()) return {bytes.status()};
        if (auto s=check(request,CatalogAction::select);s!=Status::ok) return {s};
        // The bound endpoint rechecks the runtime epoch at submission. Do
        // not preempt the gateway's historical native replay with a stale
        // light-revision check, or retain a second intent snapshot.
        return endpoint->submit_preset(*bytes.get(),request.expires_us,light_revision,request_id);
    }

    // Only native management transports are admitted by this candidate.
    // These methods do not create a separate request-ID replay namespace:
    // exact catalog generation is the compare-and-commit token.
    [[nodiscard]] Receipt create(CatalogRequest request,std::span<const std::uint8_t> scene) noexcept {
        if (auto s=check(request,CatalogAction::create);s!=Status::ok) return Receipt::failure(s);
        return store_.create_checked(request.catalog,scene,[&]() noexcept {return check(request,CatalogAction::create);});
    }
    [[nodiscard]] Receipt replace(CatalogRequest request,std::span<const std::uint8_t> scene) noexcept {
        if (auto s=check(request,CatalogAction::replace);s!=Status::ok) return Receipt::failure(s);
        return store_.replace_checked(request.catalog,request.preset_id,scene,[&]() noexcept {return check(request,CatalogAction::replace);});
    }
    [[nodiscard]] Receipt erase(CatalogRequest request) noexcept {
        if (auto s=check(request,CatalogAction::erase);s!=Status::ok) return Receipt::failure(s);
        return store_.erase_checked(request.catalog,request.preset_id,[&]() noexcept {return check(request,CatalogAction::erase);});
    }
private:
    static constexpr bool is_native(ControlTransport t) noexcept {
        return t==ControlTransport::rest || t==ControlTransport::websocket;
    }
    [[nodiscard]] Status check(const CatalogRequest& r,CatalogAction action) noexcept {
        static_assert(noexcept(gate_.now_us()) && noexcept(gate_.epoch()) &&
                      noexcept(gate_.permits(r,action)) && noexcept(gate_.write_ready(r)));
        const auto t=r.peer.transport;
        const bool native=is_native(t);
        if (!r.peer.principal || !r.peer.session || (!native && t!=ControlTransport::mqtt && t!=ControlTransport::home_assistant))
            return Status::unauthorized;
        if (action!=CatalogAction::select && !native) return Status::unauthorized;
        if (!gate_.permits(r,action)) return Status::unauthorized;
        if (!r.runtime_epoch || r.runtime_epoch!=gate_.epoch()) return Status::conflict;
        const auto now=gate_.now_us();
        if (clock_fault_ || now<last_) {clock_fault_=true;return Status::conflict;}
        last_=now;
        if (!max_ttl_ || now>=r.expires_us || r.expires_us-now>max_ttl_) return Status::timeout;
        if ((action==CatalogAction::create)!=(!r.preset_id)) return Status::invalid;
        if (action!=CatalogAction::select && !gate_.write_ready(r)) return Status::busy;
        return Status::ok;
    }
    Store& store_;Gate& gate_;
    const std::uint64_t max_ttl_;
    std::uint64_t last_{};
    bool clock_fault_{};
};

} // namespace luma::app
