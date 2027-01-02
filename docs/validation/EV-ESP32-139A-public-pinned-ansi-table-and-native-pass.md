# EV-ESP32-139A — actual pinned host ANSI table lifecycle and native build evidence

Date 2026-12-29. Exact candidate source `f7a70da9577c314d73a54cef1bce97d604cd81ea`, tree `9f83dc62f37ce6a989d52a5f6dbff699dffded5c`. [Public Ubuntu24 run 52602661683](https://github.com/decopa-eng/Luma/actions/runs/52602661683), both jobs successful. No hardware, vendor native execution, network/audio capture, product activation or release.

## Real isolated vendor C on host

Job 162772292978, Ubuntu x86_64 GCC/G++13.3.0, exact DSP commit a53a0756833c045311ea1d79a2badf495cdfde4c/tree f68540c0dfc7b312e8b750b3e1916b7634e6268a, pinned source and non-system dependency hashes, ASan+UBSan/leak detection, 20 lifecycle steps. All ten fresh processes PASS, **192/192 actual checks** with predeclared exact counters. Normal scenario 102 checks, 21 reentry groups (63 assertions), 2 actual adapter inits, 3 actual transforms and 2 actual deinitializations; duplicate raw vendor init returns success yet retains old caller table, raw zero size returns success without acquiring owner, deinit leaves resident pointer/size stale. Exact repeated output and second generation reserved same permanent address; all rejected operations before callbacks. Host resident owner 1072 B, of which 1024 B fixed table payload; not a native cost or resource budget.

Nine quarantine scenarios passed: foreign caller 9, foreign allocated 9 (actual vendor heap cleaned by isolated fixture), init false-success 9, partial init failure 9, actual foreign drift 12, injected size drift 10, post-transform observation drift 11, injected transform failure 11, incomplete close 10. No speculative owner deinit except the specifically admitted but injected incomplete close; all quarantine paths reject later calls without callbacks. Actual transform occurred in two injected failure cases as designed. Synthetic parser 6/6 tests (including 90 exact counter mismatch subtests) PASS. No new native backend ABI claim: internal vendor allocation flag observed only in host; external single serialized owner domain remains a contract.

Separate, unchanged actual spectral harness on the same source: 8 admitted / 4 rejected vectors, **4096 compared complex bins**, 24 real ANSI calls, maximum component error 1.6796875 LSB against existing 5 LSB threshold; all existing energy, independent bit-reversal, endpoint, repeat and admission checks pass (11 steps). Not full Q15/AE32, not parity through the new owner adapter.

## Actual default native build/parse-only

Job 162772284217: SDK candidate 051e4c4eb20346e043cdd47bc388fde75ff8af63/tree 798452144f9675ca32cd3700eac2f0b961da279a, native-increment **16/16** selected steps; app528/528, boot143/143; unsigned app149472 B, boot25904 B, same size as EV138A (not bit identity). Native guard 92 header hashes, candidate owner exact `05823b04a7669882bbde7eef18c2abfba687fd781db877c017562e946a869bf6` matches independently actual host first-party input SHA-256 (Git blob 92aa9d7287a5be67b42a7e9da5c41583942dcf17). Existing constructed probe entry literal100/type1 and text292/type11 relocs retained. Header parse and structural proof only. Default owner non-activation; not evidence of actual vendor link or native DSP execution.

## Original transport

Unique header/footer, all indexed chunks contiguous, exact size and SHA256, ZIP CRC and complete 39 inner manifest hashes independently checked (DSP5/native34). Source/vendor identities unchanged. Original archives persisted in project Library and logs.

| Profile | Bytes | SHA-256 | Library ID |
|---|---:|---|---|
| DSP ANSI + spectral | 18212 | dcec71a605a4a785ce90f223a4929cc30e8d1b62a9c25276f70191b288cdfadd | libfile_48084e499f048191a23c07a93260a5dd |
| Native | 48890 | c281ea58daada16a843fff68fd208f541dca0431d40ea76310c0f9eb28cf1979 | libfile_455e6a7f037481919004c21e93f92cfa |

Still OPEN: native owner task/locking/all call sites and drain/consent integration, real approved native state observation/ABI, AE32, hardware timing/footprint/board qualification, MQTT native callback/teardown, exact latest full host suite, B02/B07/B09, A20/A27, release. No scope/quality gate changes.
