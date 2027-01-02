# EV-ESP32-135CB — Both independent complete host compiler suites PASS

2026-12-29 · run [52538356773](https://github.com/decopa-eng/Luma/actions/runs/52538356773) exact EV135C source `e5b5fd5138e86c46d904c3944246742011642894` tree `849ed8643a9b84c4599ad4dae11dabe6910ca480`, 574 tracked files. This harvest occurred after EV136/137 source commits; results are for EV135C only, not a claim of complete latest-HEAD host coverage. Prior EV135B combined-job timeout/cancelled and strict single-switch FAIL preserved. Standard free public Ubuntu24 runner, no artifact storage or paid runner.

| Suite/group | GCC 13.3.0 | Clang 18.1.3 |
|---|---:|---:|
| Unit normal | 104/104 | 104/104 |
| Unit guard | 2/2 | 2/2 |
| Unit mutation | 86/86 | 86/86 |
| Qualification normal | 17/17 | 17/17 |
| Qualification mutation | 2/2 | 2/2 |
| Total | 211/211 | 211/211 |

Independent actual jobs [162549379051](https://github.com/decopa-eng/Luma/actions/runs/52538356773/job/162549379051) GCC and [162549379684](https://github.com/decopa-eng/Luma/actions/runs/52538356773/job/162549379684) Clang concluded success. GCC receipt reports GCC PASS/Clang NOT RUN; Clang receipt GCC NOT RUN/Clang PASS; explicit selection/required list and identity retained. Combined evidence: both independent compiler runs passed on same exact source/tree; **422/422 CTest outcomes**, no skipped/failed registry entries. Actual registry and selected lists independently compared, 192 unit +19 qualification unique names, identical sets across GCC/Clang; exact selected XML testcases independently inspected, no failure/error/skipped elements. All 88 unit and 2 qualification compile database rows per compiler contain ASan+UBSan flags; mutation subprocess compile options distinct, no claim all mutation binaries were sanitizer-instrumented. Both exact checkout and copied tracked source unchanged. All selected groups/build/configure/registry PASS.

GCC unit build100.664 s, normal16.343, guard42.457, mutation800.080; qualification build3.474, normal1.320, mutation14.252 s. Clang unit build64.303, normal6.087, guard42.271, mutation641.039; qualification build1.919, normal1.017, mutation12.091 s. Build/test wall times only on shared runners, not target performance.

| Archive | ZIP bytes | SHA256 | Manifest |
|---|---:|---|---|
| GCC result | 59170 | `73d71d5c43d7a1e3dbcef825bd930d3a3dd1fc945c0d9113ee48f9b70d439b75` | 23/23 + CRC |
| Clang result | 59269 | `2c1b440d1eabd5282807512d8198c82cc7a1b15d5ae588b5238e33eee9922264` | 23/23 + CRC |

Original numbered log envelopes independently decoded, archive sizes/SHA256, ZIP entry CRC and all 46 inner manifest hashes verified. GCC receipt29989 B SHA256 `3dc3eb51b0f6be13262cb9b84369c7e61f3cbbef3206b881dae8fc565046bf1a`; Clang receipt30117 B `bf0cde83a8936f9863687c44d1a0c7cea401e0b3113548bdfc7cd39ad3233c09`. Together with EV135CA exact SDK-policy-bundle PASS, all three jobs of run52538356773 passed. Full CTest pass is host-only at EV135C; no board, physical, HIL, target runtime, signed/padded size, release, or new profile/product promotion. B02/B07/B09 still open as applicable. Subsequent EV136/137 source scopes separately qualified.
