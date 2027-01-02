# EV-HOST-174 — bounded typed diagnostics qualification candidate

2027-01-02. Parent `c31889453ae7d1ac53f0cf3f34f9f5975997b99c`, tree `39c4f3037b15b6b5fc6185f995e58aaa3bff32e1`; independent agent implementation from `266dd60740bf12374a34574e0bf83c29803e0caa`. Three actual dependency Git blob identities independently rechecked unchanged at parent. WP11.04/.05 F14 A13: bounded diagnostic values with truthful validity, no secret/PCM export. Real FramePacer logical counts are distinct from optical/driver completion, FPS/jitter/CPU/heap/stack/DMA/physical telemetry. Existing production APIs, source, guards and contracts unchanged.

Qualification-only one-owner, one-source-lifetime synchronous candidate. Fixed enum-only latest event ring, capacity 1..64 template candidate, monotonic omitted count and explicit saturation; canonical snapshot values contain no timestamps/epochs/device IDs, string/payload/PCM or borrowed view. Only four external fault reason enums accepted (no general log input). Typed never-observed, fresh, unavailable, stale, inconsistent, source-fault, clock-fault, invalid-configuration; nonfresh counters canonical zero are NOT observation of zero. Coherent u64 logical opportunities = completed+missed+pending via checked subtraction; no wrap, backward counter rejection, trusted synchronous same-pacer observation, explicit caller max-age, sticky source/clock faults and no assumed recovery. Candidate capacity, max-age, fault persistence and typed nonstable enum schema are choices, not normative wire policy. No logging/export/IO, authentication, source lifecycle proof, synchronization, actual privacy audit or measured target cost.

Agent actual supplemental MSVC x64 test: 2048 counter coherence cases, all 256 reason codes with only 4 external permitted, 100000 independent ring/deque events, 100000 real FramePacer logical opportunities and 200000 typed snapshots, 40 groups PASS. DiagnosticOwner<8>104 B, Snapshot<8>64 B measured sizeof on x64 MSVC only, not ESP32 size. Actual independently compiled 14/14 semantic mutants each with exact shadow dependency and exits 3/11/7/7/10/12/13/13/14/15/18/21/24/25 PASS; no compiler rejection counted. Parent rechecked source hashes and YAML/Python AST. Independent GCC/Clang ASan/UBSan requested, actual pending.

Source SHA256:
- `qualification/diagnostics/diagnostic_snapshot.hpp`: `48ed9c6dca6a03103c778cd97164018bebc7d7305dfe9f01ce62ffd6798e2d05`
- `qualification/diagnostics/test_diagnostic_snapshot.cpp`: `4a4a9a8d355eef6dd0df152ac6ee1059cfa65674a91dcdc07ca754d8933b1ad1`
- `qualification/diagnostics/test_mutants.py`: `755ec07a1a0e41eedff2270f8a07271528b97b25350a91426fa232af868461ae`
- `.github/workflows/ev174-diagnostics.yml`: `a05c9ed19c335add717fe6b2f4cd647b38e55dbd231ec02acd2ac4df0a12bbc4`
Pinned dependencies (Git blobs):
- `firmware/components/render/include/luma/render/frame_pacer.hpp`: `031664c2159d430290e9837158f9b34c0db20644`
- `firmware/components/contracts/include/luma/contracts/result.hpp`: `9f49cf39b339c8a5619c70e9ab16ff29b3680f09`
- `firmware/components/contracts/include/luma/contracts/checked_arithmetic.hpp`: `154e2b78384bab56958b0353d93b00b7ab5b94aa`

No production adoption, diagnostic export serialization redaction verification, actual device measurements, resource budget, HIL/A13/product/release closure. No physical, network, flash or secret exposure.
