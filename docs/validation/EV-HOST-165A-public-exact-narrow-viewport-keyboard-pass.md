# EV-HOST-165A — independent public exact narrow viewport and synthesized keyboard PASS

Date 2026-12-31. Actual standard public ubuntu-24.04 GitHub Actions [run 52980032098](https://github.com/decopa-eng/Luma/actions/runs/52980032098), job 164036655973, success. Exact source `96461e51df31da408b86a25fc6ab72bd5c4b76f4`, tree `a88d0174d06d85ec7cb44eced9fe176b3802c779`; source unchanged. Node v22.23.5, Python 3.12.3, Chrome 158.0.8127.88 on Linux x86_64.

## Results

| Exact CSS viewport | Client width / scroll width | Required checks | Exact pinned file requests |
|---|---|---|---|
| 375 × 800 | 360 / 360 | 39/39 PASS | 5 |
| 320 × 800 | 305 / 305 | 39/39 PASS | 5 |

All four workflow steps (tool identity, Node syntax, browser viewport and source unchanged) PASS. Initial and final no horizontal overflow, narrow single column, 44px controls and containment, TR/EN model, focus outline and skip link, native browser-synthesized selection/range/Tab/reverse Tab, Space apply and explicit Enter demo activation all PASS. Both exact pinned five page files requested, no non-file page requests. These are separate actual Chrome/Edge test runs, not unique product acceptance gates.

## Evidence integrity

[Original bounded ZIP](artifacts/EV-HOST-165A-CI-Viewport-Result-52980032098.zip) — 4319 bytes; SHA-256 `df436a823d3fb9d6776a9411e8d2c50e84d55a6c32c56b52d9d34c7a0f53ab9d`; three ordered transport chunks. Reconstructed from actual completed job logs, SHA-256 verified, all ten archive entries CRC/size verified, all nine inner manifest hashes and exact source identities verified independently in a JS execution cell (local Python host disconnected). Retained original unmodified blob `0fa572e0e9b577669ea024fe322a0883321f6269`.

EV163A measured 1280/500 and is unchanged. EV165 author local Edge evidence is separate. Actual human keyboard/assistive technology/mobile touch/OS, product network/integration/hardware/product, release/flash remain **NOT RUN**; no product gate promotion. Browser fixture only. No spending or physical operation.

