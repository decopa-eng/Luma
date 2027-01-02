# EV-ESP32-140B — independently completed full host suite (late harvest)
2026-12-29. Tested exact EV140 commit `c685cf6e5b1bd4abf7442ebcd68f0cc61d1e110f`, tree `a8fcbe36fba21f35311c6c5f13c05e4a87388c20`; public standard [run 52604408401](https://github.com/decopa-eng/Luma/actions/runs/52604408401). Separate full jobs GCC 162778319162 and Clang 162778319052 both completed successfully. Not a claim about later source increments.

| Group | GCC 13.3.0 | Clang 18.1.3 |
|---|---:|---:|
| Unit normal | 108/108 | 108/108 |
| Unit guards | 2/2 | 2/2 |
| Unit mutation test drivers | 88/88 | 88/88 |
| Qualification normal | 17/17 | 17/17 |
| Qualification mutation test drivers | 2/2 | 2/2 |
| Total | 217/217 | 217/217 |

Actual original independently reconstructed job archive bytes; strict envelope sequence, size, outer SHA-256, ZIP CRC and exact full manifest membership/inner hash verification (23 files per archive), JUnit no failures/skips/disabled, identical unique 217-case groups across compilers, host receipt exact EV140 source. All 91 unit + 2 qualification compile database rows per compiler carry ASan+UBSan configuration. 434/434 observed CTest results, not a count of individual compiled mutants. No SDK native execution, security, product, HIL or flash admission.

| Original ZIP | Bytes | SHA-256 | Library |
|---|---:|---|---|
| Luma-EV140-CI-Full-Host-GCC-Result-52604408401.zip | 60855 | `fa7eb2c21f09f20d8ab7dbf7f4e37ecb157a39946ec513d51880f9410117b393` | `libfile_12d3373105488191ae5639fe3295574c` |
| Luma-EV140-CI-Full-Host-Clang-Result-52604408401.zip | 60965 | `00d7cd52bc42703fdc807ca86385c366e6cdf82c124f94e204f8fdc9886ba9c0` | `libfile_9711d2a856648191875fdee70e1913bc` |

Preserve EV140A focused/native evidence independently. B02/B07/B09 and later complete host check remain open.
