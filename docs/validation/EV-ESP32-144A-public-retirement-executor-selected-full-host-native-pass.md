# EV-ESP32-144A — actual one-ticket retirement executor, selected/full host and default native PASS
2026-12-30 evidence harvest (runner timestamps 2026-12-29 UTC). Exact candidate `5af6b2c88d1db604f2d6f5d5b7e7b5a9bc96fa69`, tree `9d51f25bc2f3493f5e012b6172f9c50f903c0901`. Actual free standard public [run 52610670477](https://github.com/decopa-eng/Luma/actions/runs/52610670477), all five jobs completed success.

GCC13.3 job162799766781 and Clang18.1.3 job162799767327 each 15/15 selected CTest; 93/93 compile DB rows configured ASan+UBSan; actual 133 inert executor assertions including exact dispatch, invalid bindings, reentry, all three native status failures and blocked injected operation with owner close; 9/9 compiled mutants independently rejected, executor56 B host. Adjacent mailbox 5426 checks each, 128 actual host three-step sessions/256 close-claim races each, 12/12 compiled mutants. Both sanitized race runs observed 256 claim wins/0 close wins; separate mutant baselines GCC201/55 and Clang254/2; deterministic close-before-claim preserved. No actual SDK API or native task.

Independent complete host jobs GCC162799767444 and Clang162799767380 both PASS on exact EV144 (not later qualification file revisions). Actual JUnit and receipt:
| Group | GCC | Clang |
|---|---:|---:|
| Unit normal | 110/110 | 110/110 |
| Unit guards | 2/2 | 2/2 |
| Unit mutation drivers | 90/90 | 90/90 |
| Qualification normal | 17/17 | 17/17 |
| Qualification mutation drivers | 2/2 | 2/2 |
| Total | 221/221 | 221/221 |

442/442 actual CTest outcomes, no fail/skip/disabled, both identical unique group/test registries (canonical sorted tuple list SHA256 `cce10ef7645fa75c1104775376fc523cc3b79d7d485900cc7b957226c66fa874`), 93 unit + 2 qualification sanitizer-configured DB rows per compiler. Count is test-driver outcomes, not the count of all individual mutants. EV144 extends EV140B 434/434.

Native job162799767592 required steps16/16 PASS, host step NOT RUN in that profile. Default unsigned app149472 B, boot25904 B, esp32 rev300–399, exact native header inventory95 including executor SHA256 `49d3488f5d15f668f861492c53d2bff83f3de8289c7b1e983a5cd74cdbdf5013`. No target executor invocation, worker task or SDK runtime claimed by parse-only scope.

Verified original log envelope order/size/outer SHA256, ZIP CRC and exact membership/all internal manifest hashes: 7+7+23+23+34=94 for five archives.
| ZIP | Bytes | SHA-256 | Library |
|---|---:|---|---|
| Luma-EV144-CI-Probe-GCC-Result-52610670477.zip | 11765 | `340d4fd600df3d480bf86eed50b4ca6e3473931559acb83f5338bb20dc6c16ee` | `libfile_65ae90e552808191aedfc4c708385fdb` |
| Luma-EV144-CI-Probe-Clang-Result-52610670477.zip | 11677 | `d81de0199ada60eacfb32e34b6ddbcc9772a9f0f8b1d6f1bb65674ab9a24dcf9` | `libfile_47999bb242d48191b55187d764b50dea` |
| Luma-EV144-CI-Full-Host-Clang-Result-52610670477.zip | 61991 | `a606a7a8e2ce5cbd327612dbe668c7d0a7a0fd6052d58a135f532222ad7250ec` | `libfile_715273dbd2a481918cc915080a14e74f` |
| Luma-EV144-CI-Full-Host-GCC-Result-52610670477.zip | 61951 | `0ec7fdb90f7b986576a01c610339f136e0dccfdd4feb42e593fe70afccc4b7a0` | `libfile_a6bc3dcaea788191a260007a55eff4c8` |
| Luma-EV144-CI-Native-Result-52610670477.zip | 49127 | `533b8257432e3fabf175ea3f02fe86d781ea17b70adde3edacb60df15b17817e` | `libfile_3ac9973121e8819194ec8582fcd3f86a` |

No TSan, physical, product, network, HIL, flash or release. Native actual operation binding and independent producer/task-detach/resource proof remain open, B02/B07/B09 OPEN.
