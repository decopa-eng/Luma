#include "luma/render/preview_samples.hpp"
#include <array>
#include <cstdio>
#include <cstdint>
#include <limits>
#include <span>
#include <type_traits>

using namespace luma::contracts;
using namespace luma::render;

#define CHECK(c,n) do {if (!(c)) {std::fprintf(stderr,"assertion %d\n",n);return n;}} while(false)

static_assert(preview_sample_count == 32);
static_assert(std::is_trivially_copyable_v<PreviewSamples>);
static_assert(noexcept(project_strip_preview({}, 0)));
static_assert(noexcept(preview_sample_index(0, 0)));

constexpr bool singleton_constant() {
    constexpr std::array<FinalRgb8,1> one{{{11,22,33}}};
    const auto actual = project_strip_preview(one, 1);
    if (!actual.ok()) return false;
    for (const auto c : *actual.get()) if (c != one.front()) return false;
    return true;
}
// Runtime tests also cover singleton; do not make the source fault runner
// rely on compile-time rejection of candidate semantic mutations.

constexpr FinalRgb8 pixel(std::uint32_t position) noexcept {
    // Different channels and unique first two channels for positions 0..1023.
    return {static_cast<std::uint8_t>(position),
            static_cast<std::uint8_t>((position >> 8U) ^ 0x6dU),
            static_cast<std::uint8_t>((position * 23U) ^ 0xd3U)};
}

constexpr std::uint32_t oracle(std::uint32_t pixels, std::uint32_t sample) noexcept {
    return static_cast<std::uint32_t>((std::uint64_t{pixels-1U} * sample) / 31U);
}

int main() {
    // Invalid shape vs numeric capacity denial; no failure contains a value.
    const auto empty = project_strip_preview({}, 1);
    CHECK(empty.status() == Status::invalid && empty.get() == nullptr, 1);
    constexpr std::array<FinalRgb8,2> two{{{0,255,1},{255,0,254}}};
    const auto zero_cap = project_strip_preview(two, 0);
    CHECK(zero_cap.status() == Status::invalid && zero_cap.get() == nullptr, 2);
    const auto too_large = project_strip_preview(two, 1);
    CHECK(too_large.status() == Status::resource_limit && too_large.get() == nullptr, 3);
    const auto no_pixels = preview_sample_index(0, 0);
    CHECK(no_pixels.status() == Status::invalid && no_pixels.get() == nullptr, 4);
    const auto out_of_range = preview_sample_index(5, 32);
    const auto wild_index = preview_sample_index(5, std::numeric_limits<std::uint32_t>::max());
    CHECK(out_of_range.status() == Status::invalid && out_of_range.get() == nullptr &&
          wild_index.status() == Status::invalid && wild_index.get() == nullptr, 5);

    // Check the index rule before actual projection; deterministic floor
    // distribution and endpoint invariants with independent 64-bit oracle.
    const auto midpoint = preview_sample_index(12, 17);
    CHECK(midpoint.ok() && *midpoint.get() == oracle(12,17), 6);
    const auto first = preview_sample_index(300, 0);
    const auto last = preview_sample_index(300, 31);
    CHECK(first.ok() && *first.get() == 0 && last.ok() && *last.get() == 299, 7);
    CHECK(singleton_constant(), 8);

    // Reuse one host fixture extent. Actual result is always exactly 32 owned
    // cells, not a retained span or an intermediate full-frame copy.
    std::array<FinalRgb8,1024> actual_pixels{};
    for (std::uint32_t i = 0; i < actual_pixels.size(); ++i) actual_pixels[i] = pixel(i);
    const auto original = actual_pixels;
    unsigned projections = 0;
    unsigned cells = 0;
    for (std::uint32_t size = 1; size <= actual_pixels.size(); ++size) {
        auto span = std::span<const FinalRgb8>(actual_pixels).first(size);
        // Both exact and greater admitted capacity must accept.
        const auto exact = project_strip_preview(span, size);
        const auto surplus = project_strip_preview(span, 1024);
        CHECK(exact.ok() && surplus.ok() && *exact.get() == *surplus.get(), 9);
        CHECK(exact.get()->front() == span.front() && exact.get()->back() == span.back(), 10);
        std::uint32_t previous = 0;
        for (std::uint32_t sample = 0; sample < preview_sample_count; ++sample) {
            const auto index = preview_sample_index(size, sample);
            CHECK(index.ok() && *index.get() == oracle(size,sample) && *index.get() < size &&
                  *index.get() >= previous && (*exact.get())[sample] == span[oracle(size,sample)], 11);
            previous = *index.get();
            ++cells;
        }
        ++projections;
    }
    CHECK(actual_pixels == original, 12);
    auto owned = project_strip_preview(std::span<const FinalRgb8>(actual_pixels).first(300),300);
    CHECK(owned.ok(), 13);
    actual_pixels.fill({0,0,0});
    for (std::uint32_t sample=0; sample<preview_sample_count; ++sample)
        CHECK((*owned.get())[sample] == original[oracle(300,sample)], 14);
    auto moved = std::move(owned);
    CHECK(moved.ok() && owned.get() == nullptr && owned.status() == Status::invalid, 15);
    const auto black = project_strip_preview(actual_pixels,1024);
    CHECK(black.ok(), 16);
    for (const auto c : *black.get()) CHECK(c == FinalRgb8{}, 17);

    // Full-range arithmetic without constructing a fake huge span.
    // Dense counts near UINT32_MAX, and arbitrary nonzero 32-bit counts.
    std::uint32_t state = 0x941fc533U;
    unsigned wide_checks = 0;
    for (std::uint32_t i=0; i<65536U; ++i) {
        state ^= state<<13U; state ^= state>>17U; state ^= state<<5U;
        const auto random_count = state == 0 ? 1U : state;
        const auto near_limit = std::numeric_limits<std::uint32_t>::max() - i;
        for (const auto count : {random_count, near_limit}) {
            for (std::uint32_t sample=0; sample<preview_sample_count; ++sample) {
                const auto index = preview_sample_index(count,sample);
                CHECK(index.ok() && *index.get() == oracle(count,sample), 18);
                ++wide_checks;
            }
        }
    }
    std::printf("preview samples: %u physical-span sizes, %u oracle cells, %u wide index checks, 18 groups PASS\n",
                projections,cells,wide_checks);
}

