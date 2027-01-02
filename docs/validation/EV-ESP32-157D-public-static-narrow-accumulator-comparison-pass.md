# EV-ESP32-157D — actual isolated Xtensa static narrow accumulator comparison PASS

Exact source `6748f000178b24f3243f79a4009e0622ea0d3132`, tree `891384d0fd7949fd90b833950c6c6a92315c8be1`. Public runner [52846169153](https://github.com/decopa-eng/Luma/actions/runs/52846169153), job 163591945218, all 12/12 recorded steps PASS. Compiler Xtensa GCC 15.2.0 SHA-256 `f556eb8b42ff8c0bb748243afa391a216b3482b7d3724e5c2aa6870952b76b74`; exact ESP-IDF pin `051e4c4eb20346e043cdd47bc388fde75ff8af63`, tree `798452144f9675ca32cd3700eac2f0b961da279a`. Corrected generic triplet and object architecture guarded. Baseline header blob `fc1f913f4d8e420f19b9f08ae4a9d60b19e467d8`, candidate `87a657f604e8be8fcd486ca297ce0173354aeb40`; unchanged source and both pairs of retained static wrappers. Original EV157C preflight FAIL remains intact.

| Static object measurement | Baseline | Candidate | Difference |
|---|---:|---:|---:|
| All .text sections (B) | 3187 | 2894 | -293 (-9.2%) |
| All .literal sections (B) | 232 | 232 | 0 |
| evaluate 300/1 .text (B) | 935 | 802 | -133 |
| evaluate 1000/2 .text (B) | 1222 | 1062 | -160 |
| limit 300/1 .text (B) | 350 | 350 | 0 |
| limit 1000/2 .text (B) | 370 | 370 | 0 |
| evaluate/limit 300/1 static stack (B) | 144/224 | 144/224 | 0 |
| evaluate/limit 1000/2 static stack (B) | 208/256 | 208/256 | 0 |

The measured section reduction is isolated object size, NOT linked image size, timing, peak call-chain stack, energy or physical performance. EV157A host equality retained. Candidate remains NOT ADOPTED at this evidence point; prepare a narrow source adoption proposal only, preserve checked wide fallback and strengthen asymmetric adjacent-boundary positive and mutation coverage, then require exact-source actual host/native qualification before acceptance. Link, execution, product, physical and measured target performance NOT RUN. No flash authority.

Original [runner archive](raw-public-runner-evidence/Luma-EV157C-CI-Target-Object-Result-52846169153.zip) 36155 B, SHA-256 `026bce53f9db40b20f748034735e36fda98b1085ffd15774207845b35b106ad8`, Git blob `43a7d01c2a4d737d467cb816691cf5dd0ce61af0`. ZIP CRC and all 17 manifest hashes verified; exact commit/tree/12 recorded PASS steps verified.
