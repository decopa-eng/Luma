# EV-HOST-158A — actual pinned ANSI direct/owned/explicit workspace bridge parity PASS

Exact source `6e673139be1d12d1518d4f290dcfeac84bc7ce51`, tree `4c1619662e438a47902376a666ea71a2dc54673c`. Standard public runner [52845685052](https://github.com/decopa-eng/Luma/actions/runs/52845685052) job 163590279622 success. Actual GCC/G++13.3.0 Linux x86_64 host, pinned ESP-DSP commit `a53a0756833c045311ea1d79a2badf495cdfde4c` tree `f68540c0dfc7b312e8b750b3e1916b7634e6268a` same as EV141A. Three actual 11-step vendor compilation/execution profiles with unchanged verified inputs; ASan/UBSan/leak detection, no stderr in successful research harness. Previous direct/owned parity retained, actual bridge common numerical data exactly equal (not claiming identical raw buffer canary coverage).

| Mode | Admitted | Rejected | Bins compared | Vendor transform calls |
|---|---:|---:|---:|---:|
| Direct |8|4|4096|24|
| Portable table owner |8|4|4096|24|
| Explicit typed workspace bridge |8|4|4096|24|

14/14 legacy and 6/6 bridge parser/comparison tests PASS. Max observed component error1.6796875 LSB versus unchanged5 LSB gate. All energy/metadata/digests exact: bass6aaaddefe43fd287, dc28c31cf8df2ec325, impulse1dfad70eb391fe4e, mid571cadc651689045, nyquista11a96968aa52e57, off_binab8ac6b86335ca95, trebleb17778b13c1444b2, zero28c31cf8df2ec325. Bridge one init/retirement, generation1, 52 observations, 36 attempts and 36 idle scratch checks; stale token refused, typed/workspace object canaries true, separate raw-scalar and embedded-table canaries explicitly false. Measured host owner1072 B, bridge2064 B align16, payload2048 B, typed workspace2048 B, qualification stream2632 B. No product type/default or resource admission, gate envelope ±8192 retained, no native AE32, actual mic, physical performance or consent integration.

Original [runner archive](raw-public-runner-evidence/Luma-EV158-CI-DSP-Bridge-Result-52845685052.zip) 37265 B SHA-256 `1f12d93fac66c6578476cc122b28dff578f9444b76f3f0a4aab9322ddc66529d`, Git blob `91b6e4a846ec6d6c7d8a4e4e6c854af5d7bd127d`; exact CRC and 12 inner manifest hashes verified. Actual direct SHA `2f4d8d17755758648c39d0ff8379587a94d2e21c1f61b8ca6472d6a4c7dc69cb`, owned `02a9e3f775b08b04af4ff6bed66a6dc585e303d968d5477856e83ec305bce2ff`, bridge `df97ccef449a94fc75e8cb7f11f6b097b8160b7bcab828107fc1b0759c7abfd4` matched comparison receipt. No SDK promotion, native task/ABI or product acceptance.
