# EV-HOST-166 — original isolated Ocean Dynamics 1D candidate

Date 2026-12-31. Parent `9d09dbb8f3e3ddd229fde07e4a69ea0c948aaa28` / tree `5e6338acfdc74b21a681e4063fd807195896c13a`. Approved effect vision includes Ocean Dynamics among first effects; this experiment is not a product EffectId, registry member, schema or default. Existing baseline production files unchanged. Six dependencies individually verified unchanged at this parent and pinned baseline `9c9f7bd51550393eeb79cf5948fd8e86f5f27aa9` tree `e05ac6ad2da8561496a8687f3cff3f41c5971800`.

The original qualification-only candidate combines three periodic, quadratic-eased waves with spatial harmonics 1:2:3 and weights 3:2:1; absolute elapsed microseconds reduced pre-multiply, Q0.16 cyclic phases, baseline UNORM16 coordinates, existing StripMapping and owned linear Palette. Local base period 8–30 seconds (example default12, three time periods 12/24/36); no persistent or public ID, product speed schema, calibration, brightness/power control or physical output. Example ocean color stops only; no product default change.

## Supplemental author report

Original local MSVC C++20 strict author fixture reported PASS: 65536 wave phases, 26502 frames, 1670331 per-pixel oracle checks and six independent expected golden digests. Initial overly strict 3-unit slope assertion corrected to mathematical 4-unit bound before reported PASS. The workspace disconnected before root could hash/retrieve files, so this candidate is transmitted verbatim by the author in chat, not a byte-hash comparison with the original local checkout. The author result is supplemental, not proof of exact committed-source execution. Root independently checks actual public runner on exact candidate + pinned baseline. Five controlled semantic mutations per compiler are requested; not yet run.

No production/public registry adoption, target execution, actual ESP32 timing, rendering hardware, performance, power/resource admission, flash or product acceptance. Standard public GCC/Clang ASan/UBSan runner requested; target and independent host results **NOT RUN** at candidate checkpoint.
