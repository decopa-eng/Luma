# EV-ESP32-141A — actual direct vs gate-owned pinned ANSI exact spectral parity

Date 2026-12-29. Exact source `1cebb7b39224fb2cabe233c32038c92b60d41786`, tree `dc4038d025edc67327bdfc83cdc86f4d1408e767`. [Standard public Ubuntu24 run 52605695306](https://github.com/decopa-eng/Luma/actions/runs/52605695306), job 162782722759 PASS. Actual GNU Linux x86_64 pinned ESP-DSP commit a53a0756833c045311ea1d79a2badf495cdfde4c/tree f68540c0dfc7b312e8b750b3e1916b7634e6268a, direct and gate-owned builds each 11 steps, actual ASan/UBSan/leak detection, exact same source/vendor/host/header identities. No native SDK/AE32 execution, no audio/device/network runtime or product activation.

## Results

- Synthetic parser/comparator fixtures **14/14 PASS**, including mode, exact owner counts, within-tolerance numerical drift, digest and identity rejects.
- Real direct and gate-owned **8 admitted / 4 rejected**, each 24 actual ANSI calls, 4096 complex bins, max 1.6796875 LSB versus 5 LSB existing gate; all previously declared energy, repeat, endpoint, bit reversal and preprocessing checks PASS.
- Full parsed direct numerical result equals gate-owned after removing ONLY explicit owner-lifecycle metadata; **all eight vector output digests, all numerical and energy fields identical**. Independently compare original verified EV139A direct `spectral-parity.json` and new direct receipt: entire harness_result exactly equal. This preserves prior original results without assuming unmeasured binary equivalence.
- Actual owner mode one initialization and one retirement, generation1, 52 observations, stale token rejected without another vendor call, host resident1072 B, workspace canaries true; embedded owner table separate canary explicitly false. Actual coefficient alignment/identity/immutability and guarded synchronous workspace verified per transform, no retained workspace. No claim that host resident size is target resource admission or that native task/ABI is solved.

Comparison actual admitted output digest map: bass 6aaaddefe43fd287, dc 28c31cf8df2ec325, impulse 1dfad70eb391fe4e, mid 571cadc651689045, nyquist a11a96968aa52e57, off_bin ab8ac6b86335ca95, treble b17778b13c1444b2, zero 28c31cf8df2ec325.

## Original archive

`Luma-EV141-CI-DSP-Result-52605695306.zip` 23118 B, SHA-256 `e2941ee047f9c14007a275087b99f8416c29e57ccdef6b81ae1d16eafcb469e0`, Library `libfile_3aeba40c7c4881918b652ab00d2fb8de`. Verified unique contiguous numbered transport, exact length/SHA, ZIP CRC and 7 complete inner manifest hashes. Independently comparison receipt hashes match actual direct SHA-256 `b8aa81fe8fa163d529500ca87734ff51bf6d4fcff9a6a4c6ecf69b66fe345c9c` and owned `df734411a18fab9ee218d3e229d8a8ea5a618f3f476184e29bf30f73fe7ef33a`. No output binary distributed.

This increment modified only qualification files, not firmware. EV140A actual native and selected host still exact for its source, full EV140 split jobs not yet harvested. Native vendor state observation/approved ABI/AE32 link and execution, task/all-call ownership/drain/consent integration, actual timing/stack/heap/per-board qualification, B02/B07/B09/A20/A27/HIL/release remain OPEN. No permission to activate or flash.
