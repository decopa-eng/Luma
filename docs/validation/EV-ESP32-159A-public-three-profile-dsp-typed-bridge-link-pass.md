# EV-ESP32-159A — actual three-profile isolated DSP link PASS

Exact source `071b353067694326051bbe192e2bf4705c40db2e`, tree `94c63e22c11618d43281c6f90d87df3ece1a97b0`, [public runner 52847180739](https://github.com/decopa-eng/Luma/actions/runs/52847180739), success. Actual 16/16 static synthetic parser/inspection test groups, then actual ESP32 C++20/AE32 optimized pinned SDK and DSP baseline, owner-only and explicit typed-bridge compile/link reports each PASS. Exact source checkout, three reports and 7/7 ZIP manifest hashes verified. Source and target qualification-only, no product default change.

| Isolated unsigned image | Bytes |
|---|---:|
| Baseline vendor address-only link | 116704 |
| Owner-only probe link | 117472 |
| Typed bridge probe link | 117776 |

All three image chip0/min revision300/max399; unsigned headroom bridge 1441980 B; no signed/padded gate claim. Seven selected linked symbol owners in all profiles. Typed bridge probe object function595 B, eight vendor undefined-symbol relocation entries, linked owner record/storage and separate exact bridge layout record. Three entry literal relocations only to owner layout, bridge probe address, bridge layout; no call to the probe. Selected dependency closure205 entries. Actual bridge undefined symbols exactly eight vendor function/global names and memset. Actual target layout: owner1056 B/align16, table payload1024 B; bridge2064 B/align16, flat payload2048 B; canonical workspace2048 B/align2, component4 B; explicit token4 B, pointer4 B; sum of resident owner+bridge+workspace extents5168 B, **not** measured stack, call-chain peak, admitted heap or task resource use. This is separate from host ANSI numeric parity EV158A; actual AE32 execution, vendor runtime global allocation/state/numeric scaling, native owner task admission, timing, physical consent/mic, runtime product/HIL/release NOT RUN. No flash authority.

Original [Luma-EV159-CI-DSP-Typed-Bridge-Link-Result-52847180739.zip](raw-public-runner-evidence/Luma-EV159-CI-DSP-Typed-Bridge-Link-Result-52847180739.zip) 57962 B, SHA-256 `9f1f72b19a56f0aec5ead557c3be24ee6020a81f0be49b27abcdc5516f6dfc8b`, Git blob `839941599928149ca422f2135af7d5e5e90db34e`, job 163595410096. Exact envelope, ZIP CRC and all manifest file bytes verified.
