// Synthetic host-only marshaling / lifecycle fixture. No actual DSP, PCM,
// ESP32 or product runtime. Fault cases run in independent processes because
// EspDspTableOwner quarantine is deliberately permanent.
#include "../esp-dsp/owner_workspace_bridge.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>

namespace {
using luma::app::EspDspTableOwner;
using luma::app::EspDspTableOps;
using luma::app::EspDspTableState;
using luma::app::EspDspTableToken;
using luma::audio_dsp::FftWorkspace;
using luma::contracts::Status;
using Bridge = luma::qualification::OwnerWorkspaceBridge512;
using Owner = EspDspTableOwner;

static_assert(!std::is_default_constructible_v<Bridge>);
static_assert(!std::is_copy_constructible_v<Bridge>);
static_assert(!std::is_move_constructible_v<Bridge>);
static_assert(std::is_nothrow_constructible_v<Bridge, EspDspTableToken>);

unsigned checks{}, observations{}, initializes{}, transforms{}, retires{};
EspDspTableState observed{};
FftWorkspace expected{};
Bridge* reenter_bridge{};
enum class Fault { none, vendor_failure, post_observation };
Fault fault = Fault::none;

void check(bool condition, const char* what) noexcept {
    ++checks;
    if (!condition) {
        std::fprintf(stderr, "owner workspace bridge failed: %s\n", what);
        std::exit(1);
    }
}

bool equal(const FftWorkspace& a, const FftWorkspace& b) noexcept {
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].re != b[i].re || a[i].im != b[i].im) return false;
    }
    return true;
}

FftWorkspace input() noexcept {
    FftWorkspace result{};
    for (std::size_t i = 0; i < result.size(); ++i) {
        const auto value = static_cast<std::int32_t>(i) * 31 - 7900;
        result[i] = {static_cast<std::int16_t>(value), 0};
    }
    result.front().re = -Owner::component_limit;
    result.back().re = Owner::component_limit;
    return result;
}

// Deterministic field pattern, not an FFT numerical result.
FftWorkspace mock_result(const FftWorkspace& in) noexcept {
    FftWorkspace result{};
    for (std::size_t i = 0; i < in.size(); ++i) {
        result[i] = {
            static_cast<std::int16_t>(2 * static_cast<int>(in[i].re)),
            static_cast<std::int16_t>(3 * static_cast<int>(i) - 768)};
    }
    return result;
}

EspDspTableState observe() noexcept {
    ++observations;
    return observed;
}

bool initialize(std::int16_t* table, int size) noexcept {
    ++initializes;
    check(!observed.initialized && !observed.vendor_allocated, "clean before init");
    check(table != nullptr && reinterpret_cast<std::uintptr_t>(table) % Owner::alignment == 0,
          "aligned owner table");
    check(size == static_cast<int>(Owner::size), "owner table extent");
    observed = {table, size, true, false};
    return true;
}

bool transform(std::int16_t* data, int size, std::int16_t* table) noexcept {
    ++transforms;
    check(observed.initialized && !observed.vendor_allocated && observed.table == table,
          "exact owned table");
    check(data != nullptr && data != table &&
          reinterpret_cast<std::uintptr_t>(data) % Owner::alignment == 0,
          "separate aligned scalar workspace");
    check(size == static_cast<int>(Owner::size), "vendor extent");
    const auto verify_input = [data]() noexcept {
        for (std::size_t i = 0; i < Owner::size; ++i) {
            check(data[2 * i] == expected[i].re && data[2 * i + 1] == expected[i].im,
                  "exact re/im scalar ordering");
        }
    };
    verify_input();
    if (reenter_bridge != nullptr) {
        FftWorkspace nested = input();
        nested[11].re = 13;
        const auto old = nested;
        check(reenter_bridge->transform(nested) == Status::busy, "same bridge reentry denied");
        check(equal(nested, old), "reentrant canonical input unchanged");
        check(!reenter_bridge->scratch_clear(), "active scratch is not idle");
        verify_input(); // outer scalar buffer still intact
    }
    if (fault == Fault::vendor_failure) {
        data[0] = 222;
        data[Owner::data_elements - 1] = -333;
        return false; // partial mutation on failure
    }
    const auto result = mock_result(expected);
    for (std::size_t i = 0; i < Owner::size; ++i) {
        data[2 * i] = result[i].re;
        data[2 * i + 1] = result[i].im;
    }
    if (fault == Fault::post_observation) {
        --observed.size; // owner must deny commit despite successful callback
    }
    return true;
}

void deinitialize() noexcept {
    ++retires;
    observed.initialized = false; // pinned-style stale pointer and extent
}

constexpr EspDspTableOps ops{observe, initialize, transform, deinitialize};

void reject(Bridge& bridge, FftWorkspace data, Status wanted) noexcept {
    const auto old = data;
    const auto before = transforms;
    const auto before_observe = observations;
    check(bridge.transform(data) == wanted, "exact rejection status");
    check(equal(data, old), "rejected canonical input unchanged");
    check(transforms == before && observations == before_observe, "no vendor operation on rejection");
    check(bridge.scratch_clear(), "idle scratch cleared after rejection");
}

void admit(Bridge& bridge, FftWorkspace& data, bool reentry = false) noexcept {
    expected = data;
    const auto wanted = mock_result(data);
    const auto before = transforms;
    if (reentry) reenter_bridge = &bridge;
    check(bridge.transform(data) == Status::ok, "admitted transform");
    reenter_bridge = nullptr;
    check(equal(data, wanted), "exact output component handoff");
    check(transforms == before + 1, "single callback per admission");
    check(bridge.scratch_clear(), "idle scratch cleared after success");
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const bool post = std::strcmp(argv[1], "post-observation") == 0;
    if (!post && std::strcmp(argv[1], "vendor-failure") != 0) return 2;
    auto& owner = Owner::instance();

    Bridge zero(EspDspTableToken{});
    reject(zero, input(), Status::conflict);
    const auto first = owner.open(ops);
    check(first.ok() && first.get()->generation == 1, "first token");
    Bridge bridge(*first.get());
    check(bridge.scratch_clear(), "initial scratch cleared");
    reject(zero, input(), Status::conflict);

    FftWorkspace bad = input();
    bad[7].im = -1;
    reject(bridge, bad, Status::invalid);
    for (const auto value : {-8193, 8193}) {
        bad = input();
        bad[31].re = static_cast<std::int16_t>(value);
        reject(bridge, bad, Status::resource_limit);
    }

    // A typed input need not itself satisfy the vendor's 16-byte constraint.
    // The gate's required flat alignment is independently checked in callback.
    struct alignas(Owner::alignment) NaturallyAlignedInput {
        std::int16_t marker = 123;
        FftWorkspace workspace{};
        std::array<std::int16_t, 7> trailing{234, 234, 234, 234, 234, 234, 234};
    };
    NaturallyAlignedInput natural;
    check(reinterpret_cast<std::uintptr_t>(natural.workspace.data()) % Owner::alignment != 0,
          "typed input itself is not vendor-aligned");
    natural.workspace = input();
    admit(bridge, natural.workspace, true);
    check(natural.marker == 123, "prefix preserved on marshal");
    for (const auto value : natural.trailing) check(value == 234, "suffix preserved on marshal");
    natural.workspace = input();
    natural.workspace[42].re = -456;
    admit(bridge, natural.workspace);

    // Independently preserve the existing gate ABI rejection. No product
    // method accepts a raw flat span via the typed bridge.
    alignas(Owner::alignment) std::array<std::int16_t, Owner::data_elements + 1> flat{};
    const auto before = transforms;
    const auto before_observe = observations;
    check(owner.transform(*first.get(), {flat.data() + 1, Owner::data_elements}) == Status::invalid,
          "gate rejects misaligned scalar input");
    check(transforms == before && observations == before_observe, "misaligned gate input never reaches vendor");

    check(owner.retire(*first.get()) == Status::ok && retires == 1, "retire first token");
    reject(bridge, input(), Status::conflict);
    const auto second = owner.open(ops);
    check(second.ok() && second.get()->generation == 2 && initializes == 2, "second generation");
    Bridge fresh(*second.get());
    reject(bridge, input(), Status::conflict);
    auto data = input();
    admit(fresh, data);

    fault = post ? Fault::post_observation : Fault::vendor_failure;
    data = input();
    expected = data;
    const auto old = data;
    const auto before_fault = transforms;
    check(fresh.transform(data) == Status::driver_fault, "fault propagated");
    check(equal(data, old), "canonical input unchanged after vendor mutation");
    check(transforms == before_fault + 1 && owner.quarantined(), "permanent quarantine");
    check(fresh.scratch_clear(), "idle scratch cleared after fault");
    reject(fresh, data, Status::driver_fault);
    reject(bridge, data, Status::driver_fault);
    const auto before_retire = retires;
    check(owner.retire(*second.get()) == Status::driver_fault && retires == before_retire,
          "no speculative retire after fault");

    std::printf("PASS synthetic owner workspace bridge; scenario=%s checks=%u transforms=%u "
                "observations=%u inits=%u retires=%u workspace=%zu bridge=%zu alignment=%zu payload=%zu owner=%zu\n",
                argv[1], checks, transforms, observations, initializes, retires,
                sizeof(FftWorkspace), sizeof(Bridge), alignof(Bridge), Bridge::payload_bytes, sizeof(Owner));
    return 0;
}
