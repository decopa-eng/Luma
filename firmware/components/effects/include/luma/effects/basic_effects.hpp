#pragma once

#include "luma/effects/registry.hpp"
#include "luma/domain/palette.hpp"
#include "luma/domain/strip_mapping.hpp"
#include <variant>

namespace luma::effects {

// Candidate internal IDs, not public/persisted IDs. Typed color/palette input
// is separate from the integer schema; full metadata/schema integration pending.
enum class BasicKind : std::uint8_t { solid, gradient };
struct BasicDefinition { Descriptor descriptor; BasicKind kind; };
inline constexpr std::array basic_definitions{
    BasicDefinition{{"candidate-solid","label-solid",1,1,1,0,0,{}},BasicKind::solid},
    BasicDefinition{{"candidate-gradient","label-gradient",1,1,1,0,0,{}},BasicKind::gradient}};
inline constexpr auto basic_catalog = [] {
    std::array<Descriptor,basic_definitions.size()> result{};
    for (std::size_t i=0;i<result.size();++i) result[i]=basic_definitions[i].descriptor;
    return result;
}();
using BasicRegistry = Registry<basic_catalog>;
using BasicInput = std::variant<domain::LinearRgb16,domain::Palette>;

// Owned prepared inputs, single caller task. Output is a segment-local linear
// buffer of exactly physical_count pixels, admitted by the caller beforehand.
// No final brightness, calibration, power clamp or TX permission implied.
class PreparedBasicEffect final {
public:
    [[nodiscard]] static constexpr auto prepare(std::string_view id,std::uint32_t schema,
        domain::StripMapping mapping,const BasicInput& input) noexcept;
    [[nodiscard]] constexpr contracts::Status render(std::span<domain::LinearRgb16> out) const noexcept {
        return render_each(out.size(),[&](std::size_t i,domain::LinearRgb16 pixel) noexcept {out[i]=pixel;});
    }
    // Synchronous sink, one linear pixel at a time; no second pixel buffer.
    template<class Sink>
    [[nodiscard]] constexpr contracts::Status render_each(std::size_t size,Sink&& sink) const noexcept {
        using contracts::Status;
        static_assert(noexcept(sink(std::size_t{},domain::LinearRgb16{})));
        if (size!=mapping_.physical_count()) return Status::invalid;
        if (const auto* color=std::get_if<domain::LinearRgb16>(&input_)) {
            for (std::size_t i=0;i<size;++i) sink(i,*color);
            return Status::ok;
        }
        const auto* palette=std::get_if<domain::Palette>(&input_);
        if (!palette) return Status::invalid;
        const auto count=mapping_.logical_count();
        for (std::uint32_t i=0;i<mapping_.physical_count();++i) {
            const auto index=mapping_.logical_at(mapping_.physical_start()+i);
            const auto position=count==1 ? std::uint16_t{0} : static_cast<std::uint16_t>(
                (std::uint64_t{*index.get()}*65535U+(count-1U)/2U)/(count-1U));
            sink(i,palette->sample(position));
        }
        return Status::ok;
    }
private:
    constexpr PreparedBasicEffect(domain::StripMapping mapping,const BasicInput& input) noexcept
        : mapping_(mapping),input_(input) {}
    domain::StripMapping mapping_;
    BasicInput input_;
};
constexpr auto PreparedBasicEffect::prepare(std::string_view id,std::uint32_t schema,
        domain::StripMapping mapping,const BasicInput& input) noexcept {
    using contracts::Status;
    using R=contracts::Result<PreparedBasicEffect>;
    const auto* descriptor=BasicRegistry::find(id);
    if (!descriptor || schema!=descriptor->schema) return R::failure(Status::unsupported);
    const auto kind=basic_definitions[static_cast<std::size_t>(descriptor-basic_catalog.data())].kind;
    if (mapping.physical_count()<descriptor->min_pixels ||
        (kind==BasicKind::solid && !std::holds_alternative<domain::LinearRgb16>(input)) ||
        (kind==BasicKind::gradient && !std::holds_alternative<domain::Palette>(input)))
        return R::failure(Status::invalid);
    return R::success(PreparedBasicEffect(mapping,input));
}

} // namespace luma::effects
