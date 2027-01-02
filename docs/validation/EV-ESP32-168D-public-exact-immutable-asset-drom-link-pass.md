# EV-ESP32-168D — actual isolated exact immutable asset embedding and DROM link PASS

2027-01-01. [Public run 53169399361](https://github.com/decopa-eng/Luma/actions/runs/53169399361), job 164647838054 **PASS**. Exact EV168C candidate `4287db515eeb806068b3e0154fbb110abf6f43b8` tree `c3be2e14fd9588586ab41fb8324a74e025b492ba`. [Raw original ZIP](artifacts/EV-ESP32-168D-CI-Web-Asset-Result-53169399361.zip) 35151 B SHA-256 `d3fbac529d9394c406db1f6d9697be86851a2266f868d116d073d84976c867e5`, Git blob `644da91adb7d34db0d5da70e6d8b5504496bcfdd`, transport ordinal/size/hash, CRC and all 10 inner hashes verified. Actual Linux gzip12/12 and target static parser15/15 PASS. All seven two-independent-generation files byte-identical (within runner); five exact mock source files23,387 raw B,8,084 gzip B, same prior runner bundle SHA-256 `2eddc26bf33eade6adfee5c782bf21f7ee26a8f7cac1686f5d5ce07d49ee9892`. Preserve 8,087/8,088 other encoder observations; not cross-encoder guarantee.

| Isolated ESP32 profile | Baseline | Embedded | Delta |
|---|---:|---:|---:|
| Unsigned image B | 111296 | 119424 | +8128 |
| .flash.rodata B | 24872 | 32968 | +8096 |
| Exact asset extent B | 0 | 8084 | +8084 |
| Unsigned headroom B | 1448460 | 1440332 | -8128 |

Both effective configs/partition binaries and compiler identities equal, verified image revision300–399. Actual five exact object input section names, align4, immutable PROGBITS flags2, exact independent raw/member bytes, nonoverlap/map owner libmain.a(assets.cpp.obj), ELF file offset/section and corresponding ESP image bytes all PASS. Five address-only literal relocation offsets0/4/8/12/16. The `.flash.rodata` aggregate output flags3, kind1, starts 0x3f400120 (1061159200). Actual resolved CONFIG_APP_BUILD_USE_FLASH_SECTIONS=y; pinned DROM bounds 0x3f400020..0x3f800000 exclusive. PT_LOAD aggregate flags6, VMA0x3f400020, file offset4128, file/memory extent33240, exact nonexecuting file mapping. **Aggregate ELF output and PT_LOAD are not read-only flag metadata, and runtime memory protection NOT ATTESTED.** Exact immutable input and actual byte placement are separate proofs. Two earlier native-inspection FAIL preserved (EV168A/B), corrected static predicate EV168C actual PASS now independently verified. Actual stored gzip member extent12 B smaller than aggregate section growth; image delta44 B over payload (not a generalized padding formula).

Five gzip mock files alone under numerical initial/total goals; recovery not included. No actual product web server, authenticated network, same-bundle live delivery, recovery bundle, signed/padded image, dynamic RAM/resource admission, runtime, browser+network stress, both physical boards, A11 or release acceptance. No flash authorization. WP09.16 partial.
