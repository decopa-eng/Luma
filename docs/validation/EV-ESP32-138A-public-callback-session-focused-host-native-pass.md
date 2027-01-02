# EV-ESP32-138A — actual public-runner bounded callback-session evidence

Date: 2026-12-29. Source commit `4d712adb2b900db83e76af661f8bb7aa5fe9a6d2`, tree `eb569285a42898ca7feb073f7f11d8bbfea7afb4`. Standard public Ubuntu 24.04 runner, push [run 52600439836](https://github.com/decopa-eng/Luma/actions/runs/52600439836), three successful jobs. No board interaction, secrets, SDK MQTT client, network/broker testing or release. This is focused host and inert native-build evidence, not A20, HIL or product qualification.

## Actual selected host

GCC 13.3.0 job 162764648037; Clang 18.1.3 job 162764647722. Each receipt and exact CTest JUnit registry has **9/9 PASS**, 0 failed/disabled/skipped. Both compile databases contain 90/90 rows with address/undefined sanitizer flags (configuration inventory, not 90 compiled translation units); selected real source uses C++20, -Os, no exceptions/RTTI, conversion/sign conversion warnings as errors, ASan+UBSan and no sanitizer recovery; leak detection requested. All steps passed and source remained unchanged. Each actually executes 136 inert callback-session checks, six scripted PUB/three SUB bootstrap operations, host sizes bridge<16>=72 B and bridge<3>=48 B. Each independently rejects ten compiled source mutants at checks 9,12,11,19,61,32,14,80,102,100; no new SDK behavior is inferred. Other seven selected adjacent CTest cases passed. Full host suite at this exact source NOT RUN (EV135CB earlier full source proof retained).

## Actual native (non-executing)

Job 162764648169, exact candidate SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63/tree 798452144f9675ca32cd3700eac2f0b961da279a. All **16/16 native-increment required steps PASS**, including previously locally unavailable header fixture, dependency/direct edge/symbol guards. Source and SDK unchanged. Real app 528/528 and bootloader 143/143 build steps; unsigned qualification app 149472 B, bootloader 25904 B (same sizes as EV137A; NOT a bit-identical or memory/runtime comparison). Parse-only app-private header inventory includes MQTT callback session; 91 header hashes, new header SHA-256 `3a22ad4b5f78635ffb8b25dcf0dc6c3b0ccf58ec97628c2ace1cf1f72716c567`. Native symbol receipt retains old entry probe and constructed entry relocation offsets 100/type1 literal, 292/type11 text; no callback-session execution or vendor MQTT binding claimed. Secure signed size, full bootloader validation and target run not established.

## Original evidence integrity

Transport header/footer matched, all indexed chunks contiguous, exact ZIP length and SHA-256 independently verified, CRC all entries verified and complete inner manifest checked (GCC 7, Clang 7, native 34 hashes; 48 total). Original ZIPs retained in the project Library and job logs:

| Profile | Bytes | SHA-256 | Library ID |
|---|---:|---|---|
| GCC | 8946 | ac6fbdeab19be7f0a7215966046a004617caf9a9d652005be53e8d3679a00208 | libfile_a979f8263df081918efa7e43797d1cfe |
| Clang | 8858 | 81fab8c30bf04c9787b90530f9f86cac494f565f11f78a49968e09f5ed8c7a17 | libfile_56e39a1c5a7081918a1d32b6fdace0d7 |
| Native | 48791 | c995afc180f112384b090a03e8d764b50a2fe4d38345fe59179d58ad7251d0de | libfile_7330812c6ed4819188e237b25f8afb85 |

## Remaining

Independent real native callback registration identity and readable extents, owner task serialization, submission matching, bounded unregister/drain/quarantine, transport teardown/security and broker/HIL qualification still required. ESP-DSP global table lifecycle remains open. B02/B07/B09 remain OPEN; no flash/promotion/merge/release permission follows. No latest full host, product or physical evidence.
