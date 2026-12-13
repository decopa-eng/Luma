#pragma once

#include "luma/resources/reservation_ledger.hpp"

namespace luma::app {

struct AudioCaptureToken {
    std::uint64_t runtime_epoch{}, capture_epoch{};
    constexpr bool operator==(const AudioCaptureToken&) const noexcept = default;
};

// Internal value only; never a wire credential or evidence of local identity.
struct AudioStartGrant {
    AudioCaptureToken token;
    resources::ReservationHandle lease;
    std::uint64_t consent_generation{}, expires_us{};
};

} // namespace luma::app
