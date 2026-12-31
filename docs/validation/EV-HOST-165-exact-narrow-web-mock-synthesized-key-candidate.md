# EV-HOST-165 — exact narrow CSS viewport and synthesized key qualification candidate

Date 2026-12-31; parent `effc9f8bea3338a8a5092d42f004ac07f4a05235`; tree `c3589365050927dc4729f9a91993ab70b8a06ded`.

EV-HOST-163A actual 1280/500 CSS px checks are retained, not retroactively relabeled as 375. This new fixture pins the five existing EV163A UI asset Git blob identities and uses only a fresh file-only mock with normal browser sandbox, ephemeral loopback-only CDP endpoint and disposable browser profile. It measures exact CSS width independently of window chrome. No original mock asset or product source modified.

## Author-local actual results

Node 26.12.0, normal-sandbox Edge 159.0.4402.78:

| Inner CSS viewport | Client/scroll width | Checks |
|---|---|---|
| 375 x 800 | 360/360 | 39/39 PASS |
| 320 x 800 | 305/305 | 39/39 PASS |

The exact pinned five file requests were observed on each page through CDP request events (resource timing count zero is not evidence of missing assets). No horizontal overflow in either exact viewport. Synthesized native key events check focus order, reverse Tab, focus-visible, skip link, controls/selects/range, Space and Enter activation. Local screenshots inspected with ordinary vertical scrolling; not public runner proof. The two earlier fixture failures (Enter character phase and resource-timing assumption) were corrected and retained locally, not hidden or relabeled PASS. Node syntax, YAML and embedded Python AST PASS. Local Git Bash syntax check was blocked by sandbox before execution; no sandbox change. Independent public runner requested.

Exact unmodified successful author receipt: [local Edge receipt](artifacts/EV-HOST-165-local-edge-viewport-receipt.json), SHA-256 `ad50f1f66cd8b3ccfb2186d101dac2a89c274ac9d3bd926a5ce941755b28f77e` (13443 B).

## Scope and acceptance

This is browser-synthesized keyboard testing, not a human keyboard, accessibility assistive technology, physical mobile/touch or user acceptance test. No real network/device, production server, persistence, hardware, physical LED or product qualification; all NOT RUN. Browser sandbox remains enabled. The separate standard public ubuntu-24.04 workflow checks exact commit/tree and clean source, uses bounded receipts/logs (no browser profile or screenshots in transport), and no paid storage. Actual independent runner result **NOT RUN** at this candidate checkpoint. All product gates unchanged.

Author handoff:
- `qualification/web-ui-mock/run_mock_viewport.js`: SHA-256 `638327591d75d5f27ea7c5026a98a9f7ec65b78a97e438b766c48c1fe27c2160`
- `.github/workflows/ev165-web-mock-viewport-qualification.yml`: SHA-256 `9d17737c86ac2c58911e7d2ded4589883a9af91abcf0e0c97a8564936493ac4a`
