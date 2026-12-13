# LUMA — Test ve doğrulama kanıt indeksi

2026-12-13 · Kullanıcı onaylı iş planı · Başlangıç main: `d6d2bfa3a5e806b286452d76dfb66a5087995b71`. İlk planlama kaydı; 2026-12-13 itibarıyla B01 kapsamında geliştirme/build yetkisi verilmiştir. Donanım/release ve diğer ayrı izinler saklıdır.

Kanıt seviyesi: DOCUMENT / HOST_MODEL / HOST_EXECUTION / TARGET_COMPILE_LINK / DEVICE_HIL / RELEASE_QUALIFICATION. PASS yalnız ilgili seviyeye aittir. Gerçek test kaydı: evidence ID, gate/subtest/task, target/board/profile/lot, input commit + SDK/component/toolchain/config/build+asset hash, exact command, fixture/seed/environment, timestamp, threshold before test, actual value and units, raw artifact SHA256 (restricted local location if secret/sensitive), result PASS/FAIL/NOT RUN/NA reason, reviewer/residual risk. Host reference ile gerçek ürün kapısı kapanmaz. Raw PCM/secrets/flash dump/keys Git'e girmez.

| Evidence ID | Seviye | Kapsam | Durum | Kaynak |
|---|---|---|---|---|
| EV-PLAN-001 | DOCUMENT | Work package/ID/DAG/owner checks, 10 negative fixtures | PASS (plan only) | [checker](../../tests/reference/work_plan_consistency.js), aşağıdaki sonuç |
| EV-REF-001 | HOST_MODEL | Eski static decision checks / 8 negative cases | Önceki kayıt, bu tur tam Node CLI NOT RUN | [ledger](../architecture/DECISION_CHECK_RESULTS.md) |
| EV-REF-002 | HOST_MODEL | Eski dual platform models, operational predicates | Önceki kayıt, bu tur NOT RUN | [dual](../research/DUAL_PLATFORM_MODEL_RESULTS.md), [audit](../architecture/DECISION_AUDIT_2026-12-13.md) |
| EV-BUILD-PENDING | TARGET_COMPILE_LINK | ESP32 ve C3 C01/T01/T03 | NOT RUN | WP02 |
| EV-HA-PENDING | DEVICE_HIL | Actual HA/broker HA01–34 applicable | NOT RUN | WP10 |
| EV-HIL-PENDING | DEVICE_HIL | HW-01–10, physical A/E/C/T and expert gates | NOT RUN | WP05/WP13 |
| EV-RELEASE-PENDING | RELEASE_QUALIFICATION | Both P0, A20/A27/A28, soak, WLED, sign/provenance | NOT RUN | WP13 |

## EV-PLAN-001
Input main `d6d2bfa3a5e806b286452d76dfb66a5087995b71`; actual F/A/R table text fetched at that revision, plan JSON generated in same transaction. Executed exact stored checker functions in isolated V8 against those strings and generated model; no Node CLI invocation or target test. F21 test reference synchronization changes no F-ID or phase. Counterexamples rejected individually. Structural mapping doesn't prove all future implementation tests or every specialist gate applicability. Re-run command: `node tests/reference/work_plan_consistency.js` from repo root when Node available.

```json
{
  "result": {
    "packages": 16,
    "corePackages": 13,
    "coreEdges": 31,
    "allEdges": 35,
    "tasks": 225,
    "featureIds": 51,
    "featurePhaseCounts": {
      "P0": 21,
      "P1": 12,
      "P2": 7,
      "X": 10,
      "P3": 1
    },
    "acceptanceIds": 30,
    "riskIds": 38,
    "dag": true
  },
  "negative": [
    {
      "name": "cycle",
      "rejected": true,
      "reason": "cycle WP01"
    },
    {
      "name": "missing dependency",
      "rejected": true,
      "reason": "unknown dependency WP99"
    },
    {
      "name": "missing feature",
      "rejected": true,
      "reason": "unassigned feature F21"
    },
    {
      "name": "duplicate feature",
      "rejected": true,
      "reason": "duplicate owner F21"
    },
    {
      "name": "P0 deferred",
      "rejected": true,
      "reason": "P0 deferred F21"
    },
    {
      "name": "rejected feature enabled",
      "rejected": true,
      "reason": "scope rejection F28"
    },
    {
      "name": "missing acceptance",
      "rejected": true,
      "reason": "unassigned gate A28"
    },
    {
      "name": "missing risk",
      "rejected": true,
      "reason": "unassigned risk R37"
    },
    {
      "name": "duplicate task",
      "rejected": true,
      "reason": "invalid/duplicate task WP01.01"
    },
    {
      "name": "physical gate bypass",
      "rejected": true,
      "reason": "physical qualification bypass"
    }
  ]
}
```

[Plan](../planning/MASTER_WORK_PLAN.md) / [progress](../planning/PROGRESS.md) / [blockers](../planning/BLOCKERS.md). No release or physical test authorized by this ledger.


## EV-ENV-001 — Initial environment inventory
Input main `788281d82736f1366e82716bc2c2ded674fb725a`. 2026-12-13 execution container: `command -v` for git/node/python3/cmake/ninja/g++/clang++/idf.py/xtensa-esp32-elf-g++/riscv32-esp-elf-g++; git 2.47.3, Node 22.16.0, CMake 3.31.6, G++ 14.2.0. Host executables present; SDK and cross compilers not found on PATH. `timeout 8 git ls-remote https://github.com/decopa-eng/Luma.git refs/heads/main` failed (DNS resolution); GitHub connector fetched pinned files successfully. Inventory PASS for observed host access, direct Git network FAIL, SDK qualification and both target builds NOT RUN. No physical operation or license/release authorization. Artifact hash not captured; partial readiness evidence only.


## EV-REF-003 — Reference fixture rejection hardening
Input HEAD `456f977122183552313b084ad9d254dee555b64a`. Both static reference checkers modified to require actual mutation and exact expected rejection reason; all 18 fixtures rejected with expected reasons. Executed full script bodies in isolated V8 with in-memory readFileSync/path adapters over pinned connector inputs; real Node CLI NOT RUN. Baseline operational model 30 cases PASS in same environment. Evidence level DOCUMENT / HOST_MODEL only. No target or HIL claim. SHA256 artifact not captured. Results:
```json
[
  {
    "p": "tests/reference/decision_consistency.js",
    "logs": [
      {
        "result": {
          "researchIds": 92,
          "featureIds": 51,
          "phaseCounts": {
            "P0": 21,
            "P1": 12,
            "P2": 7,
            "X": 10,
            "P3": 1
          },
          "scoreChecks": 51,
          "acceptanceIds": 30,
          "riskIds": 38,
          "effectIds": 11,
          "haIds": 34,
          "explicitGateRefsChecked": 123,
          "dependencyNodes": 15,
          "dependencyEdges": 32,
          "cycleFixturesRejected": 3,
          "partitionEntries": 7,
          "slotBytes": 1835008,
          "signedImageTargetBytes": 1559756,
          "discoveryExamples": 2
        },
        "negative": [
          {
            "name": "missing research",
            "rejected": true,
            "reason": " count/duplicate"
          },
          {
            "name": "downgrade F21",
            "rejected": true,
            "reason": "phase P0"
          },
          {
            "name": "score wrong",
            "rejected": true,
            "reason": "score F01"
          },
          {
            "name": "C3 pin guessed",
            "rejected": true,
            "reason": "unknown C3 pins"
          },
          {
            "name": "overlap",
            "rejected": true,
            "reason": "partition ota_1"
          },
          {
            "name": "transition advertised",
            "rejected": true,
            "reason": "light example"
          },
          {
            "name": "cycle",
            "rejected": true,
            "reason": "dependency DAG"
          },
          {
            "name": "risk missing gate",
            "rejected": true,
            "reason": "risk gate A99"
          }
        ]
      }
    ]
  },
  {
    "p": "tests/reference/work_plan_consistency.js",
    "logs": [
      {
        "result": {
          "packages": 16,
          "corePackages": 13,
          "coreEdges": 31,
          "allEdges": 35,
          "tasks": 225,
          "featureIds": 51,
          "featurePhaseCounts": {
            "P0": 21,
            "P1": 12,
            "P2": 7,
            "X": 10,
            "P3": 1
          },
          "acceptanceIds": 30,
          "riskIds": 38,
          "dag": true
        },
        "negative": [
          {
            "name": "cycle",
            "rejected": true,
            "reason": "cycle WP01"
          },
          {
            "name": "missing dependency",
            "rejected": true,
            "reason": "unknown dependency WP99"
          },
          {
            "name": "missing feature",
            "rejected": true,
            "reason": "unassigned feature F21"
          },
          {
            "name": "duplicate feature",
            "rejected": true,
            "reason": "duplicate owner F21"
          },
          {
            "name": "P0 deferred",
            "rejected": true,
            "reason": "P0 deferred F21"
          },
          {
            "name": "rejected feature enabled",
            "rejected": true,
            "reason": "scope rejection F28"
          },
          {
            "name": "missing acceptance",
            "rejected": true,
            "reason": "unassigned gate A28"
          },
          {
            "name": "missing risk",
            "rejected": true,
            "reason": "unassigned risk R37"
          },
          {
            "name": "duplicate task",
            "rejected": true,
            "reason": "invalid/duplicate task WP01.01"
          },
          {
            "name": "physical gate bypass",
            "rejected": true,
            "reason": "physical qualification bypass"
          }
        ]
      }
    ]
  }
]
```


## EV-REF-004 — Operational model Node CLI and OTA selector regression
Input HEAD `6de9bc26249087ed6a2efaa5030afcb8416efc07`, operational model baseline Git blob `e5c608425d8647419345127248435f7a056ea58b` verified by local git hash-object. Updated local Git blob `b9b56ad30b50131b605d7c3b4e6f32d6ee073538`. Linux x86_64, Node 22.16.0. Command from reconstructed subset root: `node tests/reference/operational_contract_models.js`. Baseline 24 command + 6 OTA = 30 PASS, updated 24 command + 18 OTA = 42 PASS. Threshold: all predicates exit 0. Selector-bypass mutant (replace conditional return by unconditional new-ready) rejected with exit 1 at OTA abstract state true,true,true,old. HOST_MODEL only, not actual flash recovery. See operational contracts OTA section; no new semantics or gate changes.
- Baseline source SHA256: 1db544079351e4411a3b4f38af9a7c7ae5e5ad6927cc6f01a21ed9c9424a0553
- Updated source SHA256: d3dbe8666b613109a73bd5e4715c474b196962e3d3a9a51202781cca33fddbe4
- Baseline stdout SHA256: 7012f5ef2276f28b8089404631e3aac9e42a0fb48220db52c9ab2b02f68a9ad4
- Updated stdout SHA256: fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Normalized mutant outcome SHA256: 22913cd9672dce196f2d6ecfea0edb4efc9256b41537f09360c870e740f308ae
Environment evidence: Git 2.47.3, Node 22.16.0, CMake 3.31.6, Ninja 1.12.1, GCC 14.2.0, Clang 17.0.0; direct git ls-remote DNS FAIL, IDF/cross compilers not on PATH. Environment log SHA256 9ce1fa76b3fb453246c93a0a8b8e8742c4f8d96f233872a0cf317aa60ced3f1f. Local subset only, other Node CLI checks NOT RUN. No target build or HIL.
