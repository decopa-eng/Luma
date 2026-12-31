# EV-ESP32-164A — actual isolated caller-owned DSP workspace placement PASS

Date 2026-12-31. Actual standard public ubuntu-24.04 [run 52979666374](https://github.com/decopa-eng/Luma/actions/runs/52979666374), job 164035450370, success. Exact source `effc9f8bea3338a8a5092d42f004ac07f4a05235`, tree `c3589365050927dc4729f9a91993ab70b8a06ded`. SDK commit `051e4c4eb20346e043cdd47bc388fde75ff8af63` tree `798452144f9675ca32cd3700eac2f0b961da279a`; DSP commit `a53a0756833c045311ea1d79a2badf495cdfde4c` tree `f68540c0dfc7b312e8b750b3e1916b7634e6268a`. Xtensa ESP32 GNU 15.2.0.

## Independent actual results

22/22 static Python qualification fixtures PASS. GCC 13.3 and Clang 18.1.3 strict ASan/UBSan host mock each six independent scenarios PASS (success, open-observation, initialize failure, transform failure, post-observation, retire failure). Check counts each compiler 6378/6392/6401/8473/8480/8501 = 44,625; 185 nested denials each. Compiler runs are separate, not independent product acceptance gates. Actual host extents storage 4128 (align16), bridge2064, canonical2048, owner1072 B.

| Actual independent isolated target profile | Unsigned image B | Unsigned headroom B | app_main static B | selected probe static B |
|---|---:|---:|---:|---:|
| base | 116704 | 1443052 | 64 | n/a |
| owner | 117472 | 1442284 | 64 | 2160 |
| stack typed bridge | 117776 | 1441980 | 80 | 4240 |
| caller-owned resident bridge | 118208 | 1441548 | 80 | 64 |

Resident `CallerWorkspaceStorage512::run` additionally 128 B static; owner TU has eight reported static per-function records instead of seven. These are compiler-reported per-function records, not measured runtime or summable call-chain peak. Actual compiled 4128 B, 16-aligned resident input BSS and linked .dram0.bss mapping; 2064 B bridge at offset0, canonical2048 at2064, busy1 at4112, 15 tail padding. Actual owner1056 B separately mapped; 5184 B total of distinct compiled resident object extents, not peak or total RAM. Map confirms storage extent and owner extent do not overlap. The mode-specific probe object is 38 B; section-level relocation from its literal section to storage, not instruction/addend attestation. The 432 B isolated unsigned image growth vs alternative stack mode is a static observed tradeoff. Prior stack bridge's 5168 B compiled object extents alternative is NOT additive with this mode.

## Decision and limits

Retain this resident layout as a qualified isolated static alternative for later resource/task analysis; do not adopt into production yet. It trades resident BSS for much smaller individual first-party compiler frames, not evidence of total RAM savings, actual task high-water, actual call chain, scheduler admission, runtime timing, vendor DSP execution, actual AE32 execution, hardware, microphone, power, or product qualification. All four mode witnesses are address-only. No flash/physical/product/release/production changes; no product gate promotion.

## Evidence integrity

[Original bounded runner ZIP](artifacts/EV-ESP32-164A-CI-Caller-Storage-Result-52979666374.zip) — 82269 bytes, SHA-256 `b86c4b5fd4b889c29a851cf2edf55e5a8645e563591d23448b943aea4fce7056`, 54 ordered log chunks; independently decoded and hashed, all 12 entry CRCs/sizes and 11 manifest SHA-256 records verified in JS after local computer disconnected. All four original receipts confirm exact commit/tree and pinned dependency identities. Original raw blob `a8afef9eebfe650c486148a08c80b8e187b1a0de` retained. Local author pass in EV164 distinct from independent results.
