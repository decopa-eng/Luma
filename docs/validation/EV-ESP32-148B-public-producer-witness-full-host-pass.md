# EV-ESP32-148B — full portable host qualification

Exact candidate commit `11a53c46760ba0f1906aba0378cb19b80c15aa9f`, tree `036b54b660398ce1c4b9584262cdf65da1ca431b`; public standard runner [52715913860](https://github.com/decopa-eng/Luma/actions/runs/52715913860). Both full host profiles completed success; actual original archives independently decoded from ordered runner envelopes.

| JUnit partition | GCC | Clang |
|---|---:|---:|
| Unit normal | 114/114 | 114/114 |
| Unit mutation | 92/92 | 92/92 |
| Unit guard | 2/2 | 2/2 |
| Qualification normal | 17/17 | 17/17 |
| Qualification mutation | 2/2 | 2/2 |
| **Total per compiler** | **227/227** | **227/227** |

All five JUnit files per profile contain zero failure, error or skipped testcases; host_qualification.json identifies exact original source commit and scoped PASS. This completes the original EV148 full-host request; does not rerun full host against later EV151B/EV153 revisions. Previous selected/TSan/native EV148A results unchanged.

Exact archive bytes, ZIP CRC and 46 inner SHA-256 entries (23+23) verified. Local execution environment disconnected; to avoid retention expiry the small original public runner logs-only archives are preserved verbatim in Git, rather than incorrectly claiming Library upload. No firmware image or signing material is included.

| Original archive | Job | Bytes | SHA-256 | Git blob |
|---|---:|---:|---|---|
| [Full-Host-GCC](raw-public-runner-evidence/Luma-EV148-CI-Full-Host-GCC-Result-52715913860.zip) | 163149368175 | 63254 | `f3ede02fc445a5282574845f5f3b25554dbb3b6e6bc8a94bbc718b0a627f9b0e` | `90c2f9740f37db556c7c829d773e2bce8af40673` |
| [Full-Host-Clang](raw-public-runner-evidence/Luma-EV148-CI-Full-Host-Clang-Result-52715913860.zip) | 163149368563 | 63288 | `5e132d0da92a8df3e4da4595308867fcdb1ca87f1c75fb76b29ca283790c2269` | `48683bd4757bf7a4945eda2d81eab725094dad0e` |

No SDK task execution, actual producer identity, network, physical, flash or resource reclamation evidence. All applicable gates and risks remain OPEN.
