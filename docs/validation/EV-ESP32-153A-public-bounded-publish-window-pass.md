# EV-ESP32-153A — bounded direct PUBLISH window overlay

Exact candidate commit `96b6bd54283dd51a4e7c707872e6568beba00ee0`, tree `086fef76af40f68f5e2997d8e9c1afa51ac25e8c`. Public standard runner [52719233488](https://github.com/decopa-eng/Luma/actions/runs/52719233488); both jobs completed success. Actual receipt scopes: DIRECT_HELPERS_ONLY, native receive mitigation NOT QUALIFIED, native callback/SDK/network/broker/device NOT RUN.

| Profile | Total | Valid controls | Rejected oracle | Observed sanitizer diagnostics |
|---|---:|---:|---:|---:|
| GCC ASan/UBSan | 44/44 | 24/24 | 20/20 | 0 |
| Clang ASan/UBSan | 44/44 | 24/24 | 20/20 | 0 |

Both receipts report identical selected pinned vendor and source, source_unchanged true, exact isolated candidate TU 21636 B SHA-256 `43364e4459a0fcc021be3aa1e442b9006d02a015f74181193c43be537a45152d`, original pinned base blob `582fc92d80b1229b910851b728cbcf2ec72345c3`, replacement fixed header unchanged from EV150A, publish-window SHA-256 `32089f25235f1bbdda050623038d892839bd74ac275bd047ee8dc2634fde04e7` and publish-ID SHA-256 `b10a7f21c90cc5e4221a0dfb4f3e163dca728ae500d5ce560242308e6e5d43ef`. Exact 44 cases passed in each receipt; no actual caller integration or non-PUBLISH ID branches qualified. EV147A unmodified upstream FAIL and EV150A prior positive overlay retained.

Exact archive bytes and ZIP CRC verified, 204 outer and 198 parser-inner hash entries (102+102 and 99+99). Local execution environment disconnected; original public runner logs-only ZIPs preserved verbatim in Git rather than claiming Library upload.

| Original archive | Job | Bytes | SHA-256 | Git blob |
|---|---:|---:|---|---|
| [Host-Clang](raw-public-runner-evidence/Luma-EV153-CI-Host-Clang-Result-52719233488.zip) | 163160513907 | 33167 | `9591eb8508807483190f78c9370f34c6708e6c3889da072cc921cd38f5f7eaaa` | `7abb136585337a8eb2c182ae06eb19c73b925197` |
| [Host-GCC](raw-public-runner-evidence/Luma-EV153-CI-Host-GCC-Result-52719233488.zip) | 163160514575 | 33040 | `c5fa72bd52b58f6b04fe1613740367e5488362ecdd3d460e5cc5524133ad932c` | `6a62847f8b943ac3b24c0fd5168de63bc833a7a7` |

No license/SDK dependency change, product promotion, actual native receive or HIL/flash authorization. Actual caller extents and bounded fragmented receive integration remain OPEN; B02/B07/B09 and R17/R30/R35 unchanged.
