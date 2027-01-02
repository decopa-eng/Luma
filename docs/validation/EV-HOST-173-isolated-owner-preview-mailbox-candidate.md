# EV-HOST-173 — isolated bounded owner preview mailbox candidate

2027-01-02. Parent `a0cd3dad2dcc4e934d86c1bb5eaa410e851f2f7f`, tree `318cb5c965861e987bd8bdaecb2489d5af759455`. WP09.07 optional bounded digital preview, existing 32-sample pure projector EV171A; A15/live transport not qualified. Qualification-only files, no production header inventory/CMake, source owner, network, authorization or device changes.

One owner, one externally correlated subscriber epoch/generation and one fixed owned latest sample record; strictly new matching frame token epoch/slot/sequence, no replay even after drop, no catch-up or reset on subscriber churn, 200000 us minimum spacing, invalidate clears pending, explicit freshness selection, sticky backward-clock fault, no callbacks, I/O, heap or retained pixel span. 200 ms spacing is a synthetic model of a <=5 Hz sampling constraint, not observed publication rate; per-owner slot, max-age, one-way clock failure and generation policy are candidate design choices. Frame and subscriber tokens are correlation, not actual authority. Caller must verify completion, live OFF/admission and subscriber authority; no threaded synchronization, actual timer, scheduling, transport, delivery rate, backpressure, resource/timing, auth or native evidence. No actual output or preview disclosure.

Actual local MSVC x64 19.44.35229 C++20 /O2 /W4 /WX /permissive- /EHs-c- /GR- with five exact Git blob dependencies: 100000 synthetic offers at 16667 us, 8334 accepted, 91666 rate-limited, 5791 reads, 40 assertion groups PASS. Ten independently compiled semantic mutants exact exits 4/3/17/9/23/25/27/29/20/31 PASS; YAML and Python AST PASS. No negative compiled failures treated as success. Independent GCC/Clang ASan/UBSan selected qualification requested; actual pending. SHA256 of exact local source bytes:
- `qualification/preview-mailbox/luma/render/preview_mailbox.hpp`: `7fcd556da2aea8a230413eeceb365eb80f938de3cb6417666cd94b835d74e654`
- `qualification/preview-mailbox/test_preview_mailbox.cpp`: `159efd358c6f5f69fff81d624d9382e3d570da47396ea8f0d9a4027f9c666e35`
- `qualification/preview-mailbox/test_mutants.py`: `da2b949818257281ee9c9a9d374884a506998ae774f476fd350fb61b60e94f4e`
- `.github/workflows/ev173-preview-mailbox.yml`: `42888c177c1ca3366bece5ab47d04e4c105724b5cf8bc9255804412722bb1317`
Pinned dependencies:
- `firmware/components/render/include/luma/render/preview_samples.hpp`: `86c36c35ef18d8a17a40fca2e54971c59a5666a5`
- `firmware/components/contracts/include/luma/contracts/tx_lease.hpp`: `73b903fe2123da11c364241018ff8722a29b6291`
- `firmware/components/contracts/include/luma/contracts/checked_arithmetic.hpp`: `154e2b78384bab56958b0353d93b00b7ab5b94aa`
- `firmware/components/contracts/include/luma/contracts/result.hpp`: `9f49cf39b339c8a5619c70e9ab16ff29b3680f09`
- `firmware/components/contracts/include/luma/contracts/final_rgb8.hpp`: `75fc5be62f945a590491de3ccc10d5e47aa3722a`

Next integration is separately gated: current OutputCoordinator dispatch mutates final codes after admission/attenuation/power recheck, then submits; completion records whether counted, but OutputOwner must also verify native completion, finish driver ownership, and health. Any future integration must correlate a counted non-blackout completion and valid live admission, retain only bounded owned samples before buffer reuse, invalidate synchronously on OFF/fault/subscriber loss, keep UI/transport downstream separate, and prove not blocking render/control. No span exported to another task, no actual coordination changes made. Full EV171C regression remains a separate gate. No A15/physical/product/release promotion.
