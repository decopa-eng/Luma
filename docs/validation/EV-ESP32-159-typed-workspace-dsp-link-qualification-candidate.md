# EV-ESP32-159 — explicit typed DSP workspace link witness candidate

WP07, base `c4c1d05332ba5e31200f8319cfa12ac1ba9a8e87`, tree `2838902cd0bea7354961c94c906c77adb60f1386`. EV156B synthetic bridge and EV158A real pinned ANSI numerical parity retained. This increment executes no firmware and does not include the qualification-only bridge in firmware defaults.

Separate explicit mutually exclusive `--typed-bridge-link` mode in the isolated ESP-DSP target project. Existing baseline and table-owner-only modes remain; CMake requires owner flag for bridge and compile DB checks both. A hypothetical token → typed workspace bridge → explicit AE32 callback → retire function is retained via an address-only app_main entry, never called. All canonical output is consumed by the hypothetical retained function. Existing vendor callbacks and static map/relocation guards retained. 12-word read-only bridge layout records compiled bridge size/alignment, payload, typed workspace and component, token, resident owner, pointer, and sum of object extents (NOT peak/stack/resource admission). Separate original owner layout retained. Selected exact header dependencies and linked data, exact new entry references and unexpected undefined symbols checked.

Author local static synthetic Python fixtures: 16/16 PASS (0.465 s, old+new). Public standard runner requested for actual pinned base, owner and typed-bridge compile/link with 15.2.0 Xtensa GCC; exact SDK commit/tree `051e4c4eb20346e043cdd47bc388fde75ff8af63` / `798452144f9675ca32cd3700eac2f0b961da279a`, DSP `a53a0756833c045311ea1d79a2badf495cdfde4c` / `f68540c0dfc7b312e8b750b3e1916b7634e6268a`. The native layout, map retention, compiler helpers, selected header dependency closure, compile/link are pending runner; no native execution, timing, stack/peak RAM, real microphone, physical consent, device, product, flash or release claim. Product default remains unchanged.

Candidate files (author frozen SHA-256):
- `qualification/esp-dsp/main/CMakeLists.txt` `ad1333e2eee6b5a30c673e987916f29e20427cd1d6aae455046ac7151dae85a8`
- `qualification/esp-dsp/main/dsp_qualification.cpp` `52fb0626738801cf5e0ea76ed137127061106fcd84b60b7b7d3bb1ed57a2debb`
- `qualification/esp-dsp/main/dsp_owner_link_qualification.cpp` `e1e5cdfdc56203ed2e2e72e122d96f7a765c029b45a6d9735536b9c3477e450f`
- `tools/qualify_esp_dsp.py` `e9bb310a896a414c0b0b17ac08f4971a675773914e9fdadae35ed80a433dbe7e`
- `tests/qualification/test_esp_dsp_qualification.py` `b482a5cac03945a980a890fec42b040521f4f5505ad60c080d2d15a3d0e27db9`
- `.github/workflows/ev159-esp-dsp-typed-bridge-link.yml` `877cfce7206f6e928f2e2a3cca815ac7a579608a1e88f0298d3262a1e10c5ba5`
