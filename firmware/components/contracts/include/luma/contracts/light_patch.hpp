#pragma once

#include "luma/contracts/result.hpp"
#include <cstdint>
#include <optional>

namespace luma::contracts {

// User input code values, not linear-light rendering values or wire structs.
struct Rgb8 {
    std::uint8_t r, g, b;
    constexpr bool operator==(const Rgb8&) const noexcept = default;
};
enum class PowerIntent : std::uint8_t { off, on };
struct LightPatch {
    std::optional<PowerIntent> power;
    std::optional<std::uint8_t> brightness;
    std::optional<Rgb8> color;
};

// Adapters must check integer ranges BEFORE narrowing and reject unsupported
// fields. This is a bounded internal subset, not the complete command schema.
[[nodiscard]] constexpr Status validate_light_patch(const LightPatch& patch) noexcept {
    if (!patch.power && !patch.brightness && !patch.color) return Status::invalid;
    if (patch.power && *patch.power != PowerIntent::off && *patch.power != PowerIntent::on)
        return Status::invalid;
    return Status::ok;
}

} // namespace luma::contracts
