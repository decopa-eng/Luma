# EV-ESP32-162C — actual paired Xtensa gradient static comparison PASS; baseline retained

Exact source `79186ebb4be88942423a6a8c7fb00bf3134ba2ee`, tree `25261b7393bde1f0ac9993a7edbfe38a3c254bdc`; fixed baseline `8b7fedbd0469febe291a6add5a0668cc3e1285eb` tree `336e5bcc8cf61d7ddb1d304ce76f3f26bbc0fb36`. [Public runner 52978646608](https://github.com/decopa-eng/Luma/actions/runs/52978646608), job 164032064758 success, all19/19 recorded steps PASS. Source unchanged; exact normalized-position two header overlay pairs and probe verified, pinned SDK and compiler15.2.0 digest confirmed, actual Xtensa relocatable architecture. Both wrapper symbols retained.

| Actual isolated static measure | Baseline | Candidate | Difference |
|---|---:|---:|---:|
| Total .text B | 1277 | 1489 | +212 (+16.6%) |
| Total .literal B | 124 | 148 | +24 |
| Positions wrapper .text B | 148 | 212 | +64 |
| Prepared gradient wrapper .text B | 458 | 532 | +74 |
| Positions wrapper static frame B | 64 | 80 | +16 |
| Prepared gradient wrapper static frame B | 96 | 112 | +16 |
| Named 64-bit divide/mod relocation records | 4 | 0 | -4 |

Baseline four __udivdi3 relocation records across two compiled lambda sections (.literal R_XTENSA_32 and .text R_XTENSA_ASM_EXPAND), one direct undefined helper symbol. Candidate no matching helper relocation and no undefined symbols in this isolated object. These are not runtime call counts or evidence of target speed; no final linked image savings inferred. EV162A exact numeric parity retained, but mixed host timing and actual target static code/literal/stack cost. **Decision: retain existing product baseline; EV162 candidate remains NOT ADOPTED.** Revisit only if real target timing/stack/fit under actual approved workload establishes net benefit; avoid claiming faster, smaller or safer product on static evidence alone. No firmware link or execution, peak stack, physical, HIL, measured target timing, product or release. No flash authority.

Original [runner archive](raw-public-runner-evidence/Luma-EV162B-CI-Gradient-Xtensa-Object-Result-52978646608.zip) 29118 B SHA-256 `19d1a181345ffd1a332b3c8c1063c572d1e6c749163b3c79d3656c052fe6ce40`, Git blob `cd4cc6144a1d36dad970645930c44e01aa52f823`. Exact ZIP CRC, all24 manifest hashes, source and receipt verified.
