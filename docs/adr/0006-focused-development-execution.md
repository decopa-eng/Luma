# ADR 0006 — Focused development execution

Date: 2026-12-14. Status: owner-approved execution method. Input HEAD: `0365e9b37afde0be26e4751c1a058d95b111bcec`. No product scope, resource threshold, feature phase, gate or permission change.

## Context and decision
Owner explicitly retained continuous core-engine improvement, early memory optimization and host-test emphasis, while approving integrated work packages, risk-based regression, lean documentation and parallel independent modules. Existing WP IDs, dependencies, DoD and evidence authority remain binding.

### Retained
- Continuously improve the portable core, ownership, bounded runtime, DSP and effect engine. Do not prioritize a superficial demo over correctness, robustness or resource headroom.
- Optimize memory early: layout, copies, buffer ownership and peak coexistence. Use static budgets, host sizes and actual target measurements when available; distinguish evidence levels. Preserve safety, semantics and approved capacities. Existing optimization flag policy remains.
- Prioritize executable host tests against shared production C++ code, Virtual Luma, golden/oracle, sanitizers, fault injection, concurrency and negatives as applicable. Host evidence does not qualify actual hardware; both target builds, CI, physical and release gates remain mandatory where applicable. Pursue toolchain access independently without blocking ready host work.

### Changed
1. **Coherent increments:** group related ready WP tasks with explicit integration outcome, scope, owner, dependencies, budget, failure paths and acceptance tests. Complete meaningful subsystem or vertical increments; small local checkpoints are allowed. Keep changes reviewable, split unrelated work and do not wait for an entire WP when independent delivery is possible.
2. **Risk-based regression:** identify direct/transitive callers, shared types, lifetime, resources/RT, safety/privacy/security, wire/persistence and target impact before changes. Always run applicable direct and affected transitive tests, guard/contract checks and regressions; repeat after fixes. Unrelated low-risk suites may be deferred with names, reasons and next checkpoint in evidence. Shared ownership/control, OFF/mute/epoch, allocation/lease, ABI/schema, DSP scaling, scheduling, TLS/OTA or uncertain impact require broad affected suites and relevant negative/fault/sanitizer/concurrency tests; full available host regression if impact cannot be bounded. At integration/release checkpoints execute all applicable regressions including deferred ones. No required test waived; missing evidence is NOT RUN and blocks applicable qualification.
3. **Lean records:** update authoritative progress/evidence per coherent delivery, blockers/risks/decisions/contracts only if affected. Link rather than duplicate; retain mandatory traceability, provenance, exact commands, input, measurements, artifacts and NOT RUN reasons. Batch related documentation with implementation. Never delete history.
4. **Independent parallel work:** existing DAG/interlocks apply. Assign disjoint ownership, explicit interfaces, branch/worktree scopes; coordinate shared contracts at known HEAD. Independent host modules may proceed alongside SDK/hardware readiness. Verify HEAD, preserve concurrent changes, reconcile and rerun integration checks; no force-push. This is a scheduling policy, not a claim of background agents or additional workers.

## Alternatives, effects and rollback
Rejected: demo-first development, deferring memory optimization, reducing host-test emphasis, waiving gates, and blanket full regression for every trivial edit. Expected benefit: less duplicated setup, documentation and unrelated test work. Risk: missed transitive impact; mitigate by conservative escalation, explicit deferral records and integration checkpoints. Track delivered increments, repeated setup effort, outstanding evidence and missed regressions; no promised speed multiplier. If selection proves unreliable, return to broader regressions and smaller coordinated increments without weakening retained principles.

No dependency, feature, budget, contract, safety, physical permission, release-gate or task-status change.
