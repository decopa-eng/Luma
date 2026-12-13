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
// Stable internal IDs; serialization/migration is a separate contract.
// Version 1: primary color comes from LightPatch::color, Gradient adds an
// endpoint color. Solid requires canonical zero endpoint. Animated effects
// require an explicit cycle/keyframe period and canonical seed.
enum class EffectId : std::uint8_t { solid=1, gradient=2, pulse=3, noise=4 };
inline constexpr std::uint16_t min_effect_period_ms=100, max_effect_period_ms=60000;
inline constexpr std::uint32_t max_effect_seed=2147483647U;
struct EffectSelection {
    EffectId id{EffectId::solid};
    std::uint8_t schema{1};
    Rgb8 end_color{};
    std::uint16_t period_ms{};
    std::uint32_t seed{};
    constexpr bool operator==(const EffectSelection&) const noexcept = default;
};
[[nodiscard]] constexpr Status validate_effect(EffectSelection e) noexcept {
    if (e.schema!=1 || (e.id!=EffectId::solid && e.id!=EffectId::gradient && e.id!=EffectId::pulse && e.id!=EffectId::noise)) return Status::unsupported;
    if (e.id==EffectId::solid && e.end_color!=Rgb8{}) return Status::invalid;
    const bool animated=e.id==EffectId::pulse || e.id==EffectId::noise;
    if (animated ? (e.period_ms<min_effect_period_ms || e.period_ms>max_effect_period_ms) : e.period_ms!=0) return Status::invalid;
    if (e.id==EffectId::noise ? e.seed>max_effect_seed : e.seed!=0) return Status::invalid;
    return Status::ok;
}
enum class PowerIntent : std::uint8_t { off, on };
struct LightPatch {
    std::optional<PowerIntent> power;
    std::optional<std::uint8_t> brightness;
    std::optional<Rgb8> color;
    std::optional<EffectSelection> effect{};
};

// Adapters must check integer ranges BEFORE narrowing and reject unsupported
// fields. This is a bounded internal subset, not the complete command schema.
[[nodiscard]] constexpr Status validate_light_patch(const LightPatch& patch) noexcept {
    if (!patch.power && !patch.brightness && !patch.color && !patch.effect) return Status::invalid;
    if (patch.power && *patch.power != PowerIntent::off && *patch.power != PowerIntent::on)
        return Status::invalid;
    return patch.effect?validate_effect(*patch.effect):Status::ok;
}

} // namespace luma::contracts
