# EV-ESP32-164 — isolated caller-owned DSP workspace placement candidate

Date: 2026-12-31. Parent: `9c9f7bd51550393eeb79cf5948fd8e86f5f27aa9` (tree `e05ac6ad2da8561496a8687f3cff3f41c5971800`).

## Scope and reason

EV-ESP32-161A measured compiler-static owner and typed-bridge probe frames of 2160 and 4240 bytes. Investigate storage placement rather than claim a stack or RAM budget. Preserve the existing three separate isolated native profiles; add a fourth explicit resident-bridge profile. This uses the existing typed bridge and existing product owner unchanged. The caller storage is a distinct qualification-only, zero-initialized object; the runtime witness is retained by address only and is not called by app_main. No production source, identity, version, configuration, resource gate, policy or hardware action changes.

The std::byte aligned placement buffer has scoped explicit construction/destruction; canonical values and ended-lifetime byte storage are cleared before release on every acquired path. The busy guard denies nested access before owner observation; this is serialized same-task storage, not concurrent synchronization, secure erase or global admission. The existing owner fault/retirement semantics remain authoritative. No speculative vendor retirement after a failed transform.

## Author-local evidence

- 22 Python parser/static qualification fixtures PASS.
- Six independent synthetic C++20/MSVC scenarios PASS: success, open-observation, initialization failure, transform failure, post-transform observation failure, retire failure. Host fixture measured storage 4128 B, bridge 2064 B, canonical 2048 B, owner 1072 B. Mock data, not vendor DSP execution.
- Workflow YAML parsed. Runner requests strict GCC and Clang sanitizer scenarios and four fresh isolated actual ESP32 builds with existing pinned SDK/DSP, using public standard ubuntu-24.04 only.
- Prediction using historical ESP32 type extents: 2064 + 2048 + 1 busy + 15 padding = 4128 B caller storage; plus 1056 B owner = 5184 B distinct objects. Not established native results, not simultaneous peak, and not additive with the old alternative's stack workspace.

## Requested acceptance evidence

Preserve exact source/SDK/DSP identities, selected-mode symbol/section/size/map and non-overlap of caller and owner, address retention witness, mode-selected compiler .su records, distinct output directories, image size and static dependencies. Compare actual resident profile to the old stack profile. The static section/relocation and compiler records do not prove an instruction/call chain, actual task high-water, final RAM admission or backend execution. The paired modes are alternatives.

Local author test results are separate from the pending public runner results. Target and independent GCC/Clang results: **NOT RUN** at this checkpoint. Physical hardware, actual AE32/vendor execution in this candidate, task/stack high-water, performance, microphone consent, product acceptance, flashing, release, integration, and product gate changes: **NOT RUN / not authorized**.

## Author handoff SHA-256

- `.github/workflows/ev164-esp-dsp-caller-storage.yml`: `cc992c677a3c88e9bb64a31e11fb31ec8dfd6fea11a32da9af087f6a2720b09f`
- `qualification/esp-dsp/caller_workspace_storage.hpp`: `e2a97d128825db39d24f01c70a0e2ca11297d443c68dbb304e51db599f4761cf`
- `qualification/esp-dsp/main/CMakeLists.txt`: `ba0c8bf1e6d0baabb0bba0c050de9f5eb1728bf67c65bfe0be32d3f9d238a349`
- `qualification/esp-dsp/main/dsp_owner_link_qualification.cpp`: `8b5739c917cba3df4d83ede9cda1424d96a36b255d630f86827dd81e9e605522`
- `qualification/esp-dsp/main/dsp_qualification.cpp`: `9a89db8ccbd4d963722c77c398767d3c949871dc15f5fddf512665a41b4c7b64`
- `qualification/esp-dsp-host/caller_workspace_storage_test.cpp`: `91ed16f5981b426517d608d38820f45c908625daa1ea74158a9ac801e209a5d0`
- `tools/qualify_esp_dsp.py`: `d1cfcc88559e40453a0a2341e198ff70b9be620d6d7c020abec5dcf378dbdf43`
- `tests/qualification/test_esp_dsp_qualification.py`: `cd23fb4a974e08629076b8f509edcbe09910f5509243c3b6f7b4d9231214d63f`
