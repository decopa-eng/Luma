#pragma once

#include "owner_workspace_bridge.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <type_traits>

namespace luma::qualification {

// Qualification only. Caller owns this exact object and serializes all calls
// (including observation) on the same task as the vendor table owner. This
// is not allocation permission, resource admission, a task or mic consent.
// It places the existing bridge and canonical workspace outside the probe's
// automatic storage; it does not reduce their object extents or guarantee RAM.
class CallerWorkspaceStorage512 final {
    using Bridge = OwnerWorkspaceBridge512;
    using Workspace = audio_dsp::FftWorkspace;
    using Owner = app::EspDspTableOwner;
    using Status = contracts::Status;
    using Result = contracts::Result<std::uint32_t>;

public:
    constexpr CallerWorkspaceStorage512() noexcept = default;
    CallerWorkspaceStorage512(const CallerWorkspaceStorage512&) = delete;
    CallerWorkspaceStorage512& operator=(const CallerWorkspaceStorage512&) = delete;
    CallerWorkspaceStorage512(CallerWorkspaceStorage512&&) = delete;
    CallerWorkspaceStorage512& operator=(CallerWorkspaceStorage512&&) = delete;

    static constexpr std::size_t bridge_offset() noexcept { return offsetof(CallerWorkspaceStorage512, bridge_bytes_); }
    static constexpr std::size_t canonical_offset() noexcept { return offsetof(CallerWorkspaceStorage512, canonical_); }
    static constexpr std::size_t busy_offset() noexcept { return offsetof(CallerWorkspaceStorage512, busy_); }

    [[nodiscard]] bool idle_clear() const noexcept {
        if (busy_) return false; // never inspect live bridge storage
        for (auto value : bridge_bytes_) if (value != std::byte{}) return false;
        for (const auto& value : canonical_) if (value.re != 0 || value.im != 0) return false;
        return true;
    }

    [[nodiscard]] Result run(app::EspDspTableOps ops) noexcept {
        if (busy_) return Result::failure(Status::busy);
        if (!idle_clear()) return Result::failure(Status::driver_fault);
        // Scoped admission of this local storage object only, before any
        // vendor observation. Not a system resource reservation. A nested
        // callback cannot reconstruct or wipe an active object.
        Scope scope(*this);
        auto& owner = Owner::instance();
        auto lease = owner.open(ops);
        if (!lease.ok()) return Result::failure(lease.status());
        auto& bridge = scope.construct(*lease.get());
        const auto status = bridge.transform(canonical_);
        if (status != Status::ok) return Result::failure(status);
        if (!bridge.scratch_clear()) return Result::failure(Status::driver_fault);
        const auto retired = owner.retire(*lease.get());
        if (retired != Status::ok) return Result::failure(retired);
        // Consume the same zero-input transform output as the existing stack
        // probe before wiping. Mock fixtures supply a nonzero result pattern.
        std::uint32_t checksum = 0x4c445342U;
        for (const auto& component : canonical_) {
            checksum = (checksum << 1) | (checksum >> 31);
            checksum ^= static_cast<std::uint16_t>(component.re);
            checksum = (checksum << 1) | (checksum >> 31);
            checksum ^= static_cast<std::uint16_t>(component.im);
        }
        return Result::success(std::uint32_t{checksum});
    }

private:
    // A real std::byte array provides aligned placement storage. It is never
    // treated as a live Bridge until construct_at returns its typed pointer.
    alignas(Bridge) std::byte bridge_bytes_[sizeof(Bridge)]{};
    Workspace canonical_{};
    bool busy_{};

    class Scope final {
    public:
        explicit Scope(CallerWorkspaceStorage512& storage) noexcept : storage_(storage) { storage_.busy_ = true; }
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
        Scope(Scope&&) = delete;
        Scope& operator=(Scope&&) = delete;
        [[nodiscard]] Bridge& construct(app::EspDspTableToken token) noexcept {
            // Exactly one call, only after open succeeds. No heap or raw
            // pointer escape. This does not alias canonical components.
            bridge_ = std::construct_at(reinterpret_cast<Bridge*>(storage_.bridge_bytes_), token);
            return *bridge_;
        }
        ~Scope() noexcept {
            if (bridge_ != nullptr) std::destroy_at(bridge_);
            // After lifetime ends, clear storage and canonical fields on ALL
            // acquired paths, before releasing the local busy gate. Ordinary
            // C++ writes, not a secure/physical erase assertion.
            for (auto& value : storage_.bridge_bytes_) value = std::byte{};
            storage_.canonical_.fill({});
            storage_.busy_ = false;
        }
    private:
        CallerWorkspaceStorage512& storage_;
        Bridge* bridge_{};
    };
};

static_assert(std::is_standard_layout_v<CallerWorkspaceStorage512>);
static_assert(std::is_trivially_destructible_v<CallerWorkspaceStorage512>);
static_assert(alignof(CallerWorkspaceStorage512) == alignof(OwnerWorkspaceBridge512));
static_assert(CallerWorkspaceStorage512::bridge_offset() == 0);
static_assert(CallerWorkspaceStorage512::canonical_offset() == sizeof(OwnerWorkspaceBridge512));
static_assert(CallerWorkspaceStorage512::busy_offset() == sizeof(OwnerWorkspaceBridge512) + sizeof(audio_dsp::FftWorkspace));

} // namespace luma::qualification
