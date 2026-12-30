#pragma once

#include "esp_dsp_table_owner.hpp"
#include "luma/audio_dsp/reference_fft.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace luma::qualification {

// Isolated research adapter, not a product backend. One explicit token from
// a previously opened gate; this object never opens, retires or promotes the
// vendor resource. Caller must serialize the bridge, its workspace and the
// owner on the same task; a busy guard only rejects synchronous re-entry.
// Neither the token nor this adapter proves native execution or consent.
class OwnerWorkspaceBridge512 final {
    using Owner = app::EspDspTableOwner;
    using Status = contracts::Status;
    static_assert(Owner::size == audio_dsp::window_size);
    static_assert(Owner::data_elements == 2 * audio_dsp::window_size);

public:
    static constexpr std::size_t payload_bytes =
        Owner::data_elements * sizeof(std::int16_t);

    explicit OwnerWorkspaceBridge512(app::EspDspTableToken token) noexcept
        : token_(token) {}
    OwnerWorkspaceBridge512(const OwnerWorkspaceBridge512&) = delete;
    OwnerWorkspaceBridge512& operator=(const OwnerWorkspaceBridge512&) = delete;
    OwnerWorkspaceBridge512(OwnerWorkspaceBridge512&&) = delete;
    OwnerWorkspaceBridge512& operator=(OwnerWorkspaceBridge512&&) = delete;

    // No layout or aliasing assumption about ComplexQ15: only actual scalar
    // elements are passed to the gate. The canonical workspace is unchanged
    // on any rejection/fault, even if the vendor has modified its own input.
    [[nodiscard]] Status transform(audio_dsp::FftWorkspace& canonical) noexcept {
        if (busy_) return Status::busy; // do not wipe an outer call's scratch
        busy_ = true;
        for (std::size_t i = 0; i < Owner::size; ++i) {
            scalar_[2 * i] = canonical[i].re;
            scalar_[2 * i + 1] = canonical[i].im;
        }
        const auto status = Owner::instance().transform(token_, scalar_);
        if (status == Status::ok) {
            for (std::size_t i = 0; i < Owner::size; ++i) {
                canonical[i] = {scalar_[2 * i], scalar_[2 * i + 1]};
            }
        }
        // Ordinary C++ object wipe, not a physical memory-erasure claim.
        scalar_.fill(0);
        busy_ = false;
        return status;
    }

    // Qualification-only invariant observation; no raw samples or pointer
    // escape. Subject to the same serialized lifetime contract.
    [[nodiscard]] bool scratch_clear() const noexcept {
        if (busy_) return false;
        for (const auto value : scalar_) if (value != 0) return false;
        return true;
    }

private:
    alignas(Owner::alignment) std::array<std::int16_t, Owner::data_elements> scalar_{};
    const app::EspDspTableToken token_;
    bool busy_{};
};
static_assert(alignof(OwnerWorkspaceBridge512) >= app::EspDspTableOwner::alignment);
static_assert(OwnerWorkspaceBridge512::payload_bytes == 2048);

} // namespace luma::qualification
