# EV-ESP32-135C — Exact SDK policy argv witness and split host candidate

2026-12-29 · parent `c58c97656f242bb959449073ae957992fd2adf31` / tree `65dac307bc91ebdb7232c452ad1042e583cf345c`. Development and build-only qualification under B01. No device, flash, GPIO, credentials, provisioning, runtime network activity, signing or release.

## Prior host outcome

The EV135B host job [162373108487](https://github.com/decopa-eng/Luma/actions/runs/52486313033/job/162373108487) finished **cancelled** after its 45-minute job limit. Transport reported EV135_ZIP_NOT_PRODUCED; no complete host receipt. GCC and Clang results are **not established** by that job, regardless of partial log output. Existing earlier evidence and EV135BA strict single-flag FAIL are unchanged.

## Exact policy witness candidate

The pinned SDK root CMakeLists.txt blob `c87bc17b38c49b5a2b619856c76098ae641e8ae8` (14,747 B, SHA256 `9e73134690cfad9bc81f145c00e955cd17392eac00d56d9c76af640811149992`) binds the two exact contiguous GNU Xtensa app sequences: size `-Os -freorder-blocks -mno-target-align` versus performance `-O2`. The old strict comparator is retained. A separate explicitly labelled SDK-profile-bundle comparison requires both first-party expanded rows, exact single choice, exact size-only flags count/order, explicit guard marker, own-build-root projection and no other argv drift, plus the six existing controls. The batch reconstructs both projections from bounded actual rows and rechecks the exact SDK policy source. A policy-bundle PASS would **not** be an isolated one-switch PASS.

Full selected argv export requires explicit opt-in on standard GitHub Linux runner, exact ephemeral public checkout/build roots and bounded token/definition/path checks. Owner/local invocation stays strict and hash-only; no environment dump, private owner paths, credentials or unrelated compiler rows are added. Actual policy proof remains pending until new native build receipt is retrieved and verified.

## Host split and checks

The host runner accepts mutually exclusive `--compiler all|gcc|clang` or legacy `--gcc-only`; default behavior preserved, explicit single selected compiler required, other compiler NOT RUN. Scope and selected/required compiler lists recorded; no combined PASS based on one split. New standard public Ubuntu24 matrix runs optimization, host-gcc and host-clang independently (90-minute cap each, no paid runner, credentials or artifact storage); bounded ZIP transport is unchanged. 

Local inert targeted test execution: 20/20 optimization comparison, 16/16 batch receipt, 16/16 host runner tests PASS. Cases cover strict failure preservation, policy source identity, exact ordered/count-sensitive tokens, raw projection integrity, unexpected input controls, export boundary and independent compiler selection. Prior failed raw -O2 command with actual response tokens passes new public token boundary in a local reconstructed diagnostic only; it is not an actual new native observation. Actual fresh native/host runner results NOT RUN at candidate commit. Default -Os, gates, B02/B07/B09, physical/HIL/release state and no promotion remain unchanged.

A wider direct Windows Python script sweep returned 333 passing counted unittest cases and 5 skips across successful scripts, plus successful native-header static script; four direct invocations nonzero: audit-mutants could not run temporary Git submodule status (exit 66), build-boundary and output-audit lack required native tools, core-mutants requires a compiler argv not supplied in this direct sweep. These are not native qualification PASS and the full GCC/Clang suites are still pending. Targeted 52/52 above remains actual.
