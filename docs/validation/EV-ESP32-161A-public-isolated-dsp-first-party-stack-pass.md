# EV-ESP32-161A — actual isolated Xtensa first-party stack qualification PASS

Exact source `bc7b948c6bdef999552f7cd64722b1de3cb5f561`, tree `1b607f5185d156732db9739a94f8404e7575d19a`; [public runner 52903464489](https://github.com/decopa-eng/Luma/actions/runs/52903464489) job 163783548623 succeeded. Actual local-to-runner 18/18 static fixture groups, three independent pinned ESP32 baseline/owner/typed bridge compile+link reports PASS. Exact receipt source identity, original 7/7 manifest hashes, ZIP CRC and envelope, each raw compiler .su text SHA-256 plus cross-report output SHA-256 and record counts verified.

| Profile | app_main static frame B | Selected probe static frame B | Separate isolated unsigned image B |
|---|---:|---:|---:|
| Vendor baseline | 64 | N/A | 116704 |
| Owner | 64 | 2160 | 117472 |
| Typed bridge | 80 | 4240 | 117776 |

Actual first-party owner/probe TU records7 each, all static and no unbounded records; observe48 B, three callback functions32 B each, blocked32 B, retire64 B, selected probe2160/4240 B. Main TU1 static record each. Probe never called; all first-party compiler-declared function frames are local, NOT combined or measured peak stack, vendor call graph/interrupt stack, FreeRTOS task high-water or task admission. Difference of probe frame2080 B includes actual resident local typed bridge and canonical data placement in hypothetical witness; no variation of product task configuration, no total RAM savings claim. The isolated unsigned image sizes are unchanged relative to EV159A. Actual DSP backend execution, consent, scheduling, physical microphone, measurements, product/HIL/release NOT RUN, no flash authority. Next ready decision: review explicit independently admitted caller-owned scratch, preserving lifetime/wipe/token safety and accounting for static resident memory vs transient stack, not a presumed improvement.

Original [runner archive](raw-public-runner-evidence/Luma-EV161-CI-DSP-Static-Stack-Result-52903464489.zip) 59968 B SHA-256 `edf2f87d853fbace1f69d2baf847fe5587c4af16c83ab8f4ef16941a4e30c810`, Git blob `60237f0721b82d62b4f5a1372c338c8abf5b14be`.
