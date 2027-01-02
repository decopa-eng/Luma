# EV-ESP32-154A — isolated ESP32 receive overlay compile/link qualification candidate

B01 source/build only. Parent `7a068079988892ad2357e268f6b4c220ba291089`. This adds six qualification-only project/runner files, no production or vendor checkout edits; native execution, network, physical, flash and product acceptance NOT RUN. Actual native CI requested, no compile/link result claimed yet.

Independent source derivation review confirmed exact 6/6 preimage and replacement SHA-256 values and generated client TU 106121 B, SHA-256 `bbf2ccf7b45d1dbcf81675be461434a15b78944b9fc586bdae9ee64bfeacf0c4`; exact EV152 planner hashes checked, Python AST syntax PASS. These are source/runner checks, not actual ESP32 compile evidence.

The standard public runner retrieves exact original SDK and ESP-MQTT pins, generates a separate component from all verified tracked pin files and three exact client ranges, EV153 parser and EV152 planner; no original inputs modified. The project uses classic ESP32, C++20 entry with -Os, exceptions/RTTI disabled, MQTT 3.1.1 enabled, separate fresh directory. Entry retains the address of the vendor start API only and must not call it. Audit checks generated TU compile database, compiler hash, direct object relocations and linked symbol ownership, actual generated dependencies, image and partition, original and generated unchanged inputs. Evidence transport is bounded normal public runner log ZIP, no paid artifact upload or firmware delivery.

Scripted independent host consumer integration and runtime still NOT RUN. Broader protocol, callback/transport ownership, actual hardware and product security acceptance remain OPEN; EV147A original failure remains preserved. No risk, blocker or dependency promotion.
