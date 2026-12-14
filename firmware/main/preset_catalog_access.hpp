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

// App-private cold-path composition, single owner task, no retained endpoint.
// Gate/Store/Root outlive calls; no callback may reenter selection or mutation.
// ReferenceSlots is explicit admitted metadata capacity; zero preserves legacy
// behavior and cannot issue tagged witnesses. Gate clock and runtime command
// clock must share the same monotonic domain.
// Gate: monotonic now_us(), live epoch(), permits(request, action), and
// write_ready(request) (maintenance + resource proof for the entire write).
// All are bounded/noexcept. Gate is a trusted policy, not TLS/identity proof.
// Native storage port must independently hold the maintenance proof through
// actual commit. A synchronous committed write cannot be undone by revocation.
// No optimistic selected-preset state; select returns admission receipt only.
template<class Store,class Gate,std::size_t ReferenceSlots=0>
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
        if constexpr (ReferenceSlots==0) {
            return endpoint->submit_preset(*bytes.get(),request.expires_us,light_revision,request_id);
        } else {
            // Explicit tagged path: no fallback to untagged submit_preset.
            // The witness is provenance, not permission. Synchronous submit
            // may query permits_preset but cannot reenter selection or edits.
            auto scene=contracts::ScenePresetCodec::decode(*bytes.get(),UINT32_MAX);
            if (!scene.ok()) return {scene.status()};
            const auto current=store_.stamp();
            if (!current.ok()) return {current.status()};
            if (*current.get()!=request.catalog) return {Status::conflict};
            const OwnerCommand command{request.peer,CommandOperation::light,request.runtime_epoch,request.expires_us,
                light_revision,scene.get()->patch(),{request.catalog.epoch,request.catalog.generation,request.preset_id}};
            static_assert(noexcept(endpoint->submit(command,request_id)));
            if (!valid_preset_reference(command)) return {Status::invalid};
            StoredOwnerCommand* vacant=nullptr;
            for (auto& record:references_) {
                // Never evict a still-live exact witness to admit a new command.
                if (!record.peer.preset_id || record.expires_us<=last_ || record.epoch!=request.runtime_epoch ||
                    record.catalog_epoch!=request.catalog.epoch || record.catalog_generation!=request.catalog.generation) {
                    if (!vacant) vacant=&record;
                } else if (same_reference(record,command)) return endpoint->submit(command,request_id);
            }
            if (!vacant) return {Status::busy};
            *vacant=StoredOwnerCommand(command);
            const auto receipt=endpoint->submit(command,request_id);
            if (receipt.status!=Status::ok) *vacant={};
            return receipt;
        }
    }

    // Owner-task in-memory revalidation for admission/dispatch and future
    // scene publication. An exact witness does not authorize a command: live
    // policy, runtime epoch, deadline and ready catalog stamp are mandatory.
    // Store's exclusive owner and generation contract prohibit same-stamp
    // catalog mutation; this is not native storage authentication.
    [[nodiscard]] bool permits_preset(const OwnerCommand& command) noexcept {
        if (command.preset.empty() || !valid_preset_reference(command)) return false;
        for (const auto& record:references_) {
            if (!same_reference(record,command)) continue;
            const CatalogRequest request{command.peer,command.epoch,command.expires_us,
                {command.preset.catalog_epoch,command.preset.generation},command.preset.id};
            if (check(request,CatalogAction::select)!=Status::ok) return false;
            const auto current=store_.stamp();
            return current.ok() && *current.get()==request.catalog;
        }
        return false;
    }

    // Cold owner-task reporting, separate from request authorization/expiry.
    // Never publish a historical ID if the catalog is not ready or its
    // generation has changed. The caller still owns read/transport authority.
    template<class Scene>
    [[nodiscard]] PresetReference reported_selection(const Scene& scene) const noexcept {
        static_assert(noexcept(scene.reported_selection(std::uint64_t{},std::uint64_t{})));
        const auto current=store_.stamp();
        return current.ok()?scene.reported_selection(current.get()->epoch,current.get()->generation):PresetReference{};
    }

    // Explicit cold owner reconciliation, not an admitted command, selection
    // by content, or implicit refresh during reporting. No new witness. The
    // request authorizes reading the same historical ID at a fresh stamp.
    // Keep the owner/gate/store serialized and do not reenter from policy.
    template<class Scene>
    [[nodiscard]] Status reconcile_selection(Scene& scene,CatalogRequest request) noexcept {
        if constexpr (ReferenceSlots==0) return Status::unsupported;
        if (auto admitted=check(request,CatalogAction::select);admitted!=Status::ok) return admitted;
        const auto previous=scene.last_committed_selection();
        if (!previous || previous->preset.empty() || previous->scene.request_stamp.epoch!=request.runtime_epoch ||
            previous->preset.catalog_epoch!=request.catalog.epoch || previous->preset.id!=request.preset_id ||
            request.catalog.generation<=previous->preset.generation) return Status::conflict;
        auto bytes=store_.resolve(request.catalog,request.preset_id);
        if (!bytes.ok()) return bytes.status();
        if (auto authorized=check(request,CatalogAction::select);authorized!=Status::ok) return authorized;
        auto resolved=contracts::ScenePresetCodec::decode(*bytes.get(),UINT32_MAX);
        if (!resolved.ok()) return resolved.status();
        const auto permit=[&]() noexcept {
            if (auto authorized=check(request,CatalogAction::select);authorized!=Status::ok) return authorized;
            const auto current=store_.stamp();
            if (!current.ok()) return current.status();
            return *current.get()==request.catalog?Status::ok:Status::conflict;
        };
        return scene.reconcile_preset_reference(*previous,
            {request.catalog.epoch,request.catalog.generation,request.preset_id},resolved.get()->patch(),permit);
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
    [[nodiscard]] static bool same_reference(const StoredOwnerCommand& record,const OwnerCommand& c) noexcept {
        if (record.peer.preset_id!=c.preset.id || record.catalog_epoch!=c.preset.catalog_epoch ||
            record.catalog_generation!=c.preset.generation || record.epoch!=c.epoch ||
            record.expires_us!=c.expires_us || record.peer.principal!=c.peer.principal ||
            record.peer.session!=c.peer.session || record.peer.transport!=c.peer.transport ||
            record.peer.operation!=c.operation) return false;
        const auto old=record.expand();
        return old.revision==c.revision && old.patch.power==c.patch.power && old.patch.brightness==c.patch.brightness &&
            old.patch.color==c.patch.color && old.patch.effect==c.patch.effect;
    }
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
    [[no_unique_address]] std::array<StoredOwnerCommand,ReferenceSlots> references_{};
};

} // namespace luma::app
