# EV-HOST-173B — actual dual isolated preview mailbox qualification PASS

Exact input `266dd60740bf12374a34574e0bf83c29803e0caa`, tree `6eec1d2431131361d40f4a80a9b10d954959c9d7`, [public run 53222892216](https://github.com/decopa-eng/Luma/actions/runs/53222892216), actual GCC 13.3.0 / Clang 18.1.3 independent ASan/UBSan strict C++20, both source unchanged, all five steps each PASS. Verify exact local eight source SHA-256 independently per receipt, whole ZIP size/hash/CRC and all six inner hashes each. Original EV173 failed compiled-mutation jobs preserved without reinterpretation; EV173A changes only witness selection/trace, not candidate algorithm or expected exits.

| Synthetic owner-only evidence | GCC | Clang |
|---|---:|---:|
| Offered frames | 100000 | 100000 |
| Accepted records | 8334 | 8334 |
| Rate-limited | 91666 | 91666 |
| Reads | 5791 | 5791 |
| Assertion groups | 40/40 | 40/40 |
| Exact independently compiled mutations, shadow dependency proven | 10/10 | 10/10 |

Mutants expected exits 4,3,17,9,23,25,27,29,20,31, including exact shadow header present and original header absent; compiler output verifies test rejections. Supplemental local corrected MSVC x64 same groups and 10/10 explicit include witnesses. Original archives:
- [Luma-EV173A-CI-Gcc-Result-53222892216.zip](raw-public-runner-evidence/Luma-EV173A-CI-Gcc-Result-53222892216.zip) 2767 B, SHA-256 `22fe05b505bddebc0ae72d2f900c246dfd0d1373809ce3f4f742ed916cb5e5e4`, blob `4ef172cbb47df8a3b409db7b002c1cb52fec6830`, job 164817561431
- [Luma-EV173A-CI-Clang-Result-53222892216.zip](raw-public-runner-evidence/Luma-EV173A-CI-Clang-Result-53222892216.zip) 2682 B, SHA-256 `1a1de17084904398c9d9f758fe6ebff8ac789e5554c78447ed9e493ddd9d62ed`, blob `1c01c4b70d205d79ec3787ef1679371818a83e9f`, job 164817561710
Qualification-only, no product implementation promotion. No actual native/driver-completion/authority/transport/physical, no wall-clock rate or resource measurement. No A15/board/release gate closure and no flash. Full EV171C independent dual suite remains separately pending; native16/16 already verified.
