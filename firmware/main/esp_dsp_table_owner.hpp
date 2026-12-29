#pragma once

#include "luma/contracts/result.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>

namespace luma::app {

// Research candidate for the single process-wide N512 SC16 vendor-global
// resource. All calls (including observation) require the same externally
// serialized owner task, with no other vendor users or ISR access. This does
// not establish that native scheduling, permissions or vendor ABI are safe.
// Storage is permanent and therefore never returned on a failed teardown.
struct EspDspTableState final {
    const std::int16_t* table{}; // only observed live; not dereferenced here
    int size{};
    bool initialized{};
    bool vendor_allocated{};
};

struct EspDspTableOps final {
    EspDspTableState (*observe)() noexcept{};
    bool (*initialize)(std::int16_t*, int) noexcept{};
    bool (*transform)(std::int16_t*, int, std::int16_t*) noexcept{};
    void (*deinitialize)() noexcept{};
};

struct EspDspTableToken final {
    std::uint32_t generation{};
};

class EspDspTableOwner final {
    using Status = contracts::Status;
    using TokenResult = contracts::Result<EspDspTableToken>;
    enum class State : std::uint8_t { idle, opening, active, working, closing, quarantined };
public:
    static constexpr std::size_t size = 512;
    static constexpr std::size_t data_elements = 2 * size;
    static constexpr std::size_t alignment = 16;
    static constexpr std::int16_t component_limit = 8192;

    [[nodiscard]] static EspDspTableOwner& instance() noexcept {
        static constinit EspDspTableOwner owner;
        return owner;
    }
    EspDspTableOwner(const EspDspTableOwner&) = delete;
    EspDspTableOwner& operator=(const EspDspTableOwner&) = delete;
    EspDspTableOwner(EspDspTableOwner&&) = delete;
    EspDspTableOwner& operator=(EspDspTableOwner&&) = delete;

    // Ops are trusted lifetime-stable functions; they do not escape the
    // serialized domain, borrow the table beyond the admitted vendor state,
    // or invoke any unbound vendor operation. Token is a freshness receipt,
    // not authorization or proof of audio consent.
    [[nodiscard]] TokenResult open(EspDspTableOps ops) noexcept {
        if (state_ != State::idle) return TokenResult::failure(blocked());
        if (!ops.observe || !ops.initialize || !ops.transform || !ops.deinitialize)
            return TokenResult::failure(Status::invalid);
        if (generation_ == std::numeric_limits<std::uint32_t>::max())
            return TokenResult::failure(Status::resource_limit);
        state_ = State::opening;  // before even observation (re-entry denied)
        ops_ = ops;
        if (!clean(ops_.observe())) return TokenResult::failure(quarantine());
        if (!ops_.initialize(table_.data(), static_cast<int>(size)))
            return TokenResult::failure(quarantine());
        if (!owns(ops_.observe())) return TokenResult::failure(quarantine());
        ++generation_;
        state_ = State::active;
        return TokenResult::success(EspDspTableToken{generation_});
    }

    // Synchronously transform a separately resident/readable aligned real
    // input workspace; no vendor call outside the bounded numerical envelope.
    // On failure the caller must discard the workspace, which may be modified.
    [[nodiscard]] Status transform(EspDspTableToken token, std::span<std::int16_t> data) noexcept {
        if (state_ != State::active) return blocked();
        if (!matches(token)) return Status::conflict;
        if (data.size() != data_elements ||
            reinterpret_cast<std::uintptr_t>(data.data()) % alignment != 0)
            return Status::invalid;
        for (std::size_t i = 0; i < data_elements; i += 2) {
            if (data[i + 1] != 0) return Status::invalid;
            if (data[i] < -component_limit || data[i] > component_limit) return Status::resource_limit;
        }
        state_ = State::working;
        if (!owns(ops_.observe())) return quarantine();
        if (!ops_.transform(data.data(), static_cast<int>(size), table_.data())) return quarantine();
        if (!owns(ops_.observe())) return quarantine();
        state_ = State::active;
        return Status::ok;
    }

    // Caller must separately prove there is no pending or concurrent native
    // work. A failed or ambiguous observation never issues speculative deinit.
    [[nodiscard]] Status retire(EspDspTableToken token) noexcept {
        if (state_ != State::active) return blocked();
        if (!matches(token)) return Status::conflict;
        state_ = State::closing;
        if (!owns(ops_.observe())) return quarantine();
        ops_.deinitialize();
        // Pinned vendor leaves pointer and size stale after deinit; flags are
        // the retirement observation. Never borrow a stale vendor pointer.
        if (!clean(ops_.observe())) return quarantine();
        ops_ = {};
        state_ = State::idle;
        return Status::ok;
    }

    [[nodiscard]] bool quarantined() const noexcept { return state_ == State::quarantined; }

private:
    constexpr EspDspTableOwner() noexcept = default;
    [[nodiscard]] static bool clean(EspDspTableState observed) noexcept {
        return !observed.initialized && !observed.vendor_allocated;
    }
    [[nodiscard]] bool owns(EspDspTableState observed) const noexcept {
        return observed.initialized && !observed.vendor_allocated &&
            observed.table == table_.data() && observed.size == static_cast<int>(size);
    }
    [[nodiscard]] bool matches(EspDspTableToken token) const noexcept {
        return token.generation != 0 && token.generation == generation_;
    }
    [[nodiscard]] Status blocked() const noexcept {
        if (state_ == State::quarantined) return Status::driver_fault;
        if (state_ == State::opening || state_ == State::working || state_ == State::closing)
            return Status::busy;
        return Status::conflict;
    }
    [[nodiscard]] Status quarantine() noexcept {
        state_ = State::quarantined;
        return Status::driver_fault;
    }

    alignas(alignment) std::array<std::int16_t, size> table_{};
    EspDspTableOps ops_{};
    std::uint32_t generation_{};
    State state_{State::idle};
};

} // namespace luma::app
