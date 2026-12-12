# Luma technology stack and C++20 coding policy

2026-12-13 · Owner-approved technology choice / implementation rules derived for LMA 2.0. [ADR 0002](../adr/0002-cpp20-native-esp-idf.md) · [Decision authority](DECISION_AUTHORITY.md). NOT RUN: actual SDK builds, target performance and product tests.

## 1. Stack and boundaries
| Area | Selected technology |
|---|---|
| First-party firmware/core | Modern C++20 (ISO subset; GNU extensions only where native integration requires them) |
| Framework | Native ESP-IDF, not Arduino |
| Low-level driver interface | Native C APIs; C adapters when justified, C++ RAII wrappers in owning modules |
| Effects / color / state | Optimized portable C++20, bounded integer/LUT paths |
| Audio/DSP | Fixed-point + ESP-DSP; Q15 initial candidate, qualify actual path and scaling |
| Web UI | HTML5, CSS, Vanilla JavaScript; same local asset bundle both |
| Tasks | FreeRTOS, explicit resource/deadline/affinity policies |
| Build | CMake + IDF build system, separate esp32/esp32c3 outputs |
| Host tests | Same portable C++20 core; C for applicable native adapters; JS/Python tools permitted |

Same 15 logical groups/32 dependency edges; no new architecture tier. No required PSRAM, dual core or FPU. No Rust runtime/Cargo dependency or Arduino compatibility layer in product firmware. External integrations/tools may use appropriate languages without changing the firmware choice. C interfaces only across genuine C ABI boundaries; no blanket rewrite of mature IDF drivers.

## 2. Build and reproducibility
ESP-IDF v5.5.6 research anchor (pinned source in V5), not selected final patch or claim latest. Official v5.5.6 docs state default GNU C++23 for both targets. Explicitly apply C++20 to first-party C++ translation units and public consumers, never blanket downgrade vendor/SDK sources. Candidate component CMake pattern (not executed):
```cmake
idf_component_register(SRCS "component.cpp" INCLUDE_DIRS "include")
target_compile_options(${COMPONENT_LIB} PUBLIC
  $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++20>)
```
Use portable ISO C++20 semantics; keep necessary GNU extensions inside adapters. Host CMake requests CXX_STANDARD 20, CXX_STANDARD_REQUIRED ON, CXX_EXTENSIONS OFF for portable code; confirm effective standard rather than relying on minimum-feature flags. Candidate sdkconfig defaults for both firmware targets:
```text
# CONFIG_COMPILER_CXX_EXCEPTIONS is not set
# CONFIG_COMPILER_CXX_RTTI is not set
```
Verify generated sdkconfig, actual compiler flags (including ordering and no later override), __cplusplus and link/map, including dependent first-party TUs. Test exact compiler/library support on Xtensa and RISC-V, C3 rev1.1/ECO7 per A30. Do not use C++23 std::expected, or language/library features outside the qualified C++20 subset. Lock exact SDK, compiler versions, component dependencies, hashes/licenses/SBOM, asset generator and build inputs after qualification. Separate build dirs, reproducible manifests and signed artifact size gate; compare -Os baseline with selective measured optimization, no unmeasured fast-math/LTO claim.

## 3. Safe ownership and errors
RAII is required for owned resources, not automatic permission to release in-flight DMA. Owners move-only where meaningful, explicit copy deletion; borrowed std::span/std::string_view never outlive backing owner/lease, not stored or passed async without lifetime proof. std::array and fixed-capacity pools/queues preferred; no per-frame malloc/new/free, vector growth, string construction or allocation by indirect helper. Bounded initialization/control allocation only with checked size/alignment/capability, budget reservation and recoverable failure. Do not assume std::unique_ptr implies DMA capability or std::span performs bounds checks. Avoid std::shared_ptr in firmware unless approved measurable use; no implicit reference-count ownership cycles. Explicitly validate indices, lengths, signed/unsigned conversions, integer overflow, narrowing and shift ranges. No raw struct dumps as wire/flash schema; explicit serialization, units/endianness and version.

Use typed Result/Status (small C++20 project type, [[nodiscard]] where suitable), explicit error propagation, no exceptions/RTTI, no unchecked throwing standard-library paths: disabled exceptions can turn allocation/at()/optional.value() failures into abort. Do not replace failures with unchecked indexing. Use checked factories for fallible construction; noexcept destructor for cleanup only when safe, explicit stop/close/quiesce with bounded ACK/status before releasing asynchronous resource; on timeout quarantine and escalate rather than free. No longjmp through C++ objects. No global dynamic-init order dependency; composition root establishes lifetimes. Rust-inspired ownership discipline is not a borrow checker and does not eliminate UAF/data races; host ASan/UBSan, static analysis, fuzzing and actual device checks required.

## 4. Native ABI and real time
Use extern "C" for app_main and C-callable callbacks as required; C-compatible headers guard __cplusplus, opaque handles plus explicit lengths and ownership; no STL types or exceptions cross ABI, C APIs use native status translated at port. Do not expose SDK types in pure domain contracts. FreeRTOS tasks/queues/notifications under owning adapters, no blocking per-frame or ISR; use only safely supported atomic widths and proven synchronization, volatile is not synchronization. No unqualified std::thread/jthread wrappers, unbounded recursion, heavy iostream, runtime plugin, regex or uncontrolled template instantiation in firmware. Virtual calls may be bounded at noncritical port boundaries; never in ISR/cache-off paths requiring IRAM safety, verify transitive code/data placement and map. No per-module tasks or redundant buffers. Preserve existing maintenance barrier, protection/OFF, privacy, DMA fences and backpressure.

## 5. DSP qualification
Fixed-point math plus ESP-DSP is the selected direction, with 24k/N512/H256 initial common workload per V5. Pin the library version and inspect actual dispatch/implementation for each target (ANSI/optimized as supported); no assumed Xtensa/S3 acceleration on C3. Confirm fixed-point scaling/window, bit reversal, saturation/rounding, signed 24-bit decode, band normalization and validity against portable float/DFT oracle; actual target backend and CPU/heap/flash/audio gaps under concurrent Wi-Fi/HA/render are mandatory. Optional optimized alternate backend only if contract equivalence and both gates hold; if ESP-DSP cannot qualify, document evidence and seek ADR for replacement rather than silently change. Host model is not library certification.

## 6. Required checks before acceptance
- C01: both target builds + host C++20 core; effective language flags and C ABI link.
- C02: no exceptions/RTTI in first-party target code and resolved configuration; negative compile fixtures for forbidden features, no C++23-only APIs.
- C03: resource failure, move/borrow lifetimes, stale views, overflow and invalid input; host sanitizers/fuzz.
- C04: no hot-path allocation or blocking, transitive ISR/cache-off checks, quiescence/cancel/timeout tests.
- C05: actual ESP-DSP fixed-point oracle parity, worst-case CPU/latency/heap under mixed load, both targets.
- C06: signed artifact map/size, dependency hashes/SBOM, separate revision/target checks and common behavior/golden/UI parity.

C01–C06 are subordinate check labels under A05/A25/A26/A28/A30, not new top-level acceptance IDs. All NOT RUN; no actual source or workflow implemented here.

## References checked 2026-12-13
- [ESP-IDF v5.5.6 ESP32 C++ support](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-guides/cplusplus.html) and [ESP32-C3 C++ support](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32c3/api-guides/cplusplus.html): default language, component flags, C linkage, exception/RTTI defaults and cache-off/iostream limitations.
- [ESP-IDF compiler Kconfig](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-reference/kconfig-reference.html): disabled exceptions behavior and RTTI.
- [ESP-DSP API](https://docs.espressif.com/projects/esp-dsp/en/latest/esp32/esp-dsp-apis.html) and [benchmarks](https://docs.espressif.com/projects/esp-dsp/en/latest/esp32/esp-dsp-benchmarks.html): fixed-point functions and implementation differences; moving documentation, not version lock or C3 performance evidence.
