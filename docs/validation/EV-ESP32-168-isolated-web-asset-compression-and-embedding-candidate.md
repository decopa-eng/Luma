# EV-ESP32-168 — isolated web asset compression and embedding candidate

Date 2027-01-01. Parent `a8654055910eccb25cf7ab5d337c1213964fb170`; tree `e8cfc294f6f7fcc7d370b14a1d563be68f76ec56`. WP09.16 and A11 size goals (initial 48 KiB, total 96 KiB including recovery 12 KiB) are unchanged. The five exact existing EV163A mock Git blobs are not a delivered product or recovery bundle. No product registration, server, network, asset change, GPIO, flash, release or physical action.

## Actual local host checks

Recovered seven unfinished source files from prior delegated workspace; root completed the test and runner. Python 3.14.7, zlib compile/runtime 1.3.1.zlib-ng. Exact five pinned Git blobs, 23,387 raw B; two independent generations each 8,088 gzip B, seven generated files byte-equal, bounded raw DEFLATE and independent gzip roundtrips for each member. Canonical fixed gzip header MTIME=0/XFL2/OS255, ordered versioned bundle digest `ecb6d0ed33bcfb41ebdedec143097fae80de9bbfbcb09baa1cf6019cf52fc5c5`. Prior EV163A compression observation 8087 B is not overwritten; encoder/runtime variation is possible, no cross-zlib equality claim. Local gzip tests: 11 PASS, 1 skipped (Windows symlink creation unavailable). Separate target-placement parser fixture tests 7/7 PASS with four exact existing SDK-independent tool blob dependencies. YAML and embedded Python AST PASS.

[Original local generator receipt](artifacts/EV-ESP32-168-local-gzip-receipt.json) 2972 B SHA-256 `1b574294da950b1983f7ea27b0c59a75b359f46399774a31a4412bb656c31c4a`.

## Requested independent public evidence

Two isolated otherwise identical ESP32 qualification builds using pinned SDK and compiler, baseline vs exact generated five byte arrays. Separate target directories, effective C++20/-Os/no exceptions/RTTI, same resolved config/partition binary and compiler hashes. Embedded witness only retains addresses in app_main; never called on hardware. Verify exact linked symbol extents/nonoverlap/alignment, input map owner and read-only flash ELF section, file-backed read-only load and exact corresponding ESP image bytes, address-section relocations, unsigned image and rodata delta. All target, independent compiler/link and Linux fixture evidence **NOT RUN** at this candidate checkpoint. No instruction-level or runtime attestation, actual A11 same-bundle/network on both boards, recovery, signed/padded size, resource admission, server/physical/product/release. Explicit public standard free runner, bounded receipt/log ZIP, no paid storage.

Recovered source SHA-256:
- `qualification/web-ui-asset-witness/CMakeLists.txt`: `de58fb710b7dfb607beb053babb0405e6ead5ae1f39aa9c1f12ecfc0f7866f81`
- `qualification/web-ui-asset-witness/main/asset_witness.cpp`: `4698bebc06f980855707fe075d5681d9f570f9f910c859237a2af0196da7a839`
- `qualification/web-ui-asset-witness/main/CMakeLists.txt`: `71de0790325b369998124bad11004ef7a4e720c6a373264308cafc919d13d393`
- `qualification/web-ui-asset-witness/prepare_assets.py`: `e94c17bfc137ac0e4e0b7960726dfaedbd425c8e0e777fb12b01aed4dbbb2234`
- `qualification/web-ui-asset-witness/run_target_assets.py`: `eb0cc562c3a2b77c48a666199462a1e0e56c484e3334db33907870a5168aebc7`
- `qualification/web-ui-asset-witness/sdkconfig.defaults`: `ce81e400decae5f57ce7f1c85075ba54f6eb2c7dc2327e6fe6a9e94442e20c29`
- `qualification/web-ui-asset-witness/test_prepare_assets.py`: `496b4b67b1b4f3c78cb1c3c9291552d856bc0ccb6672f332eea7052458110666`
