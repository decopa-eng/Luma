# Luma native qualification project — NOT a product image

EV-HOST-073 introduces the first explicit native ESP-IDF v1 CMake project. This is WP02 compile/link preparation, not a deployable firmware or a second product tier. The portable qualification core is shared with the host test. It exercises the existing data-only preset codec/catalog, two independent segment effects, final RGB8 conversion and existing power limiter in memory. It does not start RuntimeRoot or any LED, microphone, Wi-Fi, storage, OTA or provisioning driver. Its artificial coefficients, 300-pixel fixture, checksum and 8192-byte candidate main task stack are not target resource or electrical measurements. Do not flash or release this qualification image. Product mode deliberately fails until real adapters and composition are implemented.

## Local host qualification

From the repository root, with CMake, Ninja, Python 3 and a supported GCC or Clang installed:

```sh
cmake -S tests/qualification -B /tmp/luma-host-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake --build /tmp/luma-host-gcc
ctest --test-dir /tmp/luma-host-gcc --output-on-failure
```

Use a different directory and `clang++` for the second compiler. The test uses the exact same `firmware/main/qualification_core.cpp` as the native project, not an SDK shim. The full repository host suite and guard remain separate.

## Local native compile/link only (NOT RUN in EV-HOST-073)

Obtain and verify the full Luma checkout, and activate an independently verified installed ESP-IDF v6.1.1 environment at candidate commit `051e4c4eb20346e043cdd47bc388fde75ff8af63`. The qualification runner checks the SDK Git commit, clean tree and recursive submodule state; it does not install packages or connect to hardware. Toolchain binaries, package hashes, SBOM, resolved flags/config, partition generator, linker/map, ECO7 and image header still require independent evidence under ADR 0003. The Picolibc candidate is not a final release lock. Controlled Newlib/fallback profiles will be separate experiments, not silent fallback.

```sh
python tools/build_qualification.py --target esp32 --output /tmp/luma-native/esp32
python tools/build_qualification.py --target esp32c3 --output /tmp/luma-native/esp32c3
```

Each output must be a new directory named for its target, outside both source trees. CMake requires explicit `LUMA_BUILD_MODE=qualification`, explicit supported target, and target-local sdkconfig. The target overlays request classic min revision 3.0 and C3 min 1.1, and the common defaults reference the canonical candidate partition CSV. Source checks reject unexpected resolved target, revision, C++ dialect, exceptions, RTTI, PSRAM, libc, optimization and partition offset. No native build or header/link verification is inferred from these settings. Do not run `flash`, `erase-flash`, monitor/serial tools, provisioning, eFuse or release actions from this project. Existing owner permission boundaries and product gates are unchanged.

See [ADR 0031](../docs/adr/0031-native-qualification-project.md), [toolchain qualification](../docs/architecture/TOOLCHAIN_QUALIFICATION.md), and [evidence index](../docs/validation/EVIDENCE_INDEX.md).
