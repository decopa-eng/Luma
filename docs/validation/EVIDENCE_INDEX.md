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


## EV-HOST-001 — Portable checked arithmetic (WP03.02 partial; C03 partial)
Parent HEAD `308e0fda2348cdd26888a68a1aeceb6aa52f5f05`. New isolated contracts header; no SDK dependencies, no dynamic allocation, no exceptions/RTTI; unsigned integral values only, bool/cv excluded. Failure preserves output. Alignment any nonzero value. No architecture policy changes. Tests exhaustively cover all uint8 pairs for add/mul/align with widened oracle; six uint64 boundary cases including alias. GCC 14.2.0 and Clang 17.0.0 on Linux x86_64, CMake 3.31.6, Ninja 1.12.1. Acceptance: 196608 + 6 checks per executable, exit 0, no sanitizer findings. Both PASS. Negative guard-removal mutation compiled and rejected with exit 1. Actual flags from compile_commands.json: -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror; Clang additionally -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all.
Commands:
```sh
cmake -S tests/unit -B build-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build-gcc
ctest --test-dir build-gcc -V
cmake -S tests/unit -B build-clang -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DLUMA_HOST_SANITIZERS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build-clang
ctest --test-dir build-clang -V
```
Locally tested file SHA256:
- checked_arithmetic.hpp 51f21473d920a7ca6e58f20d3d75175f475bd78fa1e7c25d08fca2104589a0f4 (Git blob 154e2b78384bab56958b0353d93b00b7ab5b94aa)
- checked_arithmetic_test.cpp b2785f66347ea81371e2f8238a087eac818e5f70c42f271e6f8b0373df0dccaf (Git blob d0ffcb5e3770c3c36d58693a07906b9bdac60364)
- CMakeLists.txt ca05a104576b585c4cdd1a951167c3e3df5c802a983eb15609b3719e572957bb (Git blob fbedb85659555c3c63ea6a5ff1095d0dd6a2d817)
- GCC CTest log e05c45fd5ac8d460c36b1ceec05a9e571279a7c35615f159dc537637223551bb
- Clang CTest log 24fa79af790de29a3945b89ad1755c86c94305f7d116b703351ae4c549b50da9
- GCC executable 2394d1d41bc959f0cb239b6a82756b712469a80a2f3e2b3e4b26f2f598a939db
- Clang executable 71a5b6edc6d8f6f81aec1e778771763c2e8f5c58c01ecc2143d49ac64cd04a04
- normalized arithmetic mutant result d3d33f71fc5b58e7681c966bec2614ee6927e3834e204d891a766c0d3ccfeb38
HOST_EXECUTION PASS for this increment, full C03 and C01/C02 not closed. Target compile/link, SDK, full Architecture Guard, actual CI, hardware/resource/RT evidence NOT RUN. Tested source subset, not a full checkout. No product performance claim.


## EV-HOST-002 — Result/Status (WP03.02 partial)
Parent HEAD `e8ea57d91fdb38f9640967797109b9c3be64657a`. Based on MODULE_CONTRACTS error codes, SDK-free C++20 Result owns a value or valid failure status; invalid failure(ok/unknown) maps to invalid, no throwing access, move-only, moved-from invalid; borrow lifetime limited to live unmoved owner, temporary get deleted, no representation serialization. Payload must be unqualified non-array object with nothrow move and destruction; Result does not provide async quiescence. No allocation by wrapper. No firmware performance claim. Real Linux x86_64 host GCC 14.2.0 and Clang 17.0.0 ASan/UBSan; same CMake flags and configure commands as EV-HOST-001. Rebuild: cmake --build build-gcc; ctest --test-dir build-gcc -V; cmake --build build-clang; ctest --test-dir build-clang -V. Both 2/2 tests PASS (arithmetic regression and Result value/error/move/lifetime/overloaded address/Status payload checks). Threshold exit 0 for both tests with no sanitizer diagnostics. Negative compile fixture: g++ -std=c++20 -fno-exceptions -fno-rtti -I firmware/components/contracts/include -c mutant/dangling.cpp -o mutant/dangling.o; source includes result.hpp and main returns *Result<int>::success(42).get(); expected deleted rvalue get diagnostic; observed nonzero with expected deleted function error. Host only; no target or full C03 closure.
- result.hpp SHA256 51cc9476c532ac944c8e25fbcce11ad3d9f5ba9117740e1499b98a79bff96525, local Git blob 9f49cf39b339c8a5619c70e9ab16ff29b3680f09
- result_test.cpp SHA256 75071bea99691e64f965890cae6e3dac71c0aa94b7f3020b239c6fb49e3bf6ed, local Git blob 84156e0f1cb57e47c53a2a0109e8c646b2ccdb14
- CMakeLists.txt SHA256 0e79bb3edea64627bfa617691a6557810e8cd97de37159b5fe879dba78466c99, local Git blob dcea1786f58e3e55f31b7f832eef9a436c164c26
- GCC CTest log SHA256 41f2d570bc157f9aa2e772b5052ddd75b8d616fb46233942b3c7c1b37fabc854
- Clang CTest log SHA256 bbd84ca44300493ca812e9353d2b498c89bb23cad937a269cdfea88475f8e367
- Negative compile log SHA256 7f28b32a0089f3fcf1ebcfb29a88e6b5a0fe47efaeec81d58f811d9686afb81d


### Host04 raw evidence retention
Selected original terminal logs and Node stdout retained under [evidence/host04](evidence/host04/). Mutant outcomes are normalized logs as specified above. Full local evidence ZIP (source subset, logs, compile commands and SHA256SUMS) SHA256 a4e4c981b4e46c76b43efeb07334ef7adbe40138d4da824f886ca4cd9cc2b527, provided in conversation; ZIP not stored in Git. No executable/secret/device dump committed.


## EV-HOST-003 — DeviceCapabilities (WP03.02 partial, A01/C03 partial)
Input parent `8631277b779074a747623b825ad82b3b1c9c6d2a`. Linux x86_64; GCC 14.2.0, Clang 17.0.0, existing CMake/Ninja build-gcc and build-clang configurations (EV-HOST-001/002). Checked previous local source blobs against recorded remote IDs. Commands: `cmake --build build-gcc; ctest --test-dir build-gcc -V; cmake --build build-clang; ctest --test-dir build-clang -V`. Acceptance: all three tests exit zero for each compiler, 270 capability cases (256 underlying target values plus 14 observation cases), no sanitizer diagnostics in Clang ASan/UBSan. Actual 3/3 each PASS. Initial compilation FAIL on both compilers (incomplete DeviceCapabilities used in constrained Result); fixed by deduced-return declarations and definitions after complete class, retained Result constraints. Actual observations in tests are synthetic, not physical heap measurements. Both reference targets have no qualified pin map. No actual GPIO, SDK or HIL operation. Operational Node CLI rerun 42/42 HOST_MODEL PASS; two remaining full-input static Node CLI checks NOT RUN.
- device_capabilities.hpp SHA256 00f45fffc6dfa76ae58b64e8a252ca78b45bf13c76d207f4497a4cba295f04df, local Git blob 9e225e39b63400197f8a2d00a6b62e1f9bb6d4e9
- device_capabilities_test.cpp SHA256 0d47a2f0eefa53772f6fd083ab8bf4207c97ee36ab25731dfe582f2b80c5f795, local Git blob 65742eaa072c837e1a1e8718ec5e1c71f5c2954a
- tests/unit/CMakeLists.txt SHA256 b6fcb605307f9fe6ef82e39db4bf60be5adfac729f9bf5076946d90a2a425b30, local Git blob 859d63b5d9afda0e1277add5ffac21e76ca6375f
- local initial failure log SHA256 96a8fe8e0600da29af5009c7b6db32123dd1740e108c58a4972daf94bc4f3544
- local regression log SHA256 38caafc627aa83da83e6c2a7b90cc62914505c0e3596813550e212f39cbdd18c
HOST_EXECUTION only; A01, C03, C01/C02 and product gates not closed.


## EV-HOST-004 — Active host include/flag guard (WP03.09 partial, C01/C02 partial)
Input parent `0cbe9375f6e7bf0f6eb67fae7055ec75d071254e`. Policy Git blob locally verified 164dbb9901df754bc155ee8a8dda5e15382ff5d0. Linux x86_64, Python 3.13.5, GCC 14.2.0 and Clang 17.0.0 (existing sanitizer build), CMake/Ninja as EV-HOST-001. Commands: `cmake -S tests/unit -B build-guard-fresh -G Ninja -DCMAKE_CXX_COMPILER=g++; cmake --build build-guard-fresh; ctest --test-dir build-guard-fresh -V`; then `cmake --build build-gcc; ctest --test-dir build-gcc -V; cmake --build build-clang; ctest --test-dir build-clang -V`. Acceptance: 5/5 CTest groups, actual 3 translation units with 3 observed public test edges, all 9 real compiler fixtures including 7 exact expected rejection prefixes and 2 accepted; no sanitizer findings in Clang. All three configurations PASS. Host guard replays trusted local compile database commands using -H -fsyntax-only, no shell, compiler identity and narrow language/flag checks. Does not establish full graph/CI enforcement. Inactive branches, repeated guard-skipped includes, external headers, CMake link graph, target C/SDK flags, macros/ISR/RT allocation, ELF/MAP and branch protections not covered.
- host_includes.py SHA256 7df54307c7576a13594d258122adb573f47ec45d794bbcdd2cde6e8f4bac9d80, local blob e2c4490779076510f7f14d0492d927414690f663
- test_host_includes.py SHA256 ba2544943c9b35dc54b12769bccbb3e1149faf0defbba65c15f806384f129156, local blob 2c9bf3181e3d3f3cde132b5e9ecb8d6d154d34cc
- tests/unit/CMakeLists.txt SHA256 6ebc1e409b74819d9a0efdfadf9b74a7987bd118f3c23c8f8c14649d81f7f00e, local blob 164a8cced37ce62d77484fe714df6cebc2b97f60
- local regression log SHA256 a3b8913c06b44d637c38eb23c98beb9c3855dd443b702f8dc5912bb9265fc26e
HOST_EXECUTION partial; full WP03.09/C01/C02, target builds, CI and HIL NOT RUN.


## EV-HOST-005 — Control freshness contract (WP03.03 partial)
Input parent `be22d9ab77f085dce668126f33f6a11cff9fdb0b`. Linux x86_64 GCC 14.2.0, Clang 17.0.0 with ASan/UBSan, existing CMake/Ninja flags as EV-HOST-001/004. Commands: `cmake --build build-gcc; ctest --test-dir build-gcc -V; cmake --build build-clang; ctest --test-dir build-clang -V`. Acceptance: all six CTest groups pass on each compiler, 972 exhaustive small stamp/expectation cases plus 4 uint64 boundary cases; no sanitizer diagnostics. Actual 6/6 each PASS; actual host guard 4 TUs, 4 public test edges, all nine guard fixtures pass. Initial GCC FAIL (-Werror=maybe-uninitialized on conditionally constructed optional in test); restructured test into separate calls for present/absent revision, no warning or production flags disabled. Predicate is not authorization, admission, deduplication, latch or protection handling; counter exhaustion/rotation and StateOwner concurrency remain open. No product timing or target claim.
- control_stamp.hpp SHA256 dbd7e77626319771227d174e46bfa751703977d6cbb63334898865ab7f4eb541, local blob 93064b47d911446b11615c55d887839c7a273c1d
- control_stamp_test.cpp SHA256 6095e1ebd6f80d577d82f1d89b5feecd96e67bd0c36ebe33f2161801bf8605d6, local blob 73bddc80e6f0015235a1da82b2f7575672ca01e9
- tests/unit/CMakeLists.txt SHA256 47bb0c7505045396b2e39e505ad7e51b695b25ab70babdfdeb9d8f62421883e9, local blob 56188ea1461d59a489252dba7bbc185a82e022e6
- initial failure log SHA256 083dc055445b4cb2eb11c0768b577f18ea63d7b7db9745afd5d5a8417d5dd833
- regression log SHA256 f1f35e575f56e6265bbbcfea84c0b56448421985630e8ae642f229ac9f435fc1
HOST_EXECUTION partial. Both target builds, actual authorization and physical tests NOT RUN.


## EV-HOST-006 — Bounded FIFO and logical resource reservations (WP03.04/.07 partial)
Parent `9ff42dc3631da6d29651b817ea08f22faa53d889`. Linux x86_64, GCC 14.2.0, Clang 17.0.0, Node 22.16.0, CMake 3.31.6, Python 3.13.5. Thirteen preexisting local source/policy/test blobs checked against pinned connector values. Commands from local subset:
```sh
cmake -S tests/unit -B build06-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake -S tests/unit -B build06-clang -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DLUMA_HOST_SANITIZERS=ON
cmake --build build06-gcc
ctest --test-dir build06-gcc -V
cmake --build build06-clang
ctest --test-dir build06-clang -V
node tests/reference/operational_contract_models.js
```
Final 8/8 CTest groups on each compiler, ASan/UBSan no diagnostics. FIFO oracle std::deque (host test only), fixed seed 1234567, 20000 ops each capacity 1/3/16 plus drain, full/empty preservation. Ledger 17 assertion groups incl. overflow, expiry, cross-ledger, stale sequence, wrong phase, duplicate release, 255 uint8 sequence allocations and exhaustion. Four isolated temporary mutants compiled with g++ -std=c++20 -Os -fno-exceptions -fno-rtti and mutant include path first: remove FIFO full check (expected/actual exit 1), remove sequence equality check (6), remove expiry check (4), remove sequence exhaustion guard (17). Each mutation anchor unique, all exact exits. No production mutant. Host guard 6 TUs, 8 observed edges; 9 fixtures pass. Node operational HOST_MODEL 42/42; other two static Node CLI checks NOT RUN (full input subset unavailable). Threshold all groups/fixtures expected exit, no sanitizer issue. Real HIL, actual CPU/heap measurement, concurrency, hardware allocation/quiescence, full target guard/CI NOT RUN. Ledger trusts unique owner-issued incarnation and monotonic sample in same epoch; not authorization or complete Resource Manager. Queue normal lane only; no protection OFF implementation. No numeric product gate changed.
- bounded_queue.hpp SHA256 4f9d3f4f446a8b25d56d6b5efb959c0a8aca6aa0155a97fc5341f01adfcd9c08; local blob 3277004d5ee90e8f8c9aa749b979e323b19b2d80
- reservation_ledger.hpp SHA256 b2d147298616f43a719741ba01b129e4732470b60a3757d08199f2b6db2f312d; local blob 12196eded2632c77c63be08b430bcd411e2d9887
- bounded_queue_test.cpp SHA256 865c68839cb5906d1219a4770fc59dcc405b48fe2294d0596d464e5125bfcffc; local blob cfc73781c1345e55ae19bfb9d96a91ed688ff008
- reservation_ledger_test.cpp SHA256 7c51d38768716d9d105f81fa04bde1a7f3cbab465e7302596525f6758c3136a1; local blob 253f12d612061f05154ff15eab3b9a714263baf4
- CMakeLists.txt SHA256 3b5726e02f8d57967172761bad44d2f19cc815a9bcb44f19e0b84ad7166e3b8b; local blob 9414df8900fec73cc9dbf4f9ee175a9eb9113152
- GCC regression log SHA256 b1321f8108b92aef69c1b69663bcc535c8d9be759125d427b8bc45fc6c9bc97f
- Clang regression log SHA256 45e80a6160c8231c1bfed2e5e29fbf8edfe5039f3e01ee46ef92257758e3da1b
- Mutants normalized log SHA256 bad798fa97b5323b12b00f73193c5e1a82519874c11ff3920ed98143cc3c53e0
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
HOST_EXECUTION partial; C03, A08, A25/A28 remain open.


## EV-HOST-007 — Virtual Clock and simulator boundary (WP03.11/.08/.09 partial)
Parent `28002cd0b8b5b1e6b9a4c817a3f38e763f03cc46`. Same actual host compiler/flags as EV-HOST-006. Commands `cmake --build build06-gcc; ctest --test-dir build06-gcc -V; cmake --build build06-clang; ctest --test-dir build06-clang -V`. Acceptance: all 9 CTest groups on each compiler, 15 VirtualClock assertion groups and reservation integration, 14 compiler-backed guard fixtures (4 positive/10 negative), no sanitizer findings. Actual PASS 9/9 each, 7 TUs/12 observed edges per host guard. Monotonic and optional nonnegative Unix UTC microseconds; wall adjustment does not alter monotonic time or reservation expiry; advance overflow rejected without either clock changing. No real hardware clock or scheduling latency. Host-only simulator paths have explicit guard ownership, initially may include contracts; active firmware->simulator and simulator->platform edges rejected. Firmware 15 groups/32 edges unchanged. Does not cover inactive includes, target graph/link or other guard limits.
- virtual_clock.hpp SHA256 e94dca4ed7d8007b7963d6669fa8d11e074a1e3dfdc56513c383a5aa925a3888; local blob c7b40aca02240d0ebbab0ff55c7b79239f15594e
- virtual_clock_test.cpp SHA256 5913fef26b34c2a02bfa02b20b8a4ee59caab9f8f8e2a61920f52b278eeb9533; local blob 5ac9088eb22236b0995ff26fa876d2375c272748
- host_includes.py SHA256 1d3974afcb4f8fdfd3ac4deead87ac13eb9d0ffcc8051f24e963e8a626d9ecf3; local blob ec55a1a2f7d3587d16efc979775465169923088d
- test_host_includes.py SHA256 bcb77d814dec4f41fc110301c898c1d74c9e593f572d8435096caca9bed914a6; local blob 081a8c204c3abab90ad2af07c175503c77e5712f
- CMakeLists.txt SHA256 edeab204f9b46fb336808f74897464c5e3097137df60375bea867edb42e6c749; local blob a8f1afaccf5109d84ad732e22f7da33b21b40597
- GCC regression log SHA256 70f46c1f4a831ab7df01b45478d881f910a2c45477e7ae59374a9d102f3d58b2
- Clang regression log SHA256 0b2843792bcb55aca69f075d3717acd35b9b380154bad6b50b08980f464384fd
Host06 evidence ZIP (local source subset, raw logs, compile_commands and SHA256SUMS, 28 entries) SHA256 c63cbdfddcc79e634e8791c71779908c0058d802511c224cae7409043458c94d, attached in conversation, not uploaded to Git. HOST_EXECUTION partial, target compile/link and HIL NOT RUN, no product timing or gate closure.


## EV-HOST-008 — Light patch and requested-intent owner (WP03.03/.06 partial)
Input parent `cfc423abb9771fa4b5e4dfaed0a2d8badf314c66`. Linux x86_64, GCC 14.2.0, Clang 17.0.0, Node 22.16.0, same CMake/Ninja strict flags as EV-HOST-006. Commands from existing local subset: `cmake -S tests/unit -B build07-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++ -DLUMA_HOST_SANITIZERS=OFF; cmake -S tests/unit -B build07-clang -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DLUMA_HOST_SANITIZERS=ON; cmake --build build07-gcc; ctest --test-dir build07-gcc -V; cmake --build build07-clang; ctest --test-dir build07-clang -V; node tests/reference/operational_contract_models.js`. Acceptance: all 10 CTest groups each compiler, 27 assertion groups including 508 narrow-counter advances and 256 underlying power enum values, all 14 guard fixtures, no sanitizer diagnostics. Final actual PASS 10/10 per compiler; active guard 8 TUs/17 edges; operational HOST_MODEL 42/42. Initial version passed 10/10 too; counter review replaced reused saturated revision on terminal fault with reserved max sentinel, retested all. Four isolated source mutations compiled with g++ -std=c++20 -Os -fno-exceptions -fno-rtti, mutant include directory first: bypass freshness (expected/actual exit 3), bypass latch (13), remove zero-brightness OFF dominance (6), permit normal max fence (21). No mutants in production tree. Test with a full independent normal FIFO exercises a direct protect_off call, not actual queue scheduling or ISR priority. Power enum and RGB8 are internal subset, range validation before narrowing required. Logical requested state only; no actual authentication, resource/lease revalidation, frame-boundary or durable/TX/optical proof. No physical permission. Counter sentinel is internal implementation decision not wire schema; trusted unique epoch/owner construction required. R09/R10/R32/R33 not closed.
- light_patch.hpp SHA256 80915fe47a7067179d252d3650fe001ef7fd720ede2e5579f1dbc419c203f6d1; local blob d940d92ef10894ef3d7177cf54628a037421357d
- light_intent_owner.hpp SHA256 fd9d4b80c977fd2800978a9d74c26958ea55c1724c7beb779690f6b440f0e371; local blob b820641504fe1609086b93e33ee32e91b0fd591c
- light_intent_owner_test.cpp SHA256 6ac60cc379f9d229c6e1bfb414dfc39dbec0e0405326cf6a69b619e3c1ad33e2; local blob e9328436db416f6b5f7044665577a65c5f87da83
- CMakeLists.txt SHA256 9a659887b33b2cd68058852698f202a06459c0e0cfb28b7f82fbdef013aff8ea; local blob c0ea16a1bfbbe7d9f3648879477b2723bd934e95
- GCC final log SHA256 adcb68dd1227b3ca057165f1cdd2626dba468434cc0a91a833be6bd7a451af17
- Clang final log SHA256 41c70083b3c5dfb5767ff05b8e56497639154875fc269ac8fac998238123ce19
- initial GCC log SHA256 a61c54415b876989feb7eb25e4e2d322ea7f70983145733872b8fc2e3a70abf0
- initial Clang log SHA256 b89a08e63b8a7cfbc7ca6a6216ae04bfd7c4b50db26aed9ef6512ca533149fae
- mutants normalized outcomes SHA256 9ef19f40e4b69e3a0b15aee38ef58ab661fe61224429873c00200488978a498f
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
HOST_EXECUTION partial, remaining two static Node CLI checks NOT RUN, full target/CI/HIL and product qualification NOT RUN.


## EV-HOST-009 — TX lease metadata and completion quarantine (WP03.05/.11 partial)
Parent `965c5f68691504a95fa138cac51ca7482a0ebd87`. Same Linux x86_64 GCC/Clang/CMake configuration and flags as EV-HOST-008. Commands `cmake --build build07-gcc; ctest --test-dir build07-gcc -V; cmake --build build07-clang; ctest --test-dir build07-clang -V`. Acceptance: 11/11 CTest groups each compiler, 16 TX lease assertion groups incl. 255 sequence allocations, 14 architecture fixtures, no sanitizer diagnostics. Actual all PASS, 9 TUs/18 active edges each. Four isolated GCC mutants (same command shape as EV-HOST-008): timeout frees slot (expected/actual exit 7); late completion frees quarantine (8); fault frees slot (12); sequence limit bypass (16). All exact exits, no mutants in committed source. Metadata only, single owner, unique epoch/slot pair supplied externally; positive completion or quiescence ACK must be genuinely verified by driver owner, no proof from method invocation. No physical buffer, ISR, hardware driver, optical claim, deadline, or actual Virtual LED. R33 and A02/A25 remain open.
- tx_lease.hpp SHA256 fd944f21c8e11d646e1b7429e1114027f690082da4ea6756c00e476b97db2ca1; local blob 73b903fe2123da11c364241018ff8722a29b6291
- tx_lease_test.cpp SHA256 4103a11a051bd4be9e2a2d823e7c5f8f47f1fb4ca10b8a440769e24a9d7709ec; local blob 86c6aab0fae14a9d37dcbf266b669a2881fc2ac5
- CMakeLists.txt SHA256 7b593df0c5f4e12980b5f681cffd8723edd9a034552b3ca0615890adbc8ebf9b; local blob 19979194dad49a20fd75a13fb10ae4c338a3a9db
- GCC final log SHA256 7e2c8e9a028cfe7febca35fac31f4e7bd2ae48dce8912d8cc5b928d55688cf4f
- Clang final log SHA256 41088efd556b56ba5ac77444050ea1e7440133f1923089a000039774dca1f699
- TX mutant normalized log SHA256 edd566bf233f407f2c4463753c1ce9b588f801cd5e67b745f21d5dc0ce5d9b19
Host07 evidence ZIP (local source subset, raw logs, compile_commands and SHA256SUMS, 36 entries) SHA256 3fc9616ce5412991e4528529b027ca430459d2f5f5fee6c126b17ec6f95397de; attached in conversation, not committed as binary. Archive integrity and individual entry hashes verified locally. HOST_EXECUTION only; target compile/link, CI and HIL NOT RUN.


## EV-HOST-010 — Virtual LED owned-buffer adapter and repeatable fault tests (WP03.11/.05/.15 partial)
Input parent `c870425d629ffdb9a4f86932c1478fbd5db1960b`; 24 preexisting local source/test/policy files checked against GitHub blob identities (24/24). Environment Linux x86_64, GCC 14.2.0, Clang 17.0.0, CMake 3.31.6, Ninja, Python 3.13.5, Node 22.16.0. Final evidence captured 2026-12-13 UTC. Commands from pinned local source subset:
```sh
cmake -S tests/unit -B build08-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake -S tests/unit -B build08-clang -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DLUMA_HOST_SANITIZERS=ON
cmake --build build08-gcc
ctest --test-dir build08-gcc -V
cmake --build build08-clang
ctest --test-dir build08-clang -V
node tests/reference/operational_contract_models.js
```
Threshold: all 13 CTest groups pass per compiler, 15 VirtualLed assertion groups and 4 scale checks (30/150/300/1000 pixels, total 1480) with exact copied pixel values, all 4 isolated mutants compile and fail at expected test exit (lost copy 6, deadline equality bypass 8, drop accepted 11, stale token bypass 7); no ASan/UBSan diagnostics in instrumented positive tests. Mutation CTest uses each actual compiler, strict C++20 flags, temporary include overlay and timeout; mutants not production files and not sanitizer-instrumented. Observed PASS 13/13 each, guard 10 TUs/21 observed edges and 14 fixtures each, Node 42/42 HOST_MODEL PASS. Deadline equality and delayed polling fail closed; host adapter uses same TxLease, one owned staging array and separate historical record; caller memory can change after submit without changing completed record. Fault/drop/late token/overflow/invalid input/capacity/explicit simulated recovery tested. Historical last success is not current physical state. One instance per unique epoch, clock must outlive adapter; no async worker or real DMA. No full checkout or remaining two static Node CLI runs; target SDK/compilers absent from PATH; HIL/CI/physical ACK NOT RUN.
- virtual_led.hpp SHA256 800902ff29af8c2e1f334bf32e0a256b38e55c183e4b3c81aa648e2d462edc7b; local Git blob 3118a644c72902816ca27810d576053bf959a949
- virtual_led_test.cpp SHA256 0fc1ca4445c217d2f2320a4a8c52da642a3f57adf829850b0d7f05abedf6ab60; local Git blob 4c70a50309b2442422082a5b8f7a0993503c50bc
- test_virtual_led_mutants.py SHA256 56eae24ea7d875c62ac3d282a088729826657f6dea67b1389df09e4f9c43f1f6; local Git blob f6e1487f8688bd8c256e482f879149fac258b3fa
- CMakeLists.txt SHA256 4d6eed5d97708d885cdfa9bd31443d7c60cf5815390c912fb2207f7efdb7a25f; local Git blob 9e85c913e9789dfaf01c448e91329ea728b81451
- GCC final log SHA256 d560a17aa7b459a01abe594973064d93154afcc51375dcdfc62e84763e71cce7
- Clang final log SHA256 b4fee7d9982aebfaa6ce8fbce72e5af60598c7634afa61990baf7c3373101fa6
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host08 evidence ZIP (35 entries, source subset, raw terminal logs, compile commands, SHA256 manifest) SHA256 e9d8452e73ac6ce6e06a024771c57782530cc3656e1f5f9c41c4515f305fa76b; attached in conversation, integrity and individual file hashes verified locally.
HOST_EXECUTION partial; A02/A25/A28, C03, actual resource measurement and both targets remain open.


## EV-HOST-011 — Prepared logical light scene and live intent fence (WP03.03/.06/.15 partial)
Input parent `cf43c4103a06b0619540fc8451c55f8d33efb551`. Linux x86_64, GCC 14.2.0, Clang 17.0.0, Node 22.16.0, CMake 3.31.6, Ninja, Python, existing strict host C++20 flags. Local source subset: pre-change CMake, intent owner, TxLease, VirtualLed and operational-model blob identities compared with pinned recorded IDs. Commands:
```sh
cmake -S tests/unit -B build09-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake -S tests/unit -B build09-clang -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DLUMA_HOST_SANITIZERS=ON
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 2
ctest --test-dir build09-clang -V -j 2
node tests/reference/operational_contract_models.js
```
Observed final PASS 15/15 CTest each, scene preparation oracle 130560 combinations and 23 further assertion groups (incl. narrow counter exhaustion); three compiler-built temporary mutants rejected with exact exits (brightness cap 1, same-stamp color mismatch 6, old fence render 14). Existing VirtualLed mutations and architecture fixtures also pass; host guard 11 TUs/25 observed edges each. No sanitizer diagnostics in Clang positive tests; mutants strict flags but not instrumented. Node HOST_MODEL 42/42. Initial design accepted caller-supplied current snapshot; replaced with direct live intent-owner reference, deleted rvalue construction and verified regression. One owner task only; bound intent owner must outlive scene owner. Source request stamp is not applied revision; effective logical brightness not measured power. Resource/auth/scheduler/frame boundary actual execution, effect registry, scene lease, TX/durable/optical evidence, target compile/link, CI/HIL NOT RUN. Prior logical scene may be retained during ordinary revisions but only while safety gates and resource ownership remain valid in future integration; returned value is not physical output or permission. No nominal/physical gate closed.
- light_scene_owner.hpp SHA256 440677b9cfdab473bc3de9aaff4da6e1cff8bc61fc1bdb1abb71a4ab4035ac66; local Git blob cf23015a4bec5acbf23754cc5dbcaf2cc76085d0
- light_scene_owner_test.cpp SHA256 bb3230f5b63f5d88e98faab90dc385c0666feb1508f966e55605a5318cbbb7cb; local Git blob cfc24c8210ea3b2ae627ca57bd79b7d7c6de18f1
- test_light_scene_mutants.py SHA256 77ab766e2eef65abc5644d7f77f8426ff3a8ef108435f13cd875e048f34c2983; local Git blob d38cb9298d7965314e01142c9303cb50c1334c65
- CMakeLists.txt SHA256 99e44078be0706cb296277fa69df8c45f1873d0d392ecddefc2334e6730d8dfb; local Git blob cd2e95fba945b857ece347424c3b0afdf1788d6f
- GCC final log SHA256 5a98e9190d3f0fc7266dcbeca4e837a74709fdeb62a1c13bdfb101f9a4a5d540
- Clang final log SHA256 4394fed9188fe5e753d596b61599191a1439883ad13bfa4057f7a62d36997b8f
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host09 evidence ZIP (46 entries, source subset, raw logs, compile commands, SHA256SUMS) SHA256 d8435d54e6c1f1614c2ec46d718739a892acff3b3845d644962b5929d7e0d07b; archive integrity and entry hashes verified locally; attached in conversation.
Direct Git DNS FAIL; ESP-IDF and cross compilers not found on PATH; remaining two static Node CLI checks NOT RUN. HOST_EXECUTION partial; no target/product qualification.


## EV-HOST-012 — Storage record codec and virtual byte-write interruption (WP03.05/.13/.15 partial)
Input parent `a31c6d918c13659469f8241c7419c919c20f26de`; local pre-change CMake Git blob cd2e95fba945b857ece347424c3b0afdf1788d6f matches remote; reused host source subset, not full clone. Linux x86_64, GCC 14.2.0, Clang 17.0.0, Node 22.16.0, existing strict C++20 CMake/Ninja configs (Clang ASan/UBSan). Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 2
ctest --test-dir build09-clang -V -j 2
node tests/reference/operational_contract_models.js
```
Observed 17/17 CTest each; 55 interruption boundaries on 32-byte payload capacity (54 writes incl marker invalidate and final commit), 416 single-bit corruptions in header/padded payload/CRC, known CRC32 vector compile-time 0xcbf43926, invalid capacity and schema, duplicate generation, empty recovery, exhaustion, staged corruption and deterministic retry. Four isolated compiler-built mutants reject at exact codes 18/9/11/13 on both compilers; initial early-marker mutant rejected later at exit 7 rather than predicted 5, added specific marker probe assertion 18 and reran both. Threshold all tests and exact mutant exits PASS; no sanitizer diagnostics in instrumented positives. Node 42/42 HOST_MODEL, architecture guard 12 TUs/28 observed edges, 14 guard fixtures. Host byte writes assumed individually atomic; zero marker treated inactive (multi-bit corruption to zero can look inactive), CRC not authentication, no erase/sector/cache-off/NVS/LittleFS/real reboot guarantee. No OTA selector/image validity, migration, protected-generation reclamation or actual hardware operations. Caller must authorize inactive-slot recycling; encode requires nonaliasing output/payload. Reference envelope is not frozen production schema. Target builds/CI/HIL and remaining two static Node CLI checks NOT RUN; direct Git DNS FAIL.
- storage_record.hpp SHA256 b403ed2b07eaf9c1230dc4fa0af377318e2820fb70091337a7a2c82e9f6067b9; Git blob e43c08c8c232ee9b3ba0adacbfa5183cbda2144c
- virtual_storage.hpp SHA256 f6b3c6cffd99d55e30dca283d8eb1bca7bd46e983e6b549ceb1c8b2b96c8b42d; Git blob d3ba742ca84dbb4854212b75687d5a1eea17fffc
- virtual_storage_test.cpp SHA256 c021e7e5ace3d6f0a263f0999a78acb960f3a264b38529cb64a83e05558eee6f; Git blob 74d573bb3dc07d9890fbcf1dbb3cbc8742f3769c
- test_virtual_storage_mutants.py SHA256 f6c512355993bdf37174babfd965f70c5c85931074fc91456605b6bcde135924; Git blob 701cfbd06b9aa7d80af700dfab4e1d823be9d2ad
- CMakeLists.txt SHA256 2a81238a2174595fc78e1e75d0e6e74ad3b36ec20d3410ba70bc380cf5ec3f99; Git blob 081559485dd762a7deb8fb3de60944e95e3c789a
- GCC build log SHA256 b43a75f0b32121a9a2717fbbe1f86e61529f34a462d847cd442a4eec7a7aacdb
- Clang build log SHA256 bd3a1028bdfcb41f155e10e5ef60a5afcf04f0a40c470ce898c8bdeee9605e22
- GCC test log SHA256 a2c370e3ccd9d6ca4aba5aa45a9254e12bf4732f9aed81acf3be741a95f8ce56
- Clang test log SHA256 e0dce40ccd2ca88cf69f24edd0c2c3f532db2587b3dc87d9916cbf196196f6d9
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host10 ZIP 42 entries, SHA256 c2c9b58fcc36373a7cce88a4e74a7186bcfb910261a6c20c47548cf113dc6c09; source subset/logs/compile commands/SHA256SUMS; archive and manifest verified locally.
HOST_EXECUTION partial only, no product qualification.


## EV-HOST-013 — Synthetic microphone and integer level features (WP03.05/.12/.15 partial)
Parent `f00f75e1322790da7b8e96abb2ec4d71f790e371`; local pre-change tests/unit/CMakeLists.txt blob 081559485dd762a7deb8fb3de60944e95e3c789a matched recorded remote, reused source subset (not full checkout). Linux x86_64, GCC 14.2.0, Clang 17.0.0, CMake 3.31.6, Python 3.13.5, Node 22.16.0, Git 2.47.3. Existing strict C++20 host configurations, Clang ASan/UBSan. Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 2
ctest --test-dir build09-clang -V -j 2
node tests/reference/operational_contract_models.js
```
Initial GCC 18/18. Strengthened live eligibility to expire at next hop even without another capture call; added automatic mutation fixture. Final both 19/19 CTest, no sanitizer diagnostics in positives, 65536 signed constant sample values (including -32768) + 19 assertion groups; exact silence/impulse, square wave, sample indexes and ceil deadlines 10667/21334/32000 us, freshness, explicit local grants, mute/gap/late hop and overflow stop. Five strict compiler-built isolated mutants rejected at expected exits 1/7/11/15/16 (no grant, stale equality, epoch reuse, missed-hop equality, peak bound); not sanitizer-instrumented. Guard 13 TUs/33 observed edges + 14 fixtures; Node HOST_MODEL 42/42. Threshold all groups pass and mutations exact exits. 24k/256 int16 local block is candidate; levels floor sqrt(mean(square)) magnitude 0..32768, bounded sum and max 16 integer sqrt steps; no FFT/bands/DC filter/gain or measured DSP latency. VirtualMic host-only one owner, clock outlives object, no real consent/auth or DMA stop; eligibility check required immediately before local use; retained caller PCM not erased by mute, no physical zeroization or cross-task publication claim. No new network/log/storage path. Same-instance epoch strictly increases; global issuer/boot uniqueness pending. Direct git DNS FAIL; ESP-IDF/cross compilers not found on PATH. Full checkout, two remaining static Node CLI checks, both target builds/CI/HIL NOT RUN. R05/R06 open; A04/A05/A06 not closed.
- audio_block.hpp SHA256 c8071f8a50e7ff32f7820776d03bbaecab0aaa388d4b3515bffed41323593a41; blob 03ccf01c3e00372fe43b456730ddb6f9c34d0732
- audio_levels.hpp SHA256 66fa6dc8d0b26f7ee5ab270c81934ee686fec3d87a515e8e0d559808e1334256; blob ddfaa446367616b91615344090d8c569fad9813b
- virtual_microphone.hpp SHA256 b2b3ce4c2ba335f4401401e2a58d203ee0c44115f553e9df46743b5ee33a6544; blob ed12414735b21add64510255a48e88f3d856c3e0
- virtual_microphone_test.cpp SHA256 446eca70b68e74f905060792d8c6043ae381652fd70e2f07bb4f2892dfd4db12; blob 21f850b15548360d9a8361c7b28f1e0e4d1fde66
- test_virtual_microphone_mutants.py SHA256 c81378f4d7b663749da8f95890f23d4fd271be43c22fd7905910e12dc1dcde7e; blob 7cc95ad9852148ed483df9e36f70bca7185008d8
- CMakeLists.txt SHA256 639662910ced59ccaafe36c5c2e29d311e5a41392b8cd1dde2e33558c6fd69d3; blob 869b1e9461fff1d384805b23832e65fe60c5e0d5
- GCC build/test SHA256 603f5d2a820093ad4440e67bf41a9d8cc0c268b0abfc506ca07457d4f40b735d / 97eec65f465e9a5e949ea17c0c479c4bf7d1d3c99d9b95cc3ac7c611fcfca69c
- Clang build/test SHA256 5b57e67aa20d4bce14bc89649dbcb5c86e9afb08744efe0f59cbac4a60ac942f / 78184ce04259e2f52bbc3d6093eb9a7e07e8044317b106cd8b2abcc5bed273fa
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host11 ZIP (47 entries source subset, logs, compile commands, SHA256SUMS) SHA256 3a8ccbb97629a31094706e6659fc79ebe4af66b7f43b05f4999648d6341c6ea8; archive and exact entry bytes verified locally.
HOST_EXECUTION partial, no product qualification or gate closure.


## EV-HOST-014 — Bounded synthetic network delivery (WP03.13/.15 partial)
Parent `95d08940574f5bcc94514af32bc56356225c2933`. Reused local source subset; pre-change CMake Git blob 869b1e9461fff1d384805b23832e65fe60c5e0d5 matches pinned remote; local intent owner, VirtualClock, dependency policy and operational-model blobs match previous recorded identities. Linux x86_64, GCC 14.2.0, Clang 17.0.0, CMake 3.31.6, Ninja 1.12.1, Python 3.13.5, Node 22.16.0, Git 2.47.3. Existing strict C++20 CMake builds with Clang ASan/UBSan enabled. Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 2
ctest --test-dir build09-clang -V -j 2
node tests/reference/operational_contract_models.js
```
Initial new GCC test PASS; final both 21/21 CTest, 17 assertion groups plus 10000 flood cycles (capacity 2, payload bound 4 in fixture), six isolated compiler-built mutants exact exits 3/4/6/9/10/12 (readiness, retained, queue full, TTL equality, dropped packet, epoch reuse). No ASan/UBSan diagnostics in instrumented positive tests; mutants strict flags without sanitizers. Guard 14 TUs/39 observed edges + 14 fixtures each; Node 42/42 HOST_MODEL. Local delay/TTL monotonic checked addition, copied owned payload, FIFO head-of-line behavior, expiry/drop consumes only head, failure preserves caller output, disconnect clears pending messages, old connection epoch rejected. Synthetic readiness bits are not actual SUBACK/PUBACK; local TTL not proof of wire-age, visible retain flag only, duplicate metadata not authentication/dedup. Fixture exercises real LightIntentOwner A/B/A and old OFF fence after protection; test harness is not production gateway. No sockets, secrets, PCM streaming, real broker/HA/TLS/ACL, fragmentation, outbox or production scheduler. Host-only storage size not a firmware budget. Direct Git DNS FAIL and SDK/cross tools not on PATH; other two static Node CLI tests, both targets/CI/HIL NOT RUN. Threshold all groups and exact mutation exits pass; no gate closure.
- virtual_network.hpp SHA256 5a963e9f02ee6ebc6801f0e4953384bc7754d27002e75f02190788879d7b0821; blob 44e993e4eecaf45c59ef64cd0f0b5ad113943b14
- virtual_network_test.cpp SHA256 e6de427acbf6e227c32fcb8b5d8f641f1b943e17ed015ae182d13bc75a764560; blob e6c92074b8fdc917d74d2d1ca8474323030f34ee
- test_virtual_network_mutants.py SHA256 265d1573f018201f3928460317b97f8999dcb7fa76a4e2a84c62cf3f4cdbc2ab; blob eb309671c07df3990f7427e9db7185093904876f
- CMakeLists.txt SHA256 407e8f6f6da3509f4ade3369747c2378e53ee4a3aa6dd9db160e835d686f546c; blob 4471e497b4107c33d93367f4ce7069a5d702863c
- GCC build/test SHA256 afdc09cf5a386d571166cea8d89b998a5cb5e209ddab1b944450f11204018a76 / d40ea0bba18d3f1e6379c4c41ac332aa771ad54e6cbe363c265bd938b97c6ba9
- Clang build/test SHA256 a088d92b2fde06529cd6d5763294ebf1223efbe341d2ac87c8727601d4a4f9ae / 8c04ad56ad186619385066b6d166c893b8994467b539eb973166c9c37fc85243
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host12 ZIP 51 entries, SHA256 7f59cbb992fe4f4a19ffc0dec4760359e409672e5c14cf2dfe2de9965ed26560; source subset, compile commands, logs and manifest; archive and entry hashes verified locally.
HOST_EXECUTION partial; R07/R09/R10/R29/R32 remain open.


## EV-HOST-015 — Fixed aligned byte pool and deterministic allocation checkpoints (WP03.04/.07/.12/.15 partial)
Parent `89caf14f8207b6d50bb50b2b07454e7aebbaa6d5`. Linux x86_64, reused strict C++20 host CMake/Ninja configuration, GCC 14.2.0, Clang 17.0.0 with LUMA_HOST_SANITIZERS=ON. Pre-change CMake, ReservationLedger, VirtualNetwork, dependency-policy Git blobs matched previously verified identities. Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 2
ctest --test-dir build09-clang -V -j 2
node tests/reference/operational_contract_models.js
```
Final actual 23/23 CTest each, no sanitizer diagnostics in instrumented positive tests. 24 assertion groups, 255 uint8 sequence allocations and exhaustion, 72 explicitly instrumented preparation checkpoints (8 actual one-shot failures, one for each N=1..8; N=0 disabled). Old committed value and credits preserved with simultaneous old/new reservation; rollback explicit after synthetic failure. Fixed 5-byte payload block has sizeof 8 and alignof 4 in host fixture; charge actual aligned block size, not metadata or total static object footprint. Five isolated compiler-built mutants require exits 1/2/7/24/23 (unaligned credit, staged read, lost copy, stale read, missing fault). All exact exits PASS on both compilers, mutants not sanitizer instrumented. Guard 15 TUs/43 observed edges per compiler and existing 14 fixtures; Node HOST_MODEL 42/42. Initial GCC pool test passed; additional input-copy and stale-read assertions added then full regressions. No raw borrow escapes. Explicit expiry retains credits until cancel; no async driver ownership or physical quiescence claim. Copy-only pool is not DMA allocator, zeroization guarantee, measured target resource admission or a general fail-nth-malloc interceptor. Pool incarnation/monotonic time supplied by trusted caller; global uniqueness and scheduler integration pending. SDK absent from PATH, full checkout and other two static Node CLI tests, target builds/CI/HIL NOT RUN.
- fixed_byte_pool.hpp SHA256 f7527b8f70d872e6ad6ebe6267a40b1e0e3bae2e08cc44771deaa952b0d7d5a1; blob 07e01013ff7b663fdf9a8581c2d7cbb616a444c7
- allocation_fault.hpp SHA256 0c3cb5a01f315ced4f3d34da6eaa6fe718d3191cc9a9948af768dde5a7df4a06; blob cc14ac44fbcb2c9ee08c06e99364f0aee0c57ee8
- fixed_byte_pool_test.cpp SHA256 8cd9741121d385fff00992b609e87ae6d2e4a8f90f48723ac8ad369a9563419d; blob d259b2d822efca281f3189d66f19c6f05a5cfa50
- test_fixed_byte_pool_mutants.py SHA256 2b31a9bad17385b69e095e8412acebdcf1a33af1214ef4bf3bf74c5a9c91d2df; blob e521d21c5cbf81cfe506be58bcdb0a14266b114d
- CMakeLists.txt SHA256 cc81047b40a1edeb95214d267ae9cfac5de94d9bd655274c9f5b6cf5dff1ab6f; blob bf590e24a59e7c2015f79413cf2020ffa7a30961
- GCC build/test SHA256 e3db6076190f3131a2ec013c2b6dae1069a3646fd8c3be70b44a830a5bb690d1 / 1043ea34d63782761a06244210db4120de03103d00d6984dd76902c8ca64c89b
- Clang build/test SHA256 92a76a7a420c2fb34076076f664905f64eaf3787442b8696f161a89e31c4a2b8 / cb71f646409cba1d4f187dd4de58b7be12ae082893c61d87ff5ef96f2537db87
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
HOST_EXECUTION partial; no product gate closure.


## EV-HOST-016 — Applied revision and copied frame/TX correlation (WP03.05/.06/.15, WP06.04 partial)
Parent `943a475864866c7dd55a453cf2f557c8d8ff7a2d`. Linux x86_64, GCC 14.2.0, Clang 17.0.0, reused strict C++20 host CMake/Ninja builds with LUMA_HOST_SANITIZERS=ON in Clang. Previous archive manifest and 46 local source entries matched; pre-change CMake Git blob bf590e24a59e7c2015f79413cf2020ffa7a30961. Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 2
ctest --test-dir build09-clang -V -j 2
node tests/reference/operational_contract_models.js
```
25/25 CTest on each compiler, 18 assertion groups and 255 uint8 applied revisions plus exhaustion, five isolated compiler-built mutants exact exits 3/18/5/8/17 (applied revision equality, OFF fence equality, pixel copy, in-flight evidence, exhaustion veto). No sanitizer diagnostics in instrumented positives; mutation binaries strict flags without instrumentation. Guard 16 TUs/48 observed edges; Node HOST_MODEL 42/42. Initial GCC frame test passed, additional direct OFF fence equality fixture added and full regressions passed. Same request stamp with changed effective brightness receives new applied revision; identical commit no-op; exhaustion rejects and latches scene eligibility veto, not proof of physical OFF. FrameSlot owns bounded RGB8 copy, never exports a borrowed pointer, exact supplied live key required for copy/submit/query; completion remains historical even after veto, timeout or failure quarantines until trusted external quiescence. Scheduler must provide fresh eligible key and independently revalidate authorization, power and resource lease; no real driver, DMA, concurrency, blackout, optical, durable or real-time evidence. Separate applied revision is local to unique scene owner/runtime epoch; no wire schema frozen. Previously prepared values can still be submitted to logical scene owner only with required external fresh resource/power admission, not proof by request stamp. Direct Git DNS FAIL; other two static Node CLI and both target/CI/HIL NOT RUN.
- light_scene_owner.hpp SHA256 6bbbb11d834efc099f72eb056fc9d50910ebc5858658536976c8ec81b2b6c896; blob 4c6ce5b8bb376025abb197a84564864bb3b36ed2
- frame_slot.hpp SHA256 f9e6f32232c5ddf0cb6217be9726cb708cd661ae27f510313a46ddebf972f4f5; blob 13c7f423243981ac9e979f882508982e80fc7dcd
- frame_slot_test.cpp SHA256 407a1b316db566fea28f30b1aeb9cd39cd439252605ce4258654c87aab1c6505; blob 3ea4025138ebf3eab044f36a9c108572ec9fdd29
- test_frame_slot_mutants.py SHA256 8d44f7604ce69f91df8d92eeb87e948439f7c77de07f16305e38e78c0ff16ae1; blob 3a6e1408cafa1f578c144c6b9c8614cb9ada5a7f
- CMakeLists.txt SHA256 081cc707e4f8f1c36df9a756c0e1346861e283d2b9a47ac2bd64f6fcf72aa3de; blob 073eb9be2c6253889e4a2c978905caacee7837c3
- GCC build/test SHA256 2b3446d889d6a9c1740357afcd20d6a488e8556cbab40ff73ea6846a49458932 / 5d8df3b8df037ae576473538859c1708b2b2e1c9702a99d7a4fc03573e6c61cb
- Clang build/test SHA256 11bb6f9454882be774a63b758f7539c49f7dab2cb8f545bcc9d9c358cf75eded / 29ad62156b2500ac96bdd89431df5665fdc05a0dbbfbfd105bdfd660f0b8232b
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host14 ZIP 60 entries, SHA256 f0e7f91bcdc92205522868859c3c41bee251ce11e2cf3e5a83e944b75ff76cc5; source subset, commands, raw logs and SHA256 manifest; archive and entry bytes verified locally.
HOST_EXECUTION partial; no gate closure.


## EV-HOST-017 — Synthetic reference board identity and observation freshness (WP03.02/.15 partial)
Parent `67e1d980f81d3a4abe92fd24b26eabf9bec054d5`. Previous Host14 ZIP SHA256 and manifest verified; 49 local source entries byte-identical to that archive, baseline CMake blob 073eb9be2c6253889e4a2c978905caacee7837c3 and DeviceCapabilities blob 9e225e39b63400197f8a2d00a6b62e1f9bb6d4e9. Hardware inventory source REFERENCE_HARDWARE.json blob 86cb98e1a02d54fb883c6b6fbc3f623b2f28d067. Reused strict C++20 host CMake configurations GCC 14.2.0 and Clang 17.0.0 ASan/UBSan. Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 3
ctest --test-dir build09-clang -V -j 3
# Full runs launched concurrently; tool timeout interrupted before final group.
ctest --test-dir build09-gcc -V -R '^virtual_board_mutants$'
ctest --test-dir build09-clang -V -R '^virtual_board_mutants$'
node tests/reference/operational_contract_models.js
```
Each full run recorded 26 unique PASS entries before interruption, missing only virtual_board_mutants; separate CTest invocations returned 0 and 1/1 PASS on each compiler (4.84s/5.14s), giving 27/27 distinct groups across runs, not an uninterrupted full-run PASS. No sanitizer diagnostics in completed instrumented positive tests; mutants strict flags but not instrumented. 33 assertion groups, 512 tested uint8 GPIO request values across two profiles, six isolated mutants exact exits 2/4/7/9/10/12 (wrong target, revision, epoch reuse, GPIO veto, expired observation, invalid observation retains old). First mutant harness anchor had extra trailing space and failed before compilation; corrected anchor and verified all six. Guard 17 TUs/51 observed edges and 14 fixtures; Node HOST_MODEL 42/42. Exact synthetic revision 3.1/1.1 and 4MiB/profile/target match; no hardware identity or OTA manifest attestation. Every attempted probe invalidates old caps/sample; newer failed epoch consumed, same-object epoch nonwrapping and owner supplied; structural observation validation via DeviceCapabilities, receipt timestamp from VirtualClock, caller supplies maximum age, invalid sample clears old observation. No true sample provenance or real heap allocation/admission. Both profiles intentionally never authorize GPIO; tests do not imply physical pins exist or are electrically safe. B03 and WP05 physical evidence remain open, no new pin mapping or target profile qualification. Both targets/CI/HIL and remaining two static Node CLI checks NOT RUN; SDK not found on PATH.
- virtual_board.hpp SHA256 517f159f77714b01d54cb411af11ac4327cd07f4fcd375f895dcc98971a0324f; Git blob dc2dc5b40a1fe686616db7a3755129813a7b593e
- virtual_board_test.cpp SHA256 3a1838da4f4f1227e59f0a3b295b97404425a9e285a749ed4d1fb149ee3b67c5; Git blob 9e21459d861707ca7ab6b30fbce1f186ce7aec9e
- test_virtual_board_mutants.py SHA256 2dd05e1ef64ce9dd3d86853511aa8c9df9e9413cc18770bb71b559358ba3a86b; Git blob 4f50b1fb280ea2a0757d5871e9ddd080b6a4c75b
- CMakeLists.txt SHA256 fcc9aba8f78cdaa17f59cc5ba196624210db83b454640f93fbb2b09267405ea2; Git blob c040093e810e3fe4fa6e413071330cefe56ae9b6
- GCC build/interrupted regression/missing group SHA256 58288b9f43b7e32f473ae30ad5d7c2eb85e52bb9f634c95c9efc7656830a5fa7 / e8a815b9e33c0d427c7e5ce3b49aaf45f4928b1de355df0b287fa02940a03152 / 8bfa94d130a42eaa9da09329d1e943e0f0eca2afe6c1f9840a4d0720ba61391e
- Clang build/interrupted regression/missing group SHA256 aedd93316863461c693d921e7f7674a33f963ec55afb5b26a1fe57b8bf2ae66f / d1f1814f165cd254703c965e0e2e91e50305d6eaa00c249dcf49928e915e2fcf / 1d41186181207e1de479c67c554375de8897e51b82912b1eb4d4db1f7fb833c8
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host15 ZIP 65 entries, SHA256 a5c3b24ab81143a5b04a2b4bd0948a37cda531bcc55261fa94f30358b345db75; archive and entry hashes verified locally.
HOST_EXECUTION partial; no acceptance gate closure.


## EV-HOST-018 — Compile-time reference registry and 1D geometry (WP03.14/.15, WP06.14/.15 partial)
Parent `8bc3294e0effccb10d4c665390205e099bfb1f61`. Previous Host15 archive SHA256 matched; all 52 prior source entries verified against local bytes (CMake baseline blob c040093e810e3fe4fa6e413071330cefe56ae9b6 verified before editing). Linux x86_64, GCC 14.2.0, Clang 17.0.0 with ASan/UBSan, reused strict C++20 host CMake configs. Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 6
ctest --test-dir build09-clang -V -j 6
node tests/reference/operational_contract_models.js
./build09-gcc/registry_test --metadata
./build09-clang/registry_test --metadata
```
Observed: uninterrupted GCC 29/29 (13.96 s) and Clang 29/29 (16.90 s), actual exit 0, 18 TUs/53 observed edges each, 14 guard fixtures. No sanitizer diagnostic in instrumented positives. Node operational HOST_MODEL 42/42. Registry tests: 41 stepped range cases, 256 geometry enum values (only strip accepted), 14 further assertion groups. Five isolated strict-flag compiler mutants exact exit 3/4/6/7/8; duplicate-ID catalog specifically rejected at required static assertion on both compilers. Metadata emitted twice per compiler and matched parsed golden, GCC/Clang JSON byte-identical. Mutants not sanitizer instrumented. Fixture-only two descriptors, provisional bounds 128 effects/8 int32 parameters/32-character lowercase ASCII tokens, positive versions/minimum pixels and range/step/default validation. Input int64 checked before narrowing, subtraction safe after bounds, request data borrowed only during validation, values returned by copy. Caller must supply fully validated wide wire numbers and actual admitted capacity; no complete JSON parser, typed noninteger schema, effect execution, migration, generated production UI/HA catalog or measured device limits. Resource cost fields declarative, not measured or admitted by validator. No target firmware/HIL, real SDK or CI. Direct Git DNS FAIL, idf.py and cross compilers absent on PATH.
- geometry.hpp SHA256 17d9610dfdedfe7e31699207787a69f83f80e58ee20c0595c41f04da0c08d1c4; blob 9ead96c9fbafaf09bb4fdeac6f1aae0f7f7e3826
- registry.hpp SHA256 97cd9bce7a48286ca2aa3bebfc1d2f8fd4b0f75bb44101c79b7f1dade47931f6; blob 58f3f15710c5deb72340c7ef9232d04f6ef5830f
- registry_test.cpp SHA256 a4ad9eebe65d590168b0f3aeac4d78bb64099fdc88f950a2d466121808784664; blob 4360b049a7da93fa53207e6659088fc72f248349
- test_registry_fixtures.py SHA256 8d672e38d33944d2322df7f5be929a4cbf77d66f5bd71d04fc17117ad64978a1; blob 1d2b533e9a42062f430428a7096e3461f146d4f4
- CMakeLists.txt SHA256 d2f372ac29fb37d5f5902fae15033e899cc7c0bd3a1883ae7b85a7a1578d4051; blob f52ca467ed10938869baf980e06e177f627aa695
- GCC build/full SHA256 50c3e7e0d7c14a450f2cfcdbb9e4933a0c44a3aa58d85cb0dc82534350e4cd0f / 0cace942338cbc2678e4b8637d2e0300dea258e90eb11d7eff3da9f6180eb9e0
- Clang build/full SHA256 ec8e1243a38b44e9a3a8ed27b819f231ee951f6e0381c66424901ff29d86f02f / 16b7fdb261565e69ee5c3377d203dd56cca15ae3d8c9bde39f0e1e2494512e1a
- Both metadata SHA256 46fb2a49d8eba950a54cb3087a14d5250661e52fe625e3b7ccde7867c0d72021
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host16 ZIP: 69 entries, 56 source entries, 87002 bytes, SHA256 138325ebf78488f1add7ef6ad59bc0e4b39ed61501fa0f478b23694987f64e7e; archive and exact entries verified locally.
HOST_EXECUTION partial, no product gate closure.

## EV-REF-005 — Current pinned static reference re-execution
At parent `8bc3294e0effccb10d4c665390205e099bfb1f61` fetched actual JS source and all required input texts by GitHub connector, executed both scripts in V8 using in-memory node:fs/path shims, capturing JSON stdout. NOT a Node CLI or full checkout. Actual result: Decision Consistency PASS: 92 research, 51 features/scores, phase counts P0 21/P1 12/P2 7/P3 1/X10, 30 acceptance, 38 risk, 11 effect, 34 HA, 123 gate references, 15 dependency groups/32 edges, 3 cycle fixtures, 7 partitions, slot 1835008/signed target 1559756, 2 discovery examples, 8 negative fixtures rejected with expected reasons. Work Plan Consistency PASS: 16 packages, 13 core, 31 core edges/35 total, 225 tasks, all 51 features/30 gates/38 risks, DAG true, all 10 exact negative fixtures rejected. Expected no count change, all negative reasons matched; actual Node CLI for these two remains NOT RUN. No task/gate closed. Input blob identities:
- tests/reference/decision_consistency.js 9c39fb5f2448efd8e2c52b0403e060467c14191d
- tests/reference/work_plan_consistency.js 4622bc3c60cbed266e9614ab0d431be6eff13213
- docs/research/DUAL_RESEARCH_AUDIT.md 111f428507d932c77ca090c57b239cbb087d5fcb
- docs/research/FEATURE_DECISIONS.md a4a962536f9e02b908a311f5f00f33db295f6829
- docs/research/ACCEPTANCE_CRITERIA.md 7c73904dedf83c4bec94c7949de8190cb21e3175
- docs/research/RISK_REGISTER.md 376789afd26b586e3ef0199024c57f6b304cf823
- docs/research/LUMA_EFFECT_ENGINE_VISION.md 846e82f72effc4534011444dd381603aeab052a0
- docs/architecture/TEST_STRATEGY.md 587b83a30780434782ae502813ec03834287582e
- docs/architecture/dependency-policy.json 164dbb9901df754bc155ee8a8dda5e15382ff5d0
- docs/architecture/DEPENDENCY_MATRIX.md ad7ddd6f52dcffacc2f07cd8306651c3dcdf1392
- docs/research/REFERENCE_HARDWARE.json 86cb98e1a02d54fb883c6b6fbc3f623b2f28d067
- docs/research/DUAL_PARTITIONS_CANDIDATE.csv cdce3013cbb2da3cfc0c893bfd1cf51c96458898
- docs/architecture/MQTT_PROTOCOL.md 95b8a733a7166ed5727b9d592b852f4aec5725e3
- docs/planning/work-packages.json 951081f5910abecc53012664fb7361da6396f055


## EV-HOST-019 — Linear color reference and bounded strip mapping (WP06.05/.06/.07/.09 and WP03.15 partial)
Parent `ec7ee56c993c43a559ac4f9c024909a73380307e`. Prior Host16 archive SHA256 matched and 56 source entries byte-identical to local files before edit; baseline CMake blob f52ca467ed10938869baf980e06e177f627aa695. Linux x86_64, reused strict C++20 GCC 14.2.0 and Clang 17.0.0 ASan/UBSan host configs. Commands: cmake --build build09-gcc; cmake --build build09-clang; ctest --test-dir build09-gcc -V -j 6; ctest --test-dir build09-clang -V -j 6; node tests/reference/operational_contract_models.js.
Final actual GCC 31/31 (15.64 s), Clang 31/31 (19.14 s), exit 0; guard 19 TUs/57 observed edges and 14 guard fixtures. Node HOST_MODEL 42/42. Float64 oracle checks all 256 sRGB codes against inverse transfer (s<=0.04045 ? s/12.92 : pow((s+0.055)/1.055,2.4)), nearest UNORM16; strict monotonicity, channel order, all 65536 quantization values and full-scale weights; 1638400 mixes (25 combinations from 5 endpoint/interior samples times 65536 weights), 45760 mapping positions across lengths 1..32, group 1..length, reverse/mirror both, coverage and boundary checks including UINT32_MAX. Seven isolated strict-flag mutants exact exits 1/3/5/8/9/9/11 on both compilers. Initial Clang mutant linker failure due to resolving clang++ symlink to clang driver; preserve driver name. Second Clang mutant compile failure for unused private count_; replaced removal with off-by-one comparison (>= to >), no warning suppression. Both failure logs retained. No sanitizer diagnostic in final positive tests; mutants not instrumented. Other older mutation harnesses still resolve compiler symlinks; review and fix as separate task. Host sizeof LinearRgb16 6; LUT 512 bytes of entries, target placement/map not established. UNORM16, rounded mix/scale, nominal linear 8-bit duty quantization (not sRGB encoding or LED calibration); no hot-path float or allocation in primitives. Mapping semantics candidate: group first, reverse group index then symmetric mirror fold, partial final group accepted; reverse has no effect after symmetric folding for same group index. No multi-segment composition, gaps or overlap policy; no production schema frozen. Actual final post-quantization power clamp, independent electrical protection, render timing/physical output and both target builds/HIL/CI NOT RUN. SDK/cross tools absent on PATH and direct Git DNS FAIL. Two remaining actual Node CLI checks still NOT RUN.
- linear_color.hpp SHA256 33c93ac1543c50a33b378000084b15a269d2b5368844319cfa4f17098c7312c1; blob aea4661b664ed5b7e2815f460735429603368f7b
- strip_mapping.hpp SHA256 56370972ab0bced7c67fa0000363bc6525227133f9c25aeb00265ef4a9e76e21; blob 5c537ecc9493cf1ec969b6f214b965e55fb5f377
- color_mapping_test.cpp SHA256 75efe0d4abd2cc67680e227d7de52d066bf8c358af5c154c698d2f13e5ef213f; blob 961fbca501604b0fe1c93dda923a34ca5dacc09f
- test_color_mapping_mutants.py SHA256 ee74988714a8e83f03e05645598eb08df59166910e217541e3e65273e47d1f0a; blob a2fbf4b42ac6eca388ba20eee23b7929ac92d201
- CMakeLists.txt SHA256 a815a6673659466e194e35672a9b262f2c187f320ecf730bfad79cd68fc2ddc3; blob 1acff7eee95146ff145fa782ef9446bc725f468d
- GCC build/full SHA256 8c5031cd577078ef29ebd63c1549d57b77fd864e6fa383f068f33b22816d5f02 / b36d74e1377e4e87cbfc98a8bdd16a6136ddecbf96236febf373e1f7a147abb9
- Clang build/full SHA256 82a166a3403ad80c4fc9e0ebd1b5998b371b9b17ebd3c7c627b88be41d7ac0e1 / b7940222ed5efdf058cb5b72dcb12806a2b519ff9b41a1d17e4cfb9716cd38f1
- Clang initial/second failure SHA256 d4c36745c486e4c0defc5d0e95e8a22ec155654a2c7b73286c4fa771a3ed3d92 / d894a789005ee42c5b5a2046f8a9b34fcfa51ec871f18aedd13a9b97acdd4045
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host17 ZIP: 73 entries, 60 source entries, 100357 bytes, SHA256 c497a1117375d834e22554685712793a8798a2453c2b84dceef1cf14a8fbd36f; archive and entry bytes verified locally.
HOST_EXECUTION partial; no product gate closure.


## EV-HOST-020 — Owned linear palette and first basic effect algorithms (WP06.08/.14/.15/.16/.18, WP03.15 partial)
Input parent `999589616769de843d68e6f26b4beceed18b9880`; tested source commit `99c8c78353d39881efff3ed8630e7dfe1a71e903` includes driver-name correction `a2b8eb5aa4511876fc48329653fb0d4b8dcd8a1b`. Previous Host17 archive SHA256 c497a1117375d834e22554685712793a8798a2453c2b84dceef1cf14a8fbd36f; all manifest entry hashes and 60 prior local source entries verified before editing. Existing strict C++20 GCC 14.2.0 and Clang 17.0.0 ASan/UBSan configs. Commands: cmake --build build09-gcc; cmake --build build09-clang; ctest --test-dir build09-gcc -V -j 6; ctest --test-dir build09-clang -V -j 6; node tests/reference/operational_contract_models.js.
Actual uninterrupted GCC 33/33 (17.91s), Clang 33/33 (24.84s), exit 0; guard 20 TUs/62 observed edges and 14 fixtures, Node operational HOST_MODEL 42/42. Positive instrumented tests no sanitizer diagnostics. Palette Float64 rational oracle 65536 positions in one four-stop palette with unequal intervals, exact endpoints, flat two-stop check, copied ownership, malformed inputs. Solid/Gradient each 5924 checked pixels across 1/30/150/300/1000 physical pixels, reverse/mirror both, group 1 or 3, nonzero start, deterministic repeat, exact three-pixel golden, caller output length failure leaves old frame unchanged, extra sentinel unchanged. Six isolated compiler-built mutants exact exits 2/3/2/12/17/18 (rounding, duplicate, copy, gradient rounding, solid fill, schema bypass), not sanitizer-instrumented. Nine older mutation harnesses now preserve invocation name with absolute() instead of resolve(); preprocessor-only guard unchanged. No real target SDK, driver, calibrated LED, power estimate/clamp, cross-task resource admission, full typed schema or production metadata/preset/UI/HA parity. The eight-stop capacity is provisional; oracle does not exhaust all palettes or all capacities. Render uses caller-admitted segment length, bounded palette scan and integer divisions incl uint64 normalized position; target cost unmeasured. Candidate IDs not public/persistent. Typed palette/color input is outside current integer metadata. Descriptor zero state/scratch indicates no separate mutable per-frame allocation, excludes owned prepared object and output buffer. Direct Git DNS unresolved; idf.py/cross tools absent on PATH. Actual two remaining static Node CLI checks, both target builds and CI/HIL NOT RUN. No quality gate closed.
- firmware/components/domain/include/luma/domain/palette.hpp SHA256 86d2afaac153ccfb34758b404b6149ba7cb0570d3f4796b0dda1ac4454722b39; Git blob 156b856942e46106aff063272574aff037d31f22
- firmware/components/domain/include/luma/domain/strip_mapping.hpp SHA256 56bddb74e34d728e1bae85de23cb4f185e13443d1027d6b0c6c0d4bc0730c9ee; Git blob 0fca379411cf28fbb54223ce069bcabcfc9499a0
- firmware/components/effects/include/luma/effects/basic_effects.hpp SHA256 d28b8ecdc642063de150fbcbbb5fcd73358a127317ed2e04d7a318f19d975b66; Git blob d714c6c42b0f2acd332f0b4b518857df08f68536
- tests/unit/CMakeLists.txt SHA256 42bb3d9b45b9587610933f2bfe37660717868582a0f3b7cac373658716ef75d8; Git blob 768ea14af249679aca2e106dc3fc110763fc59cb
- tests/unit/basic_effects_test.cpp SHA256 8a44a75b4b7a4b6a10b5b9ac47dc226c87559add0f250280c29d17cc0142ca3f; Git blob c6dd03861e6f6668292ec086743d13544465e7d3
- tests/unit/test_basic_effects_mutants.py SHA256 abe1a38de74d66a0a3b1654f11e39fb226e41c9df4d07f3b5ec79f8dc7b742c7; Git blob d602e01836adeefed0566132b49773c7cb655f14
- tests/unit/test_fixed_byte_pool_mutants.py SHA256 1be9bdbba74bcc785af039785655199fb4140a3baffbcca60a84d519c62b0592; Git blob 38fe4887093cfc885ab74ab3035e6db4fc657c72
- tests/unit/test_frame_slot_mutants.py SHA256 c9f78fdf9c9500be239f9c475d7366bd986ef30177439816f45e0ce1c5ef95d2; Git blob 21f7c13cba73b6bc0a87f3f83a47e05ea7dec0f2
- tests/unit/test_light_scene_mutants.py SHA256 4386ae4c63d30b41afc5943862baf24ca037d6850d3f4412a04541b1c74e8c81; Git blob 9aa7b4bd7cb87cdd624bc8a49a3b32c4a57e5563
- tests/unit/test_registry_fixtures.py SHA256 4af7c5ba93cbb488cc36cd1ac4ab80c68530b7afdcf53d1ed90270f9d1e5defa; Git blob 9f44c8de86b8c183950145aa44545c8657edcaea
- tests/unit/test_virtual_board_mutants.py SHA256 0c299fef4f537cdc66555e143649b738d0f2d0016c8fe41267bda80a530c8341; Git blob a8c3595cd918c5b9e20a3a520215515e9ff52429
- tests/unit/test_virtual_led_mutants.py SHA256 26148cb27ac1b70d272766ac5d54cb593913ac42a6bab0309a067f1524c76311; Git blob be96a178faa85292337af74886802bcfd6911cb4
- tests/unit/test_virtual_microphone_mutants.py SHA256 990d69ce72a5222d9ca5ed09b3d9d2cfbdbaf8438dd15acce2c7e795437156ef; Git blob a544cd2ce6b30713576e33d0ae4beecb14eaaa45
- tests/unit/test_virtual_network_mutants.py SHA256 74168412aded12cd3ff194a08fb840d77838a41df36cd5d2b62936085e2d2fd5; Git blob a118c863c1065f8b17838179cb7d5c8f70d23c82
- tests/unit/test_virtual_storage_mutants.py SHA256 26336f7f0d42599180fc22a0a1fcad2d38d4abd6c119c25a51d16fbe1ecffe12; Git blob de1285b40bf3de4f8b33ab37b50f86d884991d65
- GCC build/full SHA256 55cc028ea6c21a4daa3208e0e5cd1bca6eadca81c5cc690fe681a8b18f259482 / 2a933007531eb10f5f54446b20ddd37ba25ac88dd819a8e52c093941bc7fdcb5
- Clang build/full SHA256 ba3c1965ea2b41e568b58721d8ae81a5a8a99b078fed68ed4432eaa94f464fdd / fedf8bcb91d5ad05b423f4d94061615845daa385dedd3362a55762ea553c3581
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host18 ZIP 75 entries, 64 source entries, 98161 bytes, SHA256 9981f0be04dad36d35e3211efab58e815f3f5891316a902df37fc493c63e74f4; archive and exact entry bytes verified locally.
HOST_EXECUTION partial; no product qualification.


## EV-HOST-021 — Final-code current model and conservative clamp (WP06.10 / WP03.15 partial)
Input parent `eb502e171ea94b9e520e0bae6694b6fea51d50d8`; tested source commit `21f5f6db6a7b26e0cb87fc60893cb52a655cdf52`. Prior Host18 ZIP SHA256 9981f0be04dad36d35e3211efab58e815f3f5891316a902df37fc493c63e74f4; all 74 manifest hashes and 64 local source files matched prior bytes. Linux x86_64, GCC 14.2.0 and Clang 17.0.0 ASan/UBSan, strict C++20 CMake/Ninja existing configurations. Commands:
```sh
cmake --build build09-gcc
ctest --test-dir build09-gcc -V -j 6
cmake --build build09-clang
ctest --test-dir build09-clang -V -j 6
ctest --test-dir build09-clang -V -j 3 -R '^(host_include_guard|light_scene_mutants|basic_effects_mutants|power_governor_mutants)$'
node tests/reference/operational_contract_models.js
```
Actual GCC 35/35 (28.28s, exit 0). Clang first full run interrupted by tool timeout, 31 distinct PASS entries; remaining four groups separately exit 0 (17.06s), combined 35/35 distinct groups, not uninterrupted full run. No sanitizer diagnostics in completed instrumented positives; mutation binaries use strict flags without sanitizers. Architecture Guard 21 TUs/71 observed edges and 14 guard fixtures each; Node HOST_MODEL 42/42.
Actual tests: 65536 code/cap combinations (all 256 red codes × 256 budgets, Float64 factor/code oracle and monotonicity); 1481 pixels from actual candidate-gradient render and nominal quantization across 1/30/150/300/1000 physical pixels, one/two ports, group fan-out, independent port estimate oracle and total rounding check; 19 further assertion groups. Exact nonzero idle and shared load, invalid/undersized layout and coefficients, no-op, port vs total cap, equality at idle, zero budget and black codes, uint32 extreme coefficients; host-only ~51 MB vector with actual valid span exercises uint64 idle-numerator overflow before pixel access. Initial test exit 3 due to oracle fixture typo 29262 vs exact 29261; corrected expected value using independent rational arithmetic and reran. Six compiler-built mutants exact exits 1/1/3/4/5/1 (shared load omitted, red coefficient wrong, port/total constraint skipped, idle veto skipped, fraction truncated). Two fault probes: broken scaler detected by actual-code check with driver_fault and zero codes; broken scaler plus bypass rejected at exit 80. Threshold all groups pass and mutation exits exact.
Model uses explicit microamp coefficients and contiguous physical port partitions, separate DutyRgb8 vs user Rgb8. Positive per-pixel idle and channel coefficients required; shared base counted once. Accumulate exact numerator scaled by 255 with checked uint64 arithmetic; round each port and total estimate up separately. Uniform scale min across all budgets, floor factor and final codes; intentionally conservative, not maximum-brightness optimizer. Recompute from actual final bytes. Ordinary invalid/idle/overflow failures leave input unchanged and must veto TX, not reuse a stale frame. Internal verification failure clears frame and returns driver_fault; logical black neither guarantees budget nor physical darkness. No hot-path heap/float, bounded frame/port counts from template admission, two scans plus optional scale/clear; actual target timing/stack/placement unmeasured. Code-based average PWM current approximation checked per frame, NOT a true electrical instantaneous pulse peak or measured current. Same algorithm, no actual DEV-01/DEV-02 coefficients qualified. No default production amp value, no calibration/provenance, power margin, thermal/voltage transient or independent hardware cutoff validation. Actual scheduler, OFF-fence recheck, blackout transmission/stop ACK, model generation and cross-task lifetime must be enforced by owner; no actual TX authorization. No new dependency, product scope or gate change. Direct Git DNS unresolved, SDK/cross tools absent from PATH; both target builds/CI/HIL and two static Node CLI checks NOT RUN.
- power_governor.hpp SHA256 d97d2115787d396e93690fe9fdd24909aec9d8b20ab6c7fb62cb48647b309bf5; blob 6f531aa5fce3479ad79d13e03d7360765fce0a58
- power_governor_test.cpp SHA256 1463c70378607337e931f50a8b20aece34d4cca62cd37525c974852ab38ce4c6; blob ff390e0a24fbbf077098d5afbd2b7263ff1b5f91
- test_power_governor_mutants.py SHA256 621d4f138c49c5faf4eded51b57427e65346ecbb2fe74a18f1245f277c20873a; blob 2fa7ea581fbd71d8c444f9ecc511755cb5421c47
- CMakeLists.txt SHA256 f1312a57ed04197d8d47cd520e5d7777ea61b1b5853c839a94723c726f232e9d; blob ea8f25f6a005785677466b45edf72aa93d04da6c
- GCC build/full SHA256 9d970cbddb967ab4def36f2960b5ce878c056cae92f54b8ad82d8132e5cd0c03 / 2b85100a189126c353e073c285093cdf9c7dfc8b2e00e302065a8fd35dce39b8
- Clang build/interrupted/remaining SHA256 1d3a16a3fb22a6a901ca0711e76475cd7707bb2abe8adb042c17b6acb7f29c41 / 402766fb6d6733178c0918b7cdccdef4655c264c1c399a94554bf21d82f9edf5 / 330d3ec6e00eb60b4e61ae1fa4ffe30611b8de8d6e499a47b894da63e087d330
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host19 ZIP 80 entries, 67 source entries, 106620 bytes, SHA256 0b03a0b22d56b2a5119f94930f0755d2baf0de5c7b7a3be8e13435325b575c4c; exact archive entry bytes and manifest verified locally.
HOST_EXECUTION partial only. R02/R03/R24 and A14 remain open; no product qualification.


## EV-HOST-022 — Absolute 60 Hz pacing and correlated host output (WP06.11/.12/.17/.04 and WP03.15 partial)
Input parent `e3212d6d9b6fcd27f795f494bc036b87bb87492c`, tested source commit `3ab7121dedfd8b8c37dffe731ddf79ffbaf07487`. Previous Host19 ZIP SHA256 0b03a0b22d56b2a5119f94930f0755d2baf0de5c7b7a3be8e13435325b575c4c; all 79 manifest entries and 67 local source bytes verified before changes, baseline CMake blob ea8f25f6a005785677466b45edf72aa93d04da6c. Linux x86_64 GCC 14.2.0, Clang 17.0.0 ASan/UBSan, strict C++20 existing CMake/Ninja configurations. Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
ctest --test-dir build09-gcc -V -j 6 -E 'mutants|fixtures'
ctest --test-dir build09-gcc -V -j 6 -R 'mutants|fixtures'
ctest --test-dir build09-clang -V -j 5 -R '^frame_pacer_(test|mutants)$'
ctest --test-dir build09-clang -V -j 6 -E 'mutants|fixtures'
ctest --test-dir build09-clang -V -j 5 -R '^(host_include_guard_fixtures|virtual_led_mutants|light_scene_mutants|virtual_storage_mutants|virtual_microphone_mutants|virtual_network_mutants|fixed_byte_pool_mutants)$'
ctest --test-dir build09-clang -V -j 5 -R '^(frame_slot_mutants|virtual_board_mutants|registry_fixtures|color_mapping_mutants|basic_effects_mutants|power_governor_mutants)$'
node tests/reference/operational_contract_models.js
```
Actual final results all listed CTest calls exit 0: GCC 23+14 distinct tests; Clang 2+23+7+6 with one duplicated pacer positive, 37 distinct each verified by test-name union. No ASan/UBSan diagnostics observed in completed instrumented positives; mutants use strict flags without sanitizers. Architecture Guard 22 TUs/85 observed cross-module/public test edges and 14 fixtures each; Node HOST_MODEL 42/42. 5,184,000 synthetic tick start/end/settlement checks against independent integer rational oracle over a 24h logical timeline, zero discrepancy relative to ceil(k*1000000/60); not wall-clock soak or measured FPS. 33 further assertion groups including skip/jump, exact deadline equality, duplicate/foreign ticket, terminal clock regression and uint64 boundary overflow. Seven isolated compiler-built mutants exact exits 2/2/5/6/8/10/30 on both compilers. Initial fixture exit 18 due to incorrect expected code 99 instead of exact 100 (remaining/dynamic = 100/255, UNORM16 factor 25700); corrected test expectation, expanded integration and reran. Initial build passed.
Single owner FramePacer: one nonzero uniquely issued epoch/origin; constant-work latest tick selection, one pending opportunity; skipped/failed opportunities counted without loop; deadline exclusive, clock regression/overflow terminal. A ticket is not a driver lease. Counts are logical opportunities observed by poll and caller-reported correlated successes before next boundary; pending excluded from missed until settled/replaced/faulted, no unobserved time accrued until poll. Caller must distinguish intentional OFF/maintenance from workload window and report only actual correlated eligible TX successes; counts alone not delivered physical FPS/miss ratio. No auto-reclaim or catch-up. Host fixture explicitly correlates separate FrameSlot and VirtualLed tokens, discards superseded READY, tests OFF after submit and historical completion, separate black frame with drop/timeout/quarantine then simulated stop and retry, clear protection does not auto-ON, failed power admission does not submit old codes, fresh explicit ON and on-time correlated completion. Fixture uses synthetic 3-pixel solid and explicit model; not reusable production composition, actual power model generation validation, cross-task publication, timer/RTOS, physical blackout/cutoff, real DMA/RMT ownership or quiescence. Actual jitter/deadline/CPU/heap/stack and defined 300px/60Hz workload, 55 degraded floor, both target builds/HIL/CI NOT RUN. Direct Git DNS unresolved; idf.py/cross tools not on PATH. Remaining two static Node CLI tests NOT RUN. No budget or gate change.
- frame_pacer.hpp SHA256 ee9ae1888dff9fefe9f1d4a0f7b0685b64905220594e90e12686401423e1921b; blob 031664c2159d430290e9837158f9b34c0db20644
- frame_pacer_test.cpp SHA256 2d744fa84c5f2b578fd435467a96ae35bddb578b75d5ea15186aae7c468483f0; blob 5c85400d020ff5d2d7d21977485c22d008fe6bcd
- test_frame_pacer_mutants.py SHA256 9098fb7979da94e364e38c280bcf733c352fd14b38479aa2293a12bef3f19647; blob b147bce92908e58f98d25f40c9132d7384186242
- CMakeLists.txt SHA256 9ba56ffda9d1c69875a8158c89c8ba0d82ba5d8e6c1d8df33cc888efe15be5e6; blob e112e2d3318f778741ba4d2099ee4974b423ddb5
- GCC build/positive/negative SHA256 35eb9e5670610e35a05b6fdd1a64606f43d624a9c92954cd1ffe7f3095a45263 / eefc679a0219f8d550d71510bacbc07c0bd162e76c910d115ce0572b779c16fd / b9b10dbc01afef890fefd05f98bde7b7ac00baa04731ced781fc73ffa7f3a85f
- Clang build/positive/pacer/negative A/negative B SHA256 7dd81b78db508d3ed2bef9a22c3ad84973b143a884963b896ce025e7239b3989 / 5fc82cab13d8f63bf69d19f179021cfeeeb5763a8035518a79b41bccfff5edc4 / 6b5f66b187be14a3ea017e95242a325bc1b541ae8c9f604727ad8861f64b3709 / 602bf165ef1982d07c4c2d4570724558070503bfda2fb4e4cf6deffd52438487 / 482c235cc8a71e99e87cc82f906096639e021d4c5d0f46b42cad2920b4aedad3
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host20 ZIP 85 entries, 70 source entries, 115147 bytes, SHA256 49939080c8ac815cbfec38441d1636345a630d40964243283841a69d8eac8557; entry bytes and manifest verified locally.
HOST_EXECUTION partial only; no product gate closure.


## EV-HOST-023 — Output coordination, copied final codes and priority blackout (WP06.04/.10/.12/.17 and WP03.15 partial)
Input parent `172236ad79468acaa850703c9bed40214355a5b1`; tested source commit `a7104df876a665b51614d53076e1758663c9de5f`. Prior Host20 ZIP SHA256 49939080c8ac815cbfec38441d1636345a630d40964243283841a69d8eac8557; all 84 manifest entries and 70 local source files matched before changes. Baseline CMake blob e112e2d3318f778741ba4d2099ee4974b423ddb5. Linux x86_64, GCC 14.2.0 and Clang 17.0.0 ASan/UBSan, reused strict C++20 host CMake/Ninja configurations. Commands:
```sh
cmake --build build09-gcc
cmake --build build09-clang
# For each of build09-gcc and build09-clang:
ctest --test-dir <build> -V -R '^output_coordinator_'
ctest --test-dir <build> -V -j 6 -E 'mutants|fixtures'
ctest --test-dir <build> -V -j 6 -R '^(host_include_guard_fixtures|virtual_led_mutants|light_scene_mutants|virtual_storage_mutants|virtual_microphone_mutants|virtual_network_mutants|fixed_byte_pool_mutants)$'
ctest --test-dir <build> -V -j 5 -R '^(frame_slot_mutants|virtual_board_mutants|registry_fixtures|color_mapping_mutants|basic_effects_mutants|power_governor_mutants|frame_pacer_mutants)$'
node tests/reference/operational_contract_models.js
```
Actual final results: GCC 2+24+7+7 and Clang 2+24+7+7 test passes across separate calls, one duplicated coordinator positive in each set; 39 distinct test names per compiler verified by log union. All listed final CTest calls exited 0; no sanitizer diagnostics in instrumented positive tests. Initial GCC fixture build failures were attempted assignment of move-only/nonassignable Result; corrected fixture to use separate results without relaxing contract. Initial and intermediate build logs retained. Guard 23 TUs/93 observed edges per compiler, 14 guard fixtures; Node HOST_MODEL 42/42. New 48 assertion groups: boot black then explicit arm; owned model and duty copy; wrong source generation, stale scene, READY replacement; exact coordinator/VirtualLed token mapping; old/duplicate completion; model update while READY or IN_FLIGHT; protective OFF and historical completion; independent blackout drop/timeout/quarantine, late completion rejected, verified simulated stop before reclaim and retry; recovery does not auto-ON; resource revocation/expiry; send rejection conservatively quarantined; invalid new model consumes generation, previous generation rejected; infeasible idle budget veto; monotonic regression; frame and driver deadline equality. Separate deterministic adapter fixture supplies synthetic completion/stop signals, not actual hardware ACK. Eight isolated strict-flag compiler mutants exact exits 1/4/5/13/26/29/43/47 (boot black, stale source, owned copy, stale scene, resource revocation, failed send, driver timeout equality, expiry), all exact on both compilers; not instrumented.
OutputCoordinator<Pixels,Ports> stores one fixed duty buffer plus owned fixed port-model array and metadata. Uses FrameSceneKey (not a second FrameSlot allocation), FramePacer, PowerGovernor and TxLease. New model generation strictly increases and revokes normal admission even if malformed; previously installed generations rejected. Model validity structural only, idle infeasibility vetoed during prepare. Trusted live OutputAdmission binds scene epoch/request/applied revision/OFF fence, model and resource generation, expiry; caller must provide actual fresh admission and authorized arm, unique epoch/slot and model provenance; this is not a real reservation lease, authorization or attestation. Same-fence ordinary scene changes discard mismatched READY, may retain previous physical output until next eligible TX; changed fence/resource, invalid admission and explicit OFF latch blackout. Preparation owns copied duty codes, applies model limit and re-estimates actual bytes immediately before send. Caller supplies effect/brightness/calibration result; coordinator does not derive these from scene identity. Callback must synchronously copy, never retain span or reenter, return bounded status, correlate tokens in trusted driver adapter. No concurrency or real DMA borrowing. Failed send/timeout quarantine; only trusted external verified stop ACK releases. Reserved blackout intent independent of model/normal pacing/resource admission but shares same output buffer/port; cannot transmit while in flight/quarantined or clock/token fault, physical cutoff required independently. No automatic arm on blackout ACK or protection clear; normal permit explicitly granted by trusted owner. Outcome retains historical token/blackout/status/count flag, not full scene/durable/optical telemetry. FramePacer logical counts not product FPS or active-window metrics. Fixed 3-pixel one-port fixtures; no target timing, multiple-port coordinator stress, actual electrical/driver safety or memory footprint qualified. Direct Git DNS FAIL, SDK/cross tools absent on PATH; both actual target builds, HIL/CI and two static Node CLI tests NOT RUN. No dependency graph, scope or gate change.
- output_coordinator.hpp SHA256 7a81c7587d180e389b0356f96e2499ee7f536a61eddb3f63d8db33dbfc08ed55; blob 3cf30d3dd9c387327b69f450c1f10e06998b0f5e
- output_coordinator_test.cpp SHA256 5c1491e71a822442968b8c87ff6286b38697358f247263ee5209490c8f680c20; blob c8aff27d7a5cd074e3635ca13a4c069573e2fc56
- test_output_coordinator_mutants.py SHA256 d8100efb91864146e171667f06edfd6ce6daacda5d57b7794480b50acdf3f591; blob 68b3414f40919efd56124617d8db4d371c469d6d
- CMakeLists.txt SHA256 854b17988fded28833a68c0414f4db8b8ec5e4700943a36db5c697f75a80b5dd; blob efefac9a8ff8b40ad6abcd203f0f8c1f8f293919
- GCC build/new/positive/negative A/negative B SHA256 67902a18eb4d92a875fbf0470ce893e94df6da177d6480287fff7fea2a0ac6cc / d105d717dda1df77e24934a683688cfe3175c997a818acee94b1e246de23ed76 / 5e6f26118a5551fea8b0d7a63b8f896d5aeee8b27cda0d138e26dea8bf881fec / 32854cccaac98b460a6f53ad43859ce01d7568aa5d4ec2d57cc0812efffa450b / 53675502547ff333d0c48f54e27d04c30eb750987a09d21d727be9fd2f98475e
- Clang build/new/positive/negative A/negative B SHA256 a0a263195c2a21b78023518305493542fbeec17546add18fc5f6d9084aee8821 / f7e0ac6f1a398fb44c569cd71c1f7361f9ca91c9974437a24916fee4c66c82fc / cb5760d0ebe925b636ba3b661870d9fbe9f10ce075960e6a03079abaa9369344 / 0684e65bfb86453cd40fd7acaa734d951482be8c7cdc5ef8634667a23de56f67 / 41f24189c216db40498ac46be9fa3ff9b7d5c473dca1dfed7393851f223bed74
- GCC initial/build2/build3 SHA256 46070efa373de03f842726a7af64da721690cc33866559728a7953cc832775ff / fac3b99a01584ec888e03a324a71516f71881c97dfa43375525deb12fed3474e / 8abd7d20d43bf3c32d332b7f185d43e4c2323fd60b98bc95f9c01f69d0c82df7
- Node stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Host21 ZIP 90 entries, 73 source entries, 125200 bytes, SHA256 c71a39144ab3f9ae71a1de7e78ce8aac3d0f6ecfbdb5c95b16d3a238f79ff77d; archive and entry bytes verified locally.
HOST_EXECUTION partial; no product gate closure.


## EV-HOST-024 — Bounded portable WS2812B wire encoder (WP06.01/.04/.17 and WP03.15 partial)
Input parent `5248ff6e04b73f2ebc52f135c86e667ea4c642fb`, tested source commit `e350a1b20357586573e7302da386c70606c7b4c0`. Linux x86_64 GCC 14.2.0, Clang 17.0.0, Node v22.16.0. Partial local snapshot from pinned GitHub blobs (not full checkout). Exact contract blobs checked_arithmetic 154e2b78384bab56958b0353d93b00b7ab5b94aa, Result 9f49cf39b339c8a5619c70e9ab16ff29b3680f09, TxLease 73b903fe2123da11c364241018ff8722a29b6291. Exact existing test blobs checked arithmetic d0ffcb5e3770c3c36d58693a07906b9bdac60364, Result 84156e0f1cb57e47c53a2a0109e8c646b2ccdb14, TxLease 86c6aab0fae14a9d37dcbf266b669a2881fc2ac5 and operational Node b9b56ad30b50131b605d7c3b4e6f32d6ee073538 verified locally.
Commands from snapshot root, for each c=g++ and clang++:
```sh
$c -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all -I firmware/components/contracts/include -I firmware/components/platform/include tests/unit/ws2812_wire_test.cpp -o /tmp/luma24-${c}
/tmp/luma24-${c}
python tests/unit/test_ws2812_wire_mutants.py . "$c"
# For name=checked_arithmetic,result,tx_lease:
$c -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all -I firmware/components/contracts/include tests/unit/${name}_test.cpp -o /tmp/luma24-${c}-${name}
/tmp/luma24-${c}-${name}
node tests/reference/operational_contract_models.js
```
Final exits zero for all listed commands. Each compiler: 41 assertion groups; 460800 data symbols and 64 reset symbols (300px ×64 chunk sizes), additional literal golden (RGB 01/80/A5, wire 80/01/A5), 10103 sampled mathematical resolutions (8990 accepted, 1113 rejected), max and out-of-range clock, empty/oversize/stale chunk, immutable copy, exact token, early completion, failed TX and verified-stop boundary. Oracle independently unpacks duration/level and checks rational datasheet windows plus literal golden words 00138006/000c800d/0dac0dac. Nine strict-flag separately compiled mutants exact exits 16/16/1/6/41/11/16/13/23 on each compiler (channel, bit order, reset, rounding, resolution cap, chunk cap, copy, stale sequence, early completion); mutants not sanitized. Initial test's expected accepted count >9000 was incorrect; computed reference count 8990, corrected assertion. Mutation harness initial rounding expected exit 4 corrected to actual count assertion 6; stale-token string anchor ambiguous, narrowed to refill. Final complete positives and nine mutants rerun. Three unchanged direct dependency regression binaries per compiler: arithmetic 196608 exhaustive +6 boundaries, Result status/move/lifetime, TX lease 16 groups +255 sequence allocations. No sanitizer diagnostics in completed positives. Operational model exact blob ran 42/42 (initial transcription mismatch corrected before final exact-hash run).
Implementation candidate source [Worldsemi WS2812B-V5/W V6.1 pp.3–4](https://www.world-semi.com/web/userfiles/productfile/WS2812B_V5WDatasheet_V6.1_EN.pdf), verified table and bit sequence; host choices 300/950/650/600ns and reset >=350us, 20MHz example 25 ticks per bit; actual lot not known. [ESP32 RMT docs](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-reference/peripherals/rmt.html) and [C3 RMT docs](https://docs.espressif.com/projects/esp-idf/en/v6.1-rc1/esp32c3/api-reference/peripherals/rmt.html) reference encoder/refill semantics; no SDK lock or target qualification. Both non-DMA, distinct native blocks as baseline. Portable source copy and output word semantics only; no native ABI cast, actual driver adapter, actual stop ACK, proof of handoff, ISR/cache-off or cross-task safety. Model/authorization/resource issuer and independent cutoff still mandatory; extra copy must be budgeted. Initial idle/reset and partial handoff are adapter obligations; no physical emission.
- ws2812_wire.hpp SHA256 0668142dde03b5aae181ca58ff327ffd78c9f619a178a28eede686724c8638ec; blob eeb44870ac97809176b8326bc7a46bd23d35cbc9
- ws2812_wire_test.cpp SHA256 fa77e367cb4d850b0d44af0687f30710d2f3c39ec23e3f9f28ae13c7bc400f84; blob 8e4e64e7c5ec30ad63660e9ca15e951dbdafa1c6
- test_ws2812_wire_mutants.py SHA256 c1eefba6c134b3af4aafa8f01f83ef5ed628d68f36f94f321a631f83793e7d4f; blob 4ae704b13ee30270154c5d5e3d480f8d4dc8edbb
- CMakeLists.txt registration blob 2442fb28da9227ccefca6cae36c8ff17893d26b2 (remote readback, full CMake build/CTest NOT RUN)
- GCC and Clang positive stdout SHA256 8360bbdb96f900db08dde9c8afb52a19f703c2e9f1c4357bad7af36f00617adf each
- GCC and Clang mutant stdout SHA256 2a79f8d76259e58e0484fcf1a6180ba871059c6a55334e4e51c3d8eec56e0cb7 each
- GCC and Clang direct regression stdout SHA256 4c5d2ac84a35b4802a0c501f337abaad03c60ff68f39338acb144ca8db5da7c9 each
- Node operational stdout SHA256 fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
HOST_EXECUTION partial only. Direct Git DNS FAIL, no SDK/cross tools on PATH; full regression CTest, source guard, two actual static Node CLI checks, native firmware builds, CI and HIL NOT RUN this increment. No physical actions or gate closure.


## EV-REF-006 — Post EV-HOST-024 static document regression
Input remote commit `38d78bdd581bef933e096c51c503bff439aa8780`; both unchanged pinned scripts and 12 exact input documents executed in V8 with in-memory fs/path adapter. Decision consistency PASS (92 research, 51 features, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges), all eight negative fixtures rejected at exact expected reason; work plan PASS (16 packages, 225 tasks, 31 core/35 all edges, DAG), all ten negative fixtures rejected at exact expected reason. See [decision check ledger](../architecture/DECISION_CHECK_RESULTS.md). HOST_MODEL only; real Node CLI for the two static checks NOT RUN, no full checkout or source guard. EV-HOST-024 operational Node CLI 42/42 was actual local execution.


## EV-HOST-025 — Bounded output wire driver and actual host composition (WP06.01/.04/.17, WP03.15 partial)
Input parent `b864f37da21a6c21942a66c4e0784da3e7f59934`, tested source commit `02208aa84377c8476c7111369fc24500ef752b55`, tree `1b4b6e7135414b08b690bb3c2f09a2807813bd8e`. Linux x86_64 GCC 14.2.0, Clang 17.0.0, CMake 3.31.6, Ninja 1.12.1, Node 22.16.0, Python 3.13.5. Prior EV-HOST-024 partial ZIP present, SHA256 d567ba83a12b03042bd9018aef94f65f45f118b30b8b18a41081de6765685159; reconstructed additional exact header and guard blobs. All 23 local repository inputs matched final source commit Git blob IDs; repository CMake registration blob also matched remotely (24/24), but only a separate local evidence-only CMake file executed. Direct Git DNS FAIL, idf.py/cross tools absent; no full checkout, actual SDK, CI or HIL. Commands from partial snapshot root, each compiler c=g++ and clang++:
```sh
cmake -S snapshot-build -B /tmp/luma25-build-$c -G Ninja -DCMAKE_CXX_COMPILER="$(command -v "$c")"
cmake --build /tmp/luma25-build-$c -j 4
ctest --test-dir /tmp/luma25-build-$c -V -j 4 -E '^output_wire_driver_mutants$'
ctest --test-dir /tmp/luma25-build-$c -V -R '^output_wire_driver_mutants$'
python tests/unit/test_output_wire_driver_mutants.py . "$c"
node tests/reference/operational_contract_models.js
```
Final split CTest calls all exit 0: GCC 8+1 and Clang 8+1 unique groups, 9/9 each (checked_arithmetic_test, result_test, tx_lease_test, ws2812_wire_test, output_driver_test, host_include_guard, host_include_guard_fixtures, ws2812_wire_mutants, output_wire_driver_mutants). Initial combined call interrupted after eight completed groups, retained interrupted logs separate from final runs. Real CMake positive binaries strict C++20 -Os, -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror, ASan/UBSan with no observed diagnostics; separately built mutants strict flags without sanitizers. Include guard exact remote blobs host_includes ec55a1a2f7d3587d16efc979775465169923088d, test_host_includes 081a8c204c3abab90ad2af07c175503c77e5712f, dependency policy 164dbb9901df754bc155ee8a8dda5e15382ff5d0; each compiler 5 TUs, 12 compiler-observed cross-module/public test edges, all 14 guard fixtures. This is partial real source guard only, not full repo/target/link/ISR guard. Exact operational script blob b9b56ad30b50131b605d7c3b4e6f32d6ee073538 ran actual Node CLI 42/42. Full decision/work-plan Node CLI NOT RUN.
New tests: 92 numbered assertion groups, actual unchanged coordinator + platform adapter + synthetic Port; 300px black and color for both 48/64 chunks, independent streaming oracle 28,800 data words +4 resets, no full symbol capture in large fixture, logical time not measured FPS. Small fixture tests exact GRB literal, immutable copies, storage/pin-resource and idle/clock admission, distinct token slots/sequence and stale events, exact capacity/full handoff, partial and full-count-with-error, explicit underrun, failed start and second preflight failure, early/native-unverified completion, deadline equality, clock regression, stale stop and failed stop request, no premature reuse, actual port observation boundary simulated, normal in-flight OFF historical only then distinct blackout and no automatic arm. Direct platform tests for short physical frame, upstream replay, exact native token, finish without verification. 13 isolated compiler-built mutants exact exits 2/55/40/22/27/30/24/64/42/45/62/59/66 each compiler; initial early-completion mutant reached assertion 28 because the test did not explicitly check the coordinator quarantine state in group 27, strengthened that assertion and reran all 13, final exact. Prior encoder regression 41 groups, 460800 data +64 reset, 8990 accepted sampled resolutions, nine exact-exit mutants each; checked arithmetic/Result/TxLease direct tests passed. Source and test changes were also checked with both compiler direct positive runs. 
Design: shared FinalRgb8 alias removes third conversion frame while preserving synchronous copy/immutable source and distinct user Rgb8. OutputWireDriver is platform-only, no render include or app policy; original coordinator unchanged blob 3cf30d3dd9c387327b69f450c1f10e06998b0f5e. Host test glue wires actual coordinator; production composition and real ESP-IDF Port not implemented. One fixed chunk, one owned wire copy; upstream source copied, exact physical count; token-correlated native push status/count, resource/clock/idle checks and fail-closed quarantine. Stop request status separately exposed, no request or late completion as proof. Port must verify actual start/prefill/continuity/EOT/clock and exact completion/stop or absence before release, owner deadline checks and explicit fault notification; no hardware/ISR/RTOS/physical safety claims. Actual issuer, authorization/model provenance, independent cutoff and maintenance interlock remain mandatory. Shared type does not imply user sRGB, serialization or TX permission. Host size probe GCC/Clang: FinalRgb8=3, coordinator300=1368, adapter48=1344, adapter64=1408 bytes. Separate object sum 2712/2776 B excludes composition padding, external Port/native buffers, render input, stacks and target costs. Three-pixel host fixture sizeof 944 B; no target budget measurement.
- final_rgb8.hpp SHA256 862dc214d1dae96b3e6d7f243c01be941d8c8f4ff465d5459be96aa9c94e33ce; blob 75fc5be62f945a590491de3ccc10d5e47aa3722a
- ws2812_wire.hpp SHA256 086c679e5528b70d09de3fb665bbf42297f2311ada4252093f530e73ceb6c2f1; blob eb2ed8634193f80658ce53b274d893f568bff0a7
- output_wire_driver.hpp SHA256 c3742db906f85321e4e5ba9132a8e8ddd790e2b8dd17b234c973d7cdd6208f9b; blob 955fa385067338a6ad76cc785dc7bd1463bf87b8
- power_governor.hpp SHA256 0a9477838b261eee11ce85aa84f2506f334e40096d838a1783c412e7460a2ad8; blob ebc24022e66e216f0eecc9a24678f76ad5e87c59
- output_driver_test.cpp SHA256 2c48f11bd5ef6a4af19fa4942e0dc4647d49c659e12c9a62bba4f7c774df6ade; blob 4578e04dcec77a47d00255e21155dffa8b4fdd35
- test_output_wire_driver_mutants.py SHA256 278e4ef7f18bb64ef17972a1547c3fe3f04c1ee06904250bcad7f76ec4f405b5; blob b9a8cc0f19609852ca166c23aafb889a2992204a
- Repository CMakeLists.txt registration blob 55bdaa0aa2c7d3ee41316fa09e2f84d49428573c (not full repo build); local snapshot-build/CMakeLists.txt SHA256 84e24378f04b225770c55aab71dfc1cc76c7099c806ab1187dc8965cdb5013bb
- GCC CMake build/8 CTest groups/new mutation CTest SHA256 c98a6671800e3adf3651d1f8de0f1fd0c79f5fbe025117f80519c900edb327bc / 664edb9fae8d6fa273ac336d823b3f6cc992a8aa8afe5505142807dd15a3815a / 670a61f2980d479219a0881e8b24cce4ee25758ceb2c2d1eff528dcd6afd4f36
- Clang CMake build/8 CTest groups/new mutation CTest SHA256 8b6bcc724ae8c6ef88dc06b3abe9013d6fd638cd86a48431a6061d82e97353a5 / 8b1e9447da55426e60fee6d0ee5e0d745569be7cc0f035c4df12388bc6de4019 / 0b02cd886db3b9a0fe61700c39b8a7fc269b76d3ef889f90c42519c626fe5d3d
- Both direct mutant logs SHA256 ca408b686f220f2ceada1485bfc5fba36ea2339962827d4b21612e0afb353b90; both size logs 0fba61844f8ee4ffdb6a5532f88fcfde982776e0ae628d6faf212294632d8ca1; Node stdout fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- EV-HOST-025 partial ZIP: 41 entries, 23 repository inputs, 53,084 bytes, SHA256 22498178e099e9623fd0ded8b2609586d0eb04b22632df237e7ec5d5a0e87963; all archived entry bytes compared after ZIP reopening, Git and SHA256 manifests included. Includes local evidence-only build and size probe, interrupted and final logs clearly differentiated.
HOST_EXECUTION partial only. B02/B03/B05/B07/B09 and R04/R33 remain open; full CTest/source guard, static Node CLI, native firmware builds/CI/HIL NOT RUN. No gate, dependency graph or scope change, no merge/release/physical action.


## EV-REF-007 — Post EV-HOST-025 static document regression
Input commit `3351c680237d2851487453a66ac01d06ddeaf7ca`, unchanged exact decision/work-plan scripts and 12 pinned input docs, V8 read-only in-memory fs/path adapter. Positive decision and plan validations PASS, all 8+10 negative fixtures rejected for expected reasons. 92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges unchanged. See [decision check ledger](../architecture/DECISION_CHECK_RESULTS.md). HOST_MODEL only; actual two static Node CLI commands NOT RUN. No product qualification.


## EV-HOST-026 — Bounded SPSC native output event inbox (WP06.01/.04/.17, WP03.15 partial)
User-supplied prior HEAD b864f37da21a6c21942a66c4e0784da3e7f59934 was three commits behind actual branch 21667933b7e62482e7d519e135eec16f686a1749 (EV-HOST-025/EV-REF-007); preserved concurrent history. Tested source commit 835f0fdcb0a8edfaa62d8e382665ef22a6f45027. Prior EV-HOST-025 archive available; all 23 manifest Git input hashes checked locally and matched current remote source tree; 3 new tested source/test blobs also matched, 26/26 total inputs. Local evidence-only partial snapshot CMake, Linux x86_64 GCC14.2/Clang17, Node22.16. Commands from snapshot root:
```sh
# For each c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma26-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma26-build-$c -j 4
ctest --test-dir /tmp/luma26-build-$c -V -j 4 -E 'mutants'
# Clang positive call interrupted by tool timeout after seven PASS; finish:
ctest --test-dir /tmp/luma26-build-clang++ -V -R '^host_include_guard$'
# Both mutation calls interrupted by tool timeout after two completed PASS:
ctest --test-dir /tmp/luma26-build-$c -V -j 3 -R 'mutants'
# Completed remaining mutation group separately for both:
ctest --test-dir /tmp/luma26-build-$c -V -R '^output_wire_driver_mutants$'
node tests/reference/operational_contract_models.js
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/components/contracts/include -I firmware/components/platform/include tests/unit/native_output_inbox_test.cpp -o /tmp/luma26-tsan
/tmp/luma26-tsan
```
Both compilers built successfully. Partial CTest 11 distinct names each: GCC 8 positives +2 completed mutation groups in interrupted call +1 completed driver mutation; Clang 7 completed positives +1 completed guard +2 completed mutation groups in interrupted call +1 completed driver mutation. Individual test PASS lines preserved; interrupted calls not described as successful total runs. Six positive executables strict C++20, -Os, exceptions/RTTI off, warnings as errors, ASan/UBSan no observed diagnostics; direct inbox positives also passed both. GCC separate TSan test exit 0, no reported race, Clang TSan NOT RUN. Host include guard 6 TUs/16 observed edges, 14 fixture PASS each. Actual Node operational CLI 42/42. Both static Node CLI checks/full repo CMake/CTest and full guard NOT RUN.
New 28 numbered assertion groups: exact stale token, invalid active token, FIFO, 10000 cycles x3 events (30000), full capacity and permanent loss blocking queued success, six malformed events, actual OutputWireDriver refill and synthetic completion/stop observations, overflow-triggered quarantine and stop proof still required, 50000 two-thread publications with changing 64-bit token values and test-only acknowledgement each event (not uncontrolled stress or proof of all memory-order schedules). Seven isolated strict mutants exact exits 5/11/12/13/13/13/13 each compiler; existing encoder nine and output driver thirteen exact-exit mutants each rerun PASS. No production event pump, actual callback/ISR binding, native hardware, proof of all concurrent interleavings or actual target lock-free codegen. Inbox loss is sticky and cannot be cleared by queue consumption; owner must observe independently, veto and quarantine both leases, independent port stop verification and cutoff, producer quiescence before destruction/replacement. Successful dequeue is not atomic with later fault; native proof/live authorization/lease/deadline required. No change to OutputWireDriver/OutputCoordinator/Ws2812Wire, no new dependency edge. Host size probe: event=32 B, inbox1=80, inbox3=144, inbox8=304, inbox64=2096 B both compilers; no target measurement/approved capacity.
- native_output_inbox.hpp SHA256 0473f7845f79703ea2761da2ba26cd3fb20064508c5d5bcb9b1d07734b5a9c0f; blob 688afa7f3d25924128f2215eae47daaae647d73a
- native_output_inbox_test.cpp SHA256 0da16088689445320d8fbaaf73d29b486cc6508f93abbe05ae817f4d7abe2d9c; blob 0f63cbd2a835afa5ff19d5519cc4efbdebe912ef
- test_native_output_inbox_mutants.py SHA256 6043b48a652a52105d5508e3e55bc45266a244196687f0dcd21a23ee97eda9be; blob 74707a093a5a83f80b53085bb4385a017ad616c9
- Repository CMake registration blob 2be58229fb1da6288cc2678a829569888eb9c4bd (full registration not executed); local snapshot-build/CMakeLists.txt SHA256 60778c992a75619129802863635c46e25e423257e6ec21b4b9c9f19b23179aad
- GCC build/positive/partially completed mutants/driver mutant log SHA256 99d963ebb5724c7b8467ac222a2c57d348b14d18e558b5e7d73c2d57edaf904f / 54184b652e5d64fb56e65e195791c3f69c1f9dc49a1724a83bc69e2b0bd75727 / 7ae47e5bbaaf7d4e8622302469deca5f71a36144b3d0ae55e57ff5cf7e36ea80 / 0b134944113bb258884a40b98ac18c403e62be279346fe87fc0cf2ccfc1fd7ac
- Clang build/interrupted positive/guard/partially completed mutants/driver mutant SHA256 fd2d9bb7520deee7037f9162c6a672fc09efa11bca1e104522790c075648eec2 / 73eaaf0077e80864e1477268f6290bbfb10a15decb551465604cbaa9e3b618c4 / 4c96cd3ccfa386af9b1aeb356d0539a983fb214aa26daf01532ad48332609254 / f0e8ad2f2de8945a8070e54746c3781e177d20408df5d40b590a8cfbf3e22e38 / f6bac3dd0fc6e546268a37d6142bcb29c8eb6748bfd1ed0a0d7e20f403fc5771
- Direct positive both 409a4f758f5d7e207bedabf28537f0f35e1f9a4383a31b4eed8cb8a005a0b763; GCC TSan c2e6fd7832ffdf655b5097ec7753364c8ef79a47c078569a88766cf44d233b99; size logs both 66e68979df2cfe87d0034db25d0e4bf6901e5e106c79ab045016201ebd1ae442; Node fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2.
- Partial snapshot ZIP 46 entries, 26 exact repository inputs, 56893 bytes, SHA256 a6fa62be49443706d3ae64e636c3e4dfbcee7be8463e1b840196c02fb318a2bd; reopened ZIP and compared every entry's bytes.
HOST_EXECUTION partial. Direct Git DNS FAIL, SDK/cross tools not on PATH; target firmware, HIL, CI, full host regression and two actual static Node CLI runs NOT RUN. B02/B03/B05/B07/B09 open. No physical action, scope/budget/gate change or merge.


## EV-REF-008 — Post-EV-HOST-026 static document regression
Input commit 168a5f793276c27ba37f251f1fbdcc7e1480be01. Both unchanged pinned decision/work-plan scripts executed with 12 exact remote input docs in V8 read-only in-memory fs/path adapter. Positive decision and plan validations PASS; eight and ten exact-reason negative fixtures rejected. 92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges unchanged. See [decision check ledger](../architecture/DECISION_CHECK_RESULTS.md). HOST_MODEL only; actual static Node CLI/full checkout NOT RUN. No acceptance promotion.


## EV-HOST-027 — Reusable bounded output owner and attempted-start veto (WP06.01/.04/.12/.17, WP03.15 partial)
Input parent d63c45835246ccd70c1dd5a7adaf206a6b4b803d; tested source commit 60dc5f0273a23819b9af3a8d55824de320be2139. Previous archive SHA256 a6fa62be49443706d3ae64e636c3e4dfbcee7be8463e1b840196c02fb318a2bd verified and prior manifest checked. All 26 baseline Git inputs matched parent tree, all 29 final input blobs matched tested source tree; 4 source/test blobs changed and repository CMake registration added. Linux x86_64 GCC14.2.0/Clang17.0.0, Node22.16.0. Commands from partial snapshot root:
```sh
# for c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma27-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma27-build-$c -j 3
ctest --test-dir /tmp/luma27-build-$c -V -j 3 -E mutants
ctest --test-dir /tmp/luma27-build-$c -V -R '^output_owner_mutants$'
ctest --test-dir /tmp/luma27-build-$c -V -R '^native_output_inbox_mutants$'
# Previous encoder mutation group completed in initial interrupted batch; encoder source/test unchanged:
ctest --test-dir /tmp/luma27-build-$c -V -j 3 -R mutants
# Driver full CTest invocation interrupted by tool timeout; unchanged harness entries run by index slice:
python snapshot-build/run_driver_mutant_slice.py . "$c" 0 4
python snapshot-build/run_driver_mutant_slice.py . "$c" 4 8
python snapshot-build/run_driver_mutant_slice.py . "$c" 8 13
node tests/reference/operational_contract_models.js
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/components/contracts/include -I firmware/components/platform/include tests/unit/native_output_inbox_test.cpp -o /tmp/luma27-tsan-final
/tmp/luma27-tsan-final
```
Final partial CMake/Ninja builds both PASS. Seven ASan/UBSan executable positives plus actual include guard and guard fixtures: 9/9 each compiler, no observed sanitizer diagnostics. Guard 7 TUs/23 compiler-observed edges, 14 negative fixtures PASS each. Final owner and inbox mutation CTest runs PASS; unchanged encoder 9 mutations PASS from initial interrupted batch (individual completed test lines, no claim batch exit 0). 12 distinct CTest names completed PASS per compiler; remaining driver group 13 exact-exit entries per compiler executed in three slices with identical original mutation bodies and selection only, all exits 0; not a completed full driver CTest call. New nine exact exits 4/10/8/23/33/39/42/48/34 each. All mutants strict C++20, exceptions/RTTI disabled, warning errors, no sanitizers. Initial owner fixture 47 groups passed; mutation loss-veto expected exit 36 corrected to actual earlier assertion 33, rerun. Source review identified a veto between admission and callback could leave upstream quarantine without native attempted token. Driver now accepts optional allow_start veto, creates attempted token and requires stop/absence before reclaim; owner callback invokes it, health rechecks after failure. Added five assertion groups and one mutant; final 52/52, 9/9 exact mutants both compilers. Remaining real port check-to-use atomicity/actual lease proof is external, no claim of solving hardware race.
Tests use real coordinator/driver/inbox owner with synthetic Port, black/color literal GRB 72 data words each and reset, bounded two events per service with stale event counted, OFF historical completion, partial handoff, deadline equality, early/fault notices, dual quarantine and independent stop, idle/active sticky loss, generation/size veto, clock regression, single detach request and proof, attempted native token without wire token after resource revoked between checks, no start and verified absence. No actual callback registration, native port or physical ACK/optical state. Existing inbox regression includes 30000 wrap events and 50000 two-thread publications; GCC TSan re-executed final snapshot exit 0, no observed diagnostic; Clang TSan and threaded owner/native lifecycle tests NOT RUN. Operational Node CLI 42/42. No production scheduler/task, no resource/model/authorization issuer, native atomic start/push binding, actual callback lifetime or cutoff. close only proof boundary, not physical safe state. Host sizeof owner300/48/8=3080 B, owner300/64/8=3144 B, owner3/48/4=1176 B each compiler, no third frame, external Port/stack/native buffers extra, no target layout/budget measurement.
- output_owner.hpp SHA256 8aa6ac2a2f75de9c16b0f330edcff785a50d5ae81703f8266a452047d342e9e4; blob 10070a6607f2490a1c9a38179e0226536237aea7
- output_owner_test.cpp SHA256 508eae8410052729220474ddf85f9c10ee9d081c7b017a89f7cffee9c45fc615; blob 64ff90b10071c77443efd358909d7bf6f0300fa4
- test_output_owner_mutants.py SHA256 71694e574e8c80d72ea61aedcb60b792e42331ac66da3a95546195a7df20b445; blob 4dc5715cb63149d8bfaf3e44f27d56fbb702d5a8
- output_wire_driver.hpp SHA256 9d2f224050ae10b07982c85ba1b6187f42fc7ef5d7739e7eab080df2f2d156e3; blob d82572e41b68a64f5013e3f549ad29bb6bcb801e
- Repository CMake registration blob 743c7139e0654eb9a8aeeb4cdcb69d427c52ff0c; local evidence-only snapshot CMake SHA256 e8d9a444d9921c7e6c388ed70f314bd838ba7a69797598bde23bbf0218e77526; full repository CMake NOT RUN
- GCC final positive/owner mutant/inbox mutant logs SHA256 ce657f6cee25669877d11d64c27a10b18d63d38f59eb0d5fe4d9610d9462c6ea / f8be3417690929aa67271d65fe7f89261f45ad8be80bcb98951000e081924f09 / 6fa926a4cca619475b4bc5e6ace94d55a6f7c22febfdaf5357471be814082081
- Clang final positive/owner mutant/inbox mutant logs SHA256 157523fb505cef539802a29095958f97d497feba7e2835b7a6bfb91997d110e3 / 9831cb72c85ad0dcd7f7cafd60bf51847221e3c0a5d761f6b476b258220de0ed / e1cf01fce9216d654c15b212f8c2f235447ce63b17bfeb1b04b9c22277575167
- Both final incremental build logs SHA256 9df971befa4e580be82762f11913682ef0243f3695bbe45c42c35bd1634d1c46; both three driver slice stdout SHA256 75b142a0ed703bd1fb29ddb0035a65bf1c389ff31ec598eddf19d374910d4c20 / 60c76948cabd37389cc60205bd7909e418d177992bc49ba7b45cb3e1824198ad / 7c25db0b91ace106fd857a53283758cb9812d0857bfdec3c5b98e5bdd369bf1d
- GCC inbox TSan final stdout SHA256 409a4f758f5d7e207bedabf28537f0f35e1f9a4383a31b4eed8cb8a005a0b763; Node operational stdout fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2
- Luma_EV-HOST-027_partial_snapshot.zip: 83 entries, 29 repository inputs, 74858 bytes, SHA256 7407cf70ba2b20feb9b5534eb4900f26fba598b7e04f8967fd3b923128cde8de; ZIP reopened and all entry bytes compared, Git and SHA256 manifests, initial/interrupted/final logs, split runner and size probe included.
HOST_EXECUTION partial only. Direct Git DNS FAIL, SDK/cross tools absent on PATH; full checkout, full CTest/source guard, two actual static Node CLI, both target firmware builds, HIL/CI NOT RUN. B02/B03/B05/B07/B09 open. No scope/gate/budget changes, physical action or merge.


## EV-REF-009 — Post-EV-HOST-027 static document regression
Input commit e8940effddf7901d9ea1f14f9331691daf4ebc0d. Both unchanged pinned scripts executed against 12 exact remote documents in V8 read-only in-memory fs/path adapter. Positive decision and work plan PASS; 8+10 negatives rejected with exact expected reasons. 92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges. See decision check ledger. HOST_MODEL only; actual static Node CLI/full checkout NOT RUN. No gate promotion.


## EV-HOST-028 — Exclusive resource lease and callback lifecycle (WP03.04/.07/.08/.15, WP06.01/.04/.12/.17 partial)
Input parent 5a909ed55f9f4303cda281c999cec3c1a1c319fc; tested source commit 1b98e7bdef113e78f00c3c043b10d3b39ac06478. Prior archive SHA256 7407cf70ba2b20feb9b5534eb4900f26fba598b7e04f8967fd3b923128cde8de and its SHA256 manifest verified; 29 prior Git inputs unchanged and exact. Added exact existing reservation_ledger.hpp/test plus five new source/test inputs; 36/36 manifest Git blobs match source tree. Linux x86_64 GCC 14.2.0, Clang 17.0.0, Node 22.16.0, CMake 3.31.6, Ninja 1.12.1. Evidence-only partial snapshot CMake, not full repo. Commands from snapshot root:
```sh
# each c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma28-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma28-build-$c -j 4
ctest --test-dir /tmp/luma28-build-$c -V -j 4 -E mutants
ctest --test-dir /tmp/luma28-build-$c -V -R '^leased_output_port_mutants$'
ctest --test-dir /tmp/luma28-build-$c -V -R '^output_owner_mutants$'
ctest --test-dir /tmp/luma28-build-$c -V -j 2 -R '^(native_output_inbox_mutants|ws2812_wire_mutants)$'
python snapshot-build/run_driver_mutant_slice.py . "$c" 0 4
python snapshot-build/run_driver_mutant_slice.py . "$c" 4 8
python snapshot-build/run_driver_mutant_slice.py . "$c" 8 13
node tests/reference/operational_contract_models.js
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/main -I firmware/components/contracts/include -I firmware/components/resources/include -I firmware/components/platform/include -I firmware/components/render/include firmware/main/tests/leased_output_port_test.cpp -o /tmp/luma28-tsan-final
/tmp/luma28-tsan-final
```
Initial build tool timeout, final incremental builds both exit 0. Final uninterrupted positive CTest 11/11 each compiler (nine ASan/UBSan binaries, include guard 9 TUs/36 observed edges, 14 guard fixtures; no observed sanitizer diagnostics). New 58 assertion groups, 255 exclusive generation allocations, actual existing coordinator/driver/inbox/owner via LeasedOutputPort with synthetic Backend, exact claims/credits/overlap, bind once, monotonic owner epoch, resource revoke retains credit, stale exact tokens, attempted stop/absence, failure registration, callback overlap and controlled detach while callback in progress, malformed sequence, no release without synthetic independent safe state. Prior 45 then 50 groups passed; review tightened binding epoch and fixed previous verified stop blocking a newer attempted stop, added malformed current-token fault and detach veto. Final new mutation exact exits 2/6/8/14/47/22/26/40/49/53/56 each compiler. All prior 38 mutants rerun: owner 9, encoder 9, inbox 7, driver 13 in unchanged bodies via three slices. 15 distinct CTest group names completed PASS per compiler, driver full CTest command not run this increment (slice regression only). Total 49 isolated mutants per compiler, strict flags without sanitizer. GCC final TSan exit 0, no observed diagnostic, includes two deterministic thread interleavings; not all schedules or target IRQ proof. Clang TSan NOT RUN. Operational Node CLI 42/42. Existing golden/lease positives rerun (including original ledger 17 groups/255 allocations). No production backend, physical proof, actual allocator or native registration, full scheduler, board mask, automatic whole-owner budget calculation, cross-task lease or atomic hardware safety proof. Caller supplies monotonic fresh epoch and minimum credits; issuer serializes one owner only. Callback fault may occur after native check; independent cutoff mandatory. Fence drain covers admitted callback only; backend detach must cover all invocations, including rejected ones. Host sizeof fence4/issuer2<uint8>200/port88 (includes fence)/owner1 1160 B, both compilers; not target layout or production default sequence size. No new RGB frame.
- exclusive_lease.hpp SHA256 f90ee9cd1145fa479504286e5b3b40d6ae1a6cb623b217432082018b1d59df20; blob 86ece4a6d4d602d4d81268f90589e4fbb64d6a97
- callback_fence.hpp SHA256 943b634306fd0551b264f5c2fef27e115d9bd6ed45153e1f61505220800171d9; blob 9dc30533365b8eb1a472cf1a8365e3133135569b
- leased_output_port.hpp SHA256 23acfcea696a40423fc3af8ea7b96abf0cce0ce3af847b935ce28ed231c737da; blob 2c097df87d91badc57563b1e14e658079c643147
- leased_output_port_test.cpp SHA256 77a8c5107766e8cb77f5586db248cd363774214bf28ef39b8fae3708e9b225c3; blob b48f4eb53b23e1153eb4ea6a1c32469dc77b69ce
- test_leased_output_port_mutants.py SHA256 95ff8908ea4061080fcb13fc66d93c9c5b99b6080c4750a37cc9d648ab9b6859; blob 4e50ba0dba493a53be7bf16a3fbd82c68a845555
- Repository CMake registration blob 2dc1172307250b417c4dd34520a815e5463e8cc6 (full registration NOT RUN); local snapshot CMake SHA256 f1191b663413225d77c9e169245154e96fa7cf5c01124d00d39defa50b18686f.
- GCC/Clang final positive stdout SHA256 16c32f8dd17b8d5dfc2d2815f1a747d10a71770fe8d6cbb34497488e60f17aa7 / 7f95c1dfcda9bcd27ee1dcc358a58cc208c209578de80bfb999e26eecce7b51c; new mutants stdout 3496e357f578ee24e80343fc9021fe79357963da64dcad904020f048df82d1dc / a18222c5a68500cfc578297c70e21c3ba5e74bf6245d7626215ba158daf475e8; GCC TSan final stdout 4a237060100e4e6484c11d1be416cc2c04d6339991451dd1b074266e03f6851f; Node stdout fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2. All other log hashes in archive manifest.
- Luma_EV-HOST-028_partial_snapshot.zip 71 entries, 36 exact Git inputs, 81064 bytes, SHA256 a51e60c4ee03427cf976bc2cf113cddeec043dfeeb2e3f1ff5bf805c80abf37f; reopened ZIP and all entry bytes compared, manifest plus preliminary/final logs included.
HOST_EXECUTION partial only. Direct Git DNS FAIL; SDK/cross tools absent on PATH; full checkout/full CTest/guard/two actual static Node CLI/real two target builds/HIL/CI NOT RUN. B02/B03/B05/B07/B09 open; no scope, threshold, dependency or gate changes, no physical action or merge.


## EV-REF-010 — Post-EV-HOST-028 static document regression
Input commit 0e547487c40a9815976c14b47eb12524eca270d1. Both unchanged exact scripts executed with 12 pinned remote documents in V8 read-only in-memory fs/path adapter. Positive decision and work plan PASS; 8+10 negative fixtures rejected for expected reasons. 92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges unchanged. See decision check ledger. HOST_MODEL only; actual static Node CLI/full checkout NOT RUN. No gate promotion.


## EV-HOST-029 — Bounded runtime scheduler and one-way maintenance barrier (partial)
Input parent 4cab744aedb74147043ddefdeb0527af736b2299; tested source commit 262c1e576a07882ed8342ff23e30f55a97bc9056. Prior EV-HOST-028 ZIP SHA256 a51e60c4ee03427cf976bc2cf113cddeec043dfeeb2e3f1ff5bf805c80abf37f and file manifest verified; 39 local Git input hashes all matched tested remote source tree, 36 unchanged and 3 new. Linux x86_64 GCC14.2.0/Clang17.0.0, Node22.16.0, CMake3.31.6/Ninja1.12.1. Evidence-only partial snapshot; commands from snapshot root:
```sh
# for c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma29-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma29-build-$c -j 4
ctest --test-dir /tmp/luma29-build-$c -V -j 4 -E mutants
python tests/unit/test_runtime_scheduler_mutants.py . "$c"
python tests/unit/test_leased_output_port_mutants.py . "$c"
python tests/unit/test_output_owner_mutants.py . "$c"
python tests/unit/test_native_output_inbox_mutants.py . "$c"
python tests/unit/test_ws2812_wire_mutants.py . "$c"
python snapshot-build/run_driver_mutant_slice.py . "$c" 0 4
python snapshot-build/run_driver_mutant_slice.py . "$c" 4 8
python snapshot-build/run_driver_mutant_slice.py . "$c" 8 13
node tests/reference/operational_contract_models.js
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/main -I firmware/components/contracts/include -I firmware/components/platform/include -I firmware/components/render/include -I firmware/components/resources/include firmware/main/tests/runtime_scheduler_test.cpp -o /tmp/luma29-tsan
/tmp/luma29-tsan
```
Initial combined build tool call interrupted after GCC success; Clang incremental build exit 0. Final uninterrupted positive CTest 12/12 each compiler (10 ASan/UBSan binaries, 10 TUs/45 observed cross-module/public test include edges, 14 guard fixtures; no observed sanitizer diagnostics). Direct initial 44 groups passed, expanded fixture initially failed assertion 48 (model replacement veto requires fresh black ACK); corrected test order by installing model before initial black TX, 62 groups passed, added independent audio-proof negative, final 63 groups PASS. GCC TSan final scheduler test exit 0, no observed diagnostic, real thread posts sticky protection then joins; not all interleavings or ISR proof; Clang TSan NOT RUN. New 11 isolated mutation exact exits 4/37/6/16/20/63/19/25/55/51/58 each compiler. Prior 49 isolated mutation scenarios per compiler (lease 11, owner 9, inbox 7, encoder 9, driver 13) rerun using unchanged harness bodies; driver sliced by selection only; all expected rejection lines observed, recorded exits for owner/inbox/encoder/driver slices; lease harness complete output each. Total 60 mutants per compiler; direct Python regressions not counted as completed CTest invocations. Node operational CLI 42/42. Full repo CTest, two static Node CLI NOT RUN.
RuntimeScheduler with actual existing owner/leased port/issuer, synthetic backend and Safety. One bounded service plus at most one dispatch, gap separate from normal method clock sampling, sticky protection, explicit arm and no auto ON, terminal drain, exact stop/absence/detach/release via existing components. Request cutoff first, then block leases/audio stop, request all even on failure; no release without cutoff proof, no logical entry without all fresh proofs and deadline. Fault/timeout permits bounded cleanup only. Tested independent missing proofs, revoke/overflow, authorization, resource overflow/under-credit, service gap and normal-call masking, clock regression, proof loss during maintenance/retire, posted protection before entry, no old runtime restart. EpochIssuer monotonic no wrap but trusted seed/identity composition external. Actual global held admission/worker interlock, native backend/stop/physical cutoff, I2S capture/epoch, source/authorization issuer and producer lifetime remain mandatory. No automatic physical resource rollback for unbound attach failure; trusted issuer separate proof cleanup. Host sizeof scheduler88/epoch8/one-pixel owner1160/port88 B, fixture 1436 B with arbitrary external100, no target measurements. No additional RGB buffer.
- runtime_scheduler.hpp SHA256 f20b7b6ae3cc6f9b580d4049864e39ee7752eb19ba225180abcfbbf8e6223a3e; blob 72f9cdda6dd8a8f050f1cf2e95fbc49efe76b912
- runtime_scheduler_test.cpp SHA256 9a26cc503abbce31689cf2221cf1f907a2587fe8084a7764f5af1dec925c2654; blob f6c347185ac4d5a321cec677c832f6e91af68689
- test_runtime_scheduler_mutants.py SHA256 375fc75fc74e83c68e1d6dc8fad619226f50be82bcedae591dc1093d48c2bdc3; blob 9cc7cb00f98d579fa3693a5b5cdc35b09a0cc0f1
- Repository CMake registration blob 88e76bff3720acb702f84db72a8260df63acc784 (full repo registration NOT RUN); local partial CMake SHA256 8f591d4e73d95b8e7ce5b4a5c5ad2520953b0c5e4254089d5f7025a71c030533.
- GCC/Clang final positive logs SHA256 d2aa9bb2e0529ef554a69e727cceb266acdae866fad9509471ea18335d89b65d / 1d67b65e274cc32b9821c9182db0298a0ca7376b2d73968c8786eb6f9e210921; new mutant logs both eb846ead1e43ff53b0d63a92e3dc5661cced1fd8782b5619b55a43ba4d433799; GCC TSan e5443ec3b3c2b84912d87ca1aa4a06023fc4a79e11fe1863db8e7675476b1d0c; Node fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2. Other hashes in archive manifest.
- Luma_EV-HOST-029_partial_snapshot.zip: 88 entries, 39 exact Git inputs, 90252 bytes, SHA256 e595cdd4cd7690288d70ba38c2a683e551b47eb5ec354f8c64d873297a6690e3; reopened and compared every archived entry's bytes. Includes local evidence-only runner/probe and current logs.
HOST_EXECUTION partial only. Direct Git DNS FAIL, SDK tools absent on PATH. Full checkout, full CTest/source guard, actual two static Node CLI, two target firmware builds, CI and HIL NOT RUN. B02/B03/B05/B07/B09 open. No physical action, flash/erase, scope/threshold/gate change or merge.


## EV-REF-011 — Post-EV-HOST-029 static document regression
Input commit cc93bb14296707db06c2e220c4c7c6933c1e481b. Both unchanged exact scripts executed with 12 pinned remote documents in V8 read-only in-memory fs/path adapter. Positive decision and work plan PASS; 8+10 negative fixtures rejected for expected reasons. 92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges unchanged. See decision check ledger. HOST_MODEL only; actual static Node CLI/full checkout NOT RUN. No gate promotion.


## EV-HOST-030 — Held maintenance interlock, audio capture ownership, scoped worker (partial)
Input parent 0e6ad0f08f4207c7051e5cc50e28240375fe81ae; tested source commit ed2bca74fe9d29f3722808acc0a9f01abbea3a05. Prior EV-HOST-029 ZIP SHA256 e595cdd4cd7690288d70ba38c2a683e551b47eb5ec354f8c64d873297a6690e3 verified; all prior SHA256 manifest entries checked and 39 prior ZIP Git blob IDs independently recomputed. 42 final local Git input IDs matched tested remote source tree (33 unchanged, 6 modified, 3 new). Linux x86_64 GCC14.2.0, Clang17.0.0, Node22.16.0, CMake3.31.6, Ninja1.12.1. Actual evidence-only partial build, not full repository. From snapshot root:
```sh
# for c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma30-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma30-build-$c -j 3
ctest --test-dir /tmp/luma30-build-$c -V -j 3 -E mutants
# selection-only slice runner, exact harness bodies:
python snapshot-build/run_mutant_slice.py . "$c" tests/unit/test_maintenance_interlock_mutants.py 0 4
# repeat 4 8, 8 12, 12 16
# runtime scheduler and leased output port: same runner, respective harnesses, 0 6 and 6 11
# output owner: same runner, 0 5 and 5 9
node tests/reference/operational_contract_models.js
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/main -I firmware/components/contracts/include -I firmware/components/platform/include -I firmware/components/render/include -I firmware/components/resources/include firmware/main/tests/maintenance_interlock_test.cpp -o /tmp/luma30-tsan
/tmp/luma30-tsan
```
Initial combined build interrupted by tool timeout; separate incremental builds GCC/Clang each exit 0. Final uninterrupted 13/13 positive CTest per compiler (11 strict C++20 ASan/UBSan binaries, actual include guard 11 TUs/56 cross-module/public test edges, 14 guard fixtures). New 64 numbered groups PASS (initial 48 then 57 then 63), real owner/driver/port/issuer/scheduler and synthetic Native/Backend. Actual new 16 mutants exact exits 21/64/10/11/12/17/3/49/6/15/63/60/22/42/54/45 both compilers, selection slices exit 0. Initial held-resource mutant expected 16 but first failed earlier 11; corrected expected exit and reran. Directly affected prior 31 mutants per compiler (scheduler11, leased11, owner9) PASS in slices; old single retirement-proof removal initially survived because of new post-finish proof, changed that mutation to remove both retirement checks, exact exit58 both compilers. Encoder9, driver13 and inbox7 unchanged mutation harnesses NOT RUN this increment; their real positive golden/ownership tests passed. Total 47 exact-exit mutant scenarios per compiler, not full mutation CTest. GCC TSan new integration exit0 without observed diagnostic (controlled thread posts protection during worker chunk); Clang TSan NOT RUN. Node operational CLI 42/42. Host proof only.
Actual issuer seal rejects claim/bind/use, preserves resources until proof; unbound rollback only after exact absence, bound/ambiguous callback registration requires actual detach/release. Exact composition mismatches fail terminal without operating on unrelated backend, external independent safety/cleanup required. Audio requires consent and activated scope plus separate fresh binding epoch/lease; invalidates before stop and holds credits until exact stop/release proof; failed start retained, no capture requires absence, one capture per composition. Worker synchronous scoped chunks, no reentry or normal use during maintenance; idle and all fresh proofs before/after, deadline and protection veto, proof/idle before retirement, no auto restart. Native backend must hold physical cutoff, external admission and verify all producer/callback/DMA release and worker idle; no real capture/PCM data path, worker IO, physical proof or authorization, target ISR/cache-off/RTOS WCET. New interlock 80 B, AudioCaptureToken 16 B, ExclusiveLeaseTable<3,uint64_t> 272 B, Scheduler88, Port88, Owner1 1160 B on both host compilers; external budget includes safety/issuer/backend/etc; no third frame or PCM storage.
- exclusive_lease.hpp blob 439428f3c324adc5bae966521038ffa39f25af8c SHA256 1f0ff24f01f6bb24e2fb7507cd6592d6688d3d138e054d226a865b5c48e9d1c2
- output_owner.hpp blob 66d06e30f74bbe07410db306e60743bb353246d7 SHA256 1ba3527c2535c6bcf9b03bec835aff77032b6000def93d4c691da59db9cba519
- leased_output_port.hpp blob 2e2abdd4050f0fcbd172ed2ea55d6c67ccb06519 SHA256 bc81a65232c399adcf91e28521a303ac1b6187a53bdd3512aa6fa9ee6cb62087
- runtime_scheduler.hpp blob 46b7c25e522108aeff8a7f2f14fdeaa7acc906bb SHA256 7fc761896a84510ddc965f0e309994d6e5aafa2d46953140745570846ca99da4
- runtime_scheduler_test.cpp blob 8ac4b187efe85059a8392ec9f3c55c21d779b367 SHA256 2d689e500b495be386e93115fca4c73f3870a818afc63cdb315855c9c92e2f42
- test_runtime_scheduler_mutants.py blob d7676340f98d4d797869c8a985769e6b16a629b8 SHA256 57ba6c7a75a12d054718e4f058b759eee2dbf66310d0f7d708dc1b0d16331171
- maintenance_interlock.hpp blob 4859a3dd54867fc21a2e13ddc5f5fd7dc5d09b09 SHA256 1579e6e299ade598c67b9765ef2deeb1babfeb17190f1a8d704b0645ed854874
- maintenance_interlock_test.cpp blob 7adbce74fab8bc9fe98ebb8321ddb16da8a609fd SHA256 542c51543137b7ec3e0b4bf2aa6152b45e0dd857b0e55077140b0f0d124350fc
- test_maintenance_interlock_mutants.py blob 6f9890a3ed4977df9d74dbf9adc4855c3494b48f SHA256 775f3c2179316f2f8a42f33f1f84b07eb37078cd396fa0c8d4b852385b157fa2
- Repo CMake registration blob 2c8df132724caea01a903c8b901fa6385c0b0910 (not executed full); partial local CMake SHA256 74de4a643e99f74e7f0a4045e0b9377f125e5dbbb8e5ad6d620b8a6b3124f18a
- GCC/Clang final positive logs SHA256 9917f0379ab4bce6b57a66e7e1611f8267bdc17d84abdc7daef06efa3d2abace / 5c1fc3f3238c472d5642ae0cb1d6542cad7b5baa2c9401a4a2f46cf550f47ae7; GCC TSan 7f09260252836a9470737cc00854500b7e136a34d73f988f4cb06486135576a8; Node fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2. All remaining log hashes in archive manifest.
- Luma_EV-HOST-030_partial_snapshot.zip: 85 entries, 42 exact Git inputs, 96949 bytes, SHA256 3f6b81a0692862585565546259be6b00896b1b52ff2ee40a0035d4875400fae5. Reopened and all entry bytes compared. Preliminary/interrupted logs distinct from final runs.
HOST_EXECUTION partial. Direct Git DNS FAIL, SDK/cross tools absent; full repo CMake/CTest/guard, actual two static Node CLI, both target builds, HIL and CI NOT RUN. B02/B03/B05/B07/B09 open. No physical action, flash/erase/OTA, scope/budget/gate change, provisioning, paid action or merge.


## EV-REF-012 — Post-EV-HOST-030 static document regression
Input commit ea9c9fc60e79e191fe9942f6cc2d85eb2c29d68c. Both exact unchanged static scripts executed against 12 pinned remote documents in V8 read-only in-memory fs/path adapter. Positive decision and work plan PASS; 8+10 negative fixtures rejected at expected reasons. Existing IDs and DAG counts unchanged (92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges). See decision check ledger. HOST_MODEL only; actual static Node CLI/full checkout NOT RUN. No gate promotion.


## EV-HOST-031 — Bounded audio capture ingress and verified PCM ownership (partial)
Input parent 12fcff19b7e6173ac6f91142569608facfba2261; tested source commit 07580fe40358d89eebcc985004b6346376c7a990. Prior ZIP SHA256 3f6b81a0692862585565546259be6b00896b1b52ff2ee40a0035d4875400fae5 and SHA256 manifest verified. 47 local Git input IDs recomputed, matched source tree (46 initial manual comparison plus exact fetched output_driver_test hash corrected to 4578e04dcec77a47d00255e21155dffa8b4fdd35). Two unchanged audio contract/DSP headers transferred exactly, 3 new source/test inputs and 2 changed previous inputs. Linux x86_64 GCC14.2.0, Clang17.0.0, Node22.16.0, CMake3.31.6/Ninja1.12.1. Partial evidence-only build, not full repo. Commands from snapshot root:
```sh
# for c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma31-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma31-build-$c -j 4
ctest --test-dir /tmp/luma31-build-$c -V -j 4 -E mutants
python snapshot-build/run_mutant_slice.py . "$c" tests/unit/test_audio_ingress_mutants.py 0 5
# repeat slices 5 10, 10 15
# affected maintenance harness all 16: GCC slices 0 4,4 10,10 16; Clang 0 6,6 12,12 16
node tests/reference/operational_contract_models.js
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/main -I firmware/components/contracts/include -I firmware/components/platform/include -I firmware/components/resources/include -I firmware/components/audio_dsp/include firmware/main/tests/audio_ingress_test.cpp -o /tmp/luma31-tsan
/tmp/luma31-tsan
```
First direct fixture compile failed on deleted temporary Result::get(), corrected to named result, then 51 groups PASS both; added checked audio object minimum/revoke and failure cases, 59 groups PASS (direct logs preliminary), final 200 mute race iterations, 63 groups PASS. Initial GCC build call timed out, resumed incremental build and full positive partial CTest exit0. Clang build/positive CTest exit0. 14/14 uninterrupted positive CTest each compiler (12 binaries with strict C++20 ASan/UBSan, actual include guard 12 TUs/62 observed cross-module/public test edges, 14 guard fixtures). New 15 exact-exit mutant expected exits 1/3/6/9/25/26/28/20/14/22/23/24/53/42/55 each compiler. Initial Q15 mutant removed explicit sign subtraction but equivalent int16 conversion survived; replaced with genuinely wrong sign scaling, reran. Directly affected unchanged 16 maintenance mutants PASS both compilers in selection-only slices. Total 31 mutant scenarios each compiler; other prior mutation suites NOT RUN this increment. GCC TSan exit0 no observed diagnostic, includes 10000 controlled threaded hops with handshake and 200 publication/mute races, not exhaustive or native ISR proof. Clang TSan NOT RUN. Node operational CLI 42/42. No raw recorded PCM; all numeric words synthetic. 
AudioIngress supports 1..8 usable copied Q15 hops plus sentinel, exact runtime/capture token and first sample 0 then contiguous H256, positive monotonic end_us, overflow/size/full/fault veto, owner one-hop service in place via unchanged integer levels, value snapshot freshness and exact token, no raw PCM pointer output. Signed24 candidate numeric upper bits, Q15 floor, golden extremes/padding and 65536 upper codes exhaustive. Native actual alignment/timestamp/gap proof external. AudioCapturePort exact attempted token, consent and credits via actual MaintenanceInterlock/ExclusiveLeaseTable, checked sizeof ingress+port and supplied external cost, stale/revoke/failed capture requests stop, one-way mute, independent native stop/release plus local drain before logical clear and returning credits; no native physical proof, forensic zeroization or guaranteed producer scheduling. Existing producer lifetime and physical safety invariants remain; no auto restart or actual cross-task effect snapshot. Host sizes AudioBlock536/Features32/Ingress1=1152/2=1688/4=2760/8=4904/Port2=48 B both compilers. No measured target layout, timing, budget change or third frame.
- audio_ingress.hpp blob 4674e6a372659a9e5f55152c7edb778d182803d1 SHA256 57ad707ba810c788cb06a2a296a20dfd136aec81381aa8d9ef4c6025b5208764
- audio_ingress_test.cpp blob 804ac34c3374b6a03bce2f9a90eafd34a423a8da SHA256 a80a31541b7c0085a90aa04f3e27976e1b736fd2435bb77285c9ded009cd4359
- test_audio_ingress_mutants.py blob e5710536c5025558e813d5305184e6935459e0fc SHA256 3077b6b7aaa60a6a18030c282477a92b228532159a20d741fe17354f2b961f5d
- maintenance_interlock.hpp blob d5462d537cbb24a01945216b7b8c91630457dee4 SHA256 bacb9e7749e454febb5aff7bcb85417f60ed80104768b6e1c73fd2106b36d480
- maintenance_interlock_test.cpp blob e7e82788bc8767b471570b590b28434df4a7dbba SHA256 6e26bc34a183d7f3ee34b4fd330f3e02ccdf1df9f02138b632630d7a63b81cb6
- Repo CMake registration blob 9307fa92852d87ea2bb5178c263f69062295afc2 (full repo NOT RUN). Local partial CMake included in archive.
- GCC/Clang final positives SHA256 a6797553553e477ecdcac40c9b9a398e202015fe17ccdfa24d2bc0a8420c1304 / 821bae321ad3ed43157c098fa0b3b9028e785abae3372ca20e2a63cac1411c90; GCC TSan 4dc0f1dbe1341c5fdf752a062bec903f87b5ea3922f6ceba8dd68e36c8c4cf5a; other logs hashed in manifest.
- Luma_EV-HOST-031_partial_snapshot.zip: 77 entries, 47 exact Git inputs, 102830 bytes, SHA256 17eb058abedd8a558148b80c1bfec6a016126833b95a74de764ff242493884b3. Reopened and compared all entry bytes.
HOST_EXECUTION partial. Direct Git DNS FAIL; idf.py and cross compilers absent. Full checkout/CMake/CTest/guard, actual two static Node CLI, both firmware builds, CI and HIL NOT RUN. B02/B03/B05/B07/B09 open. No scope/budget/gate change, physical operation, flash/erase/provisioning, paid action or merge.


## EV-REF-013 — Post-EV-HOST-031 static document regression
Input commit c3b163a8fd236b02f6fd00e9d3181c64f76cc7dc. Both exact unchanged static scripts executed with 12 pinned remote documents in V8 read-only in-memory fs/path adapter. Positive decision and work plan PASS; 8+10 negative fixtures rejected at expected reasons. Existing IDs and DAG counts unchanged (92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges). See decision check ledger. HOST_MODEL only; actual static Node CLI/full checkout NOT RUN. No gate promotion.


## EV-HOST-032 — Streaming N512/H256 DSP preparation and feature mailbox (partial)
Input parent 5621270ec399bbeea8bcb1e1dfd06ded16acdc3a; tested source commit a55f41b4110613a46cda234bdf594bf66729e895. Previous ZIP SHA256 17eb058abedd8a558148b80c1bfec6a016126833b95a74de764ff242493884b3 and file SHA256 manifest verified. 51 final local Git input hashes recomputed, 50 initial remote tree comparisons plus corrected exact output_driver_test hash 4578e04dcec77a47d00255e21155dffa8b4fdd35; all 51 match. Four new, three changed input files, 44 unchanged. Linux x86_64 GCC14.2/Clang17, Node22.16, CMake/Ninja. Evidence-only partial build, not full repository. Commands from snapshot root:
```sh
# each c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma32-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma32-build-$c -j 3
ctest --test-dir /tmp/luma32-build-$c -V -j 3 -E mutants
python tests/unit/test_audio_stream_mutants.py . "$c"
python snapshot-build/run_mutant_slice.py . "$c" tests/unit/test_audio_ingress_mutants.py 0 5
# repeat 5 10 and 10 15
node tests/reference/operational_contract_models.js
# GCC TSan for both t=audio_stream and audio_ingress:
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/main -I firmware/components/contracts/include -I firmware/components/platform/include -I firmware/components/resources/include -I firmware/components/audio_dsp/include firmware/main/tests/${t}_test.cpp -o /tmp/luma32-$t-tsan
/tmp/luma32-$t-tsan
```
Initial 29 groups passed both; Clang reader observed zero successful reads so added deterministic initial read handshake. 30 then final 31 streaming groups with actual cross-thread mute; updated ingress67 groups including interlock-gated stream snapshot. Final GCC/Clang partial CMake build exit0 and 15/15 uninterrupted positive CTest each (13 strict C++20 ASan/UBSan executables, actual guard 13 TUs/70 cross-module/public test edges and 14 fixtures). One combined call interrupted during Clang CTest; separately rerun full positive suite exit0. 512 Hann coefficient comparisons and 128 deterministic windows/65536 Float64 sample comparisons; max absolute sample/RMS/peak errors 1.629403/1.345272/1.439807 Q15 units, each <=2 fixture tolerance. Constant DC zero output, opposite endpoints/headroom, overlap/clipping, gap/epoch/time, freshness/mute and fresh object/consent tests. No calibrated full-scale, spectrum or all-signal error bound. New eight mutation exact exits 1/3/3/6/7/8/18/22 each compiler. Direct affected 15 unchanged ingress mutants rerun all slices final exit0 each compiler; initial stale-deadline mutation anchor matched two clauses, kept existing harness and reversed equivalent comparison in new snapshot, reran both. Total23 mutants each; other prior mutation sets NOT RUN, available positives rerun. GCC final TSan audio_stream and audio_ingress both exit0/no observed diagnostic, controlled cross-thread ingress/mute and 20000 attempted mailbox publications; successes vary with contention, not delivery guarantee. Existing 65536 Q15 decode/10000 threaded hops/200 mute races rerun. Clang TSan NOT RUN. Node operational CLI42/42.
Actual owner-only StreamWindow retains previous H256, mean DC removal (not high-pass), Q15 symmetric Hann and half-scale, clipped raw endpoints, new AudioWindowFeatures; one-hop service no full window copy/heap, mailbox one CAS no spin, contention drops update and age veto. Exact token/health checks before/after read, owner port additionally checks interlock, actual consumer consent/lease validation at use and all-reader deregistration required. Owner-observed veto clears private previous hop, native stop/release and producer drain plus mailbox close/clear before credit release; logical clear only, no forensic erase. No actual FFT/ESP-DSP, spectral bands, same-composition restart, real I2S/RTOS/ISR, native physical proof or target latency. Both x86_64 compilers window544, feature32, mailbox40, ingress1/2/4/8=1736/2272/3344/5488 B, half-table512 B, no additional N512 buffer or RGB frame. Existing whole object resource admission, extra native/stack/table/FFT cost external.
- audio_block.hpp blob d2dd612464ccf85e1ce2c911c724ca117d9903cf SHA256 bd6eaacd6d399b6d10e4c2196f47a8d18bbf0db1da3f2b5027ae9483e146e1e0
- stream_window.hpp blob 49a3660812245caf8c309cb9d0c9cfa0b8a148bf SHA256 989c5d58e92e9e4f88520c9416f548af3ed5c7a09cc5ad3b77aad3a2fb9dcb5c
- audio_feature_mailbox.hpp blob a76f7dce13f7910f9531d46151d7f0e1e70ea622 SHA256 ca7bb13adda1a65b5eafa3ae3b9f3172aa8b4984349b432f8f33485971a0656d
- audio_ingress.hpp blob 66567530d6e57ad6ad9947b2a149632729fe4b55 SHA256 3beebd605e55044c7ba711f6049b07e6f9cfa7c1454841bb0b620cce5095e32e
- audio_stream_test.cpp blob d36a845c5540dd4edbde72ac82ed4d8607a9263d SHA256 137307538282d9d8489311ad202d7209e6b0407a5dc2602b76e0cc613b599f6f
- audio_ingress_test.cpp blob 38f7dd7299b5c83cae4a2dec5420ae62c0e0334a SHA256 099b9deb18355bb7ab10b116e73aabf84ac30936f93af63c8dbda7351e200113
- test_audio_stream_mutants.py blob ab6d50d7b17e917336c362f86caedbc899cc207e SHA256 b8a64f7ced90b992ea099934ab710f199bf21e4b7bf2d24c964e371ec9ef4f83
- Repository CMake registration blob 0a09393bbc89abd2b45c7d213ca1cdff3b6ecb3f (full repository NOT RUN); local partial CMake SHA256 b874db8924dd537838269bcad41d935a2c808e79fdcf420f1205960972b6200c
- GCC/Clang final positives SHA256 2c071d4ab7cf28eb72e3decf25f2db147e9deae5ef93cc75a6d9543fd04c462a / 06763b4f3bd9add6d871801702e16a305e9278f6f1875bf286ff8a02a12a9430; new mutant logs both 2b34cc855d3140b524099d840a5f61f52c2b1cf89bedb2792e22ddd73720b1d7; GCC final ingress/stream TSan cc24e9b117d279c5b6441b91d248ff2349107b8ddca10693e4ced509dd652dd8 / 1755b9aac58d42298b18ec98c06b69d7cdf58667d34242b5cee5f79fc8f4cf50; operational Node fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2; remaining logs in archive manifest.
- Luma_EV-HOST-032_partial_snapshot.zip: 96 entries, 51 exact Git inputs, 118748 bytes, SHA256 86a376bfd65f8b2dbafe869bcb9bbaf0a59318ec76c2ff3d020b6d47a3510627. Reopened and all entry bytes compared.
HOST_EXECUTION partial. Direct Git DNS FAIL, SDK/cross tools absent. Full repo checkout/CMake/CTest/guard, two actual static Node CLI, both target builds, CI/HIL NOT RUN. B02/B03/B05/B07/B09 open. No threshold/gate/scope changes or physical/paid/release actions.


## EV-REF-014 — Post-EV-HOST-032 static document regression
Input commit 7e4e7536014ac683d03c00de589fcafd84d1062e. Both exact unchanged static scripts executed against 12 pinned remote documents in V8 read-only in-memory fs/path adapter. Positive decision and work plan PASS; 8+10 negative fixtures rejected at expected reasons. Existing IDs and DAG counts unchanged (92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges). See decision check ledger. HOST_MODEL only; actual static Node CLI/full checkout NOT RUN. No gate promotion.


## EV-HOST-033 — Scoped Q15 spectral reference FFT and feature energy (partial)
Input parent 676a9da57acd9d52bc761ec1d0cae1620ca26320; tested source commit 6bcd6e797a354506f0cc808b839d6fa8f5f402c0. Previous ZIP SHA256 86a376bfd65f8b2dbafe869bcb9bbaf0a59318ec76c2ff3d020b6d47a3510627 and SHA256 file manifest checked. All 54 recomputed local Git input hashes match remote source tree (48 unchanged, 3 modified, 3 new). Linux x86_64 GCC14.2.0/Clang17.0.0, Node22.16.0, CMake3.31.6, Ninja1.12.1. Evidence-only partial build, not full repo. Commands from extracted snapshot root:
```sh
# for c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma33-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma33-build-$c -j 6
ctest --test-dir /tmp/luma33-build-$c -V -j 4 -E mutants
python snapshot-build/run_mutant_slice.py . "$c" tests/unit/test_audio_spectral_mutants.py 0 5
# repeat 5 10; stream harness 0 8; ingress harness 0 5,5 10,10 15
node tests/reference/operational_contract_models.js
# GCC TSan for t=audio_stream and audio_ingress:
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/main -I firmware/components/contracts/include -I firmware/components/platform/include -I firmware/components/audio_dsp/include -I firmware/components/resources/include firmware/main/tests/${t}_test.cpp -o /tmp/luma33-$t-tsan
/tmp/luma33-$t-tsan
```
Both direct strict sanitizer runs initially 30 groups and final41 groups exit0; added explicit saturation and actual capture/port/interlock minimum credit and stop-release proof cases. Final GCC/Clang partial builds exit0 and 16/16 uninterrupted positive CTest each (14 strict C++20 ASan/UBSan executables, real guard14 TUs/78 cross-module/public test edges and14 fixtures). 512 cosine coefficient comparisons, 12 deterministic synthetic signals and 6144 complex DFT/N bins versus independent Float64 DFT, max component error1.292969 Q15 units within predeclared5-unit fixture tolerance. 48 energy comparisons with independent Float64 DFT of exact prepared samples, independent fractional bin overlap and Hann/half-scale normalization; every case within max200000 Q30 units or 2% of oracle, max absolute error243035.254624 Q30. Silence and constant DC zero after preprocessing, separate DC/Nyquist endpoints, bass/mid/treble dominance, saturation rejects and invalid endpoint/backend/failure/epoch/gap/mute/age/default validity. Actual opt-in ingress/port/interlock credit minimum check and synthetic stop then release proof. No universal error bound or measured target DSP. New 10 exact-exit mutants 10/8/3/4/5/31/13/19/21/12 each compiler; unchanged affected stream8 and ingress15 mutants each compiler, all selection-only slices exit0. Total33 per compiler. Other prior mutation harnesses NOT RUN; available positive golden/ownership regression rerun. GCC TSan audio_stream and audio_ingress exit0/no observed diagnostic, exercises expanded feature mailbox and existing real thread hop/mute tests; no new spectral-specific concurrent test, Clang TSan NOT RUN. Operational Node CLI42/42. 
Portable opt-in reference only, fixed bounded complex workspace2048 B, one previous H256, no separate time-domain window copy, no heap or raw export. Nine half-scaled stages, natural order, status on saturation; one-sided normalized Q30 energy, bands60-250/250-2000/2000-10000, total includes DC/Nyquist, fractional overlap. No gain/perceptual mapping or production selection. Symmetric Hann/mean DC retained from EV-HOST-032, periodic Hann/15Hz filter candidate mismatch remains open. Whole-object resource credit includes workspace. Both host compilers sizeof spectrum40/features72/analysis2600/opt-in ingress2=4368/default ingress2=2312 B, cosine table258 B separately; no target memory/cycle measurement. Existing stop/delete/all producer-reader lifetime, physical privacy and trusted actual effect consumer/consent/lease revalidation remain required; no same-composition restart or actual SDK/ESP-DSP.
- audio_block.hpp blob aabefeea02534b70c2ddd6a25de24f8e37ee21b0 SHA256 bdbc1d56f8b873efa874ac2e3d72cb5c43230446feb5315fa0c660149e384e3e
- stream_window.hpp blob 38cb6ea2a04f37e610c52be445fc0a870f82697d SHA256 45bff8bdea449efa200441d3538dc09a44c319438c8445187c62cdba0a975f4b
- audio_ingress.hpp blob 06e5698086c1eacdc43f223ce9551b0b45a84c3b SHA256 77bfa8911bdcac925e784ba39677285565bc7e8d3878b1a6e34e7b2b28cca8b7
- reference_fft.hpp blob 1fa5aa3f6e23e4bed92975936211312f14c46985 SHA256 fc93a3d0a62e9340487d90969d59e8274ac46bc0e3d074602324b1305267411f
- audio_spectral_test.cpp blob 3d2abc5a4bb895a43b00b30cb026945a06c64744 SHA256 0ac5bdeaf50199ab7dbccef0694c766070191f441e7eec18a0b0bfe36bbdb69f
- test_audio_spectral_mutants.py blob f730e640e171128ef31da10803f088cab81d6e34 SHA256 1a84a86f1b814b601ead4c37c0670a83a94d796d5a719aab20dc5f44010371e7
- Repo CMake registration blob d5c92444fe55037d5141b0cf433139256634151e (full repo NOT RUN); partial CMake SHA256 e1047e29c77e47bf3515d615f944817e0763b5017f676a54c387af662adc46a8
- GCC/Clang positive log SHA256 1a2f8c47bcc47b303e13612d8f51b95f9096386c2b807ba4fed0ca589793a974 / 483bb2ee2efe1c429f719d2fe2a6423750ae44c8bfb05aff7132c89e2757c51b; GCC ingress/stream TSan cc24e9b117d279c5b6441b91d248ff2349107b8ddca10693e4ced509dd652dd8 / 7c6360ceef19366dd66ed1409d75706c66072791da1d5dd29a30cea2bdd2307b; Node fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2; remaining hashes in archive.
- Luma_EV-HOST-033_partial_snapshot.zip 84 entries, 54 exact Git inputs, 119167 bytes, SHA256 8b807fe92040dcf4259034a0e94f0fd68cf5b3e48846ca61f4b5f952a317756a. Reopened every entry and compared exact bytes. Includes evidence-only build, selection-only runner and current logs; prior size32 probe retained as context, not current size evidence.
HOST_EXECUTION partial. Direct Git DNS FAIL; SDK/cross tools absent. Full repo checkout/CMake/CTest/guard, two actual static Node CLI, actual ESP-DSP 1.8.2 and both target builds, CI/HIL NOT RUN. B02/B03/B05/B07/B09 open. No scope/budget/gate change, paid operation, physical action, provisioning, release or merge.


## EV-REF-015 — Post-EV-HOST-033 static document regression
Input commit 088acecc62491612b221e0e263c2a90da0658175. Both exact unchanged static scripts executed against 12 pinned remote documents in V8 read-only in-memory fs/path adapter. Positive decision and work plan PASS; 8+10 negative fixtures rejected at expected reasons. Existing IDs and DAG counts unchanged (92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges). See decision check ledger. HOST_MODEL only; actual static Node CLI/full checkout NOT RUN. No gate promotion.


## EV-HOST-034 — Reconciled audio feature consumer/dispatch and fractional modulation fix (partial)
Prior checkpoint 004edb52977b1b66b1aa55ac3033878b3e9dc1e0 advanced concurrently to 5347b4ec9d586455c2c9dc9fdc2bd323ae8d0c00 (15 changed files: 6 new, 8 modified snapshot inputs, CMake). Reconciled exact 14 source/test inputs and preserved entire parent tree; follow-up tested source 2f98b899a6025866dc5c8e6a0b0d6c677b0421b1, tree 687e86cd0c3012b85c830cac97da5d54c0d30583. EV-HOST-033 archive SHA256 8b807fe92040dcf4259034a0e94f0fd68cf5b3e48846ca61f4b5f952a317756a and all83 file manifest entries verified. 62 recomputed final local Git input IDs all match source tree. Linux x86_64 GCC14.2.0/Clang17.0.0, Node22.16.0, CMake3.31.6/Ninja1.12.1. Evidence-only partial CMake, not full repository. Commands from extracted archive root:
```sh
# each c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma34-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma34-build-$c -j 6
ctest --test-dir /tmp/luma34-build-$c -V -j 4 -E mutants
python tests/unit/test_audio_modulation_timing_mutants.py . "$c"
# selection-only runner for consumer 0:7,7:13,13:20; ingress 0:5,5:10,10:15;
# owner 0:5,5:9; scheduler 0:6,6:11; interlock 0:4,4:8,8:12,12:16:
python snapshot-build/run_mutant_slice.py . "$c" tests/unit/test_audio_consumer_mutants.py 0 7
node tests/reference/operational_contract_models.js
# baseline same timing fixture with archived original overlay, expected exit2
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all -I snapshot-build/baseline -I firmware/components/render/include -I firmware/components/contracts/include tests/unit/audio_modulation_timing_test.cpp -o /tmp/luma34-baseline
/tmp/luma34-baseline
# GCC TSan for t=audio_consumer, audio_ingress, audio_stream:
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/main -I firmware/components/contracts/include -I firmware/components/platform/include -I firmware/components/render/include -I firmware/components/audio_dsp/include -I firmware/components/resources/include firmware/main/tests/${t}_test.cpp -o /tmp/luma34-$t-tsan
/tmp/luma34-$t-tsan
```
Actual original header reproduced failure at assertion2 (sub-LSB lost with 1us interval), final fixture rerun against same baseline exit2. Final strict GCC/Clang ASan/UBSan 27 new groups, 65792 attenuation cases (256 codes ×257 factors); constant-target elapsed partition, direction reversal/settled target, stale/epoch/clock, repeated stamp changed selected amplitude, huge elapsed overflow. Candidate fixed-point carry resets on direction/target/neutral. Five new exact mutants 2/13/19/27/23 both compilers; unbounded elapsed mutant initially survived a less discriminating input, fixture corrected to delta=2^49, reran all. Existing consumer mutant release-duration anchor adapted to rising boolean without weakening expected exit2. Actual preserved consumer48 groups and dispatch43 groups both compilers (exact source blobs); capture/lease/scene/mute/protection/reader proof and fresh separate composition after old retirement; GRB expected codes from synthetic native backend, no physical waveform proof. 40960 DC recurrence samples max1.001977, periodic/symmetric coefficient errors0.743238/0.496208; HP gain15Hz0.708443, 1kHz1.001793; window RMS at15Hz symmetric/mean674 vs periodic/HP2447.265960; 1kHz2595 vs2602.355201. Fixture comparison only; no production change. Host modulator72 B, consumer200 B; no new pixel/PCM buffer or per-frame allocation. Full 19/19 uninterrupted partial positive CTest per compiler (17 strict sanitizer binaries, actual guard17 TUs/112 observed edges/14 fixtures). 5 new +20 consumer+15 ingress+9 owner+11 scheduler+16 maintenance exact-exit mutants each, total76/compiler; selection-only slices complete, one combined Clang last maintenance slice timed out, separately rerun 12:16 exit0. Other prior mutation harnesses NOT RUN; available positives rerun. GCC TSan consumer, ingress, stream exit0 no observed diagnostic; Clang TSan NOT RUN. Node operational CLI42/42. Native proof, actual worker/task/physical stop, local consent issuer, same-runtime restart, ESP-DSP 1.8.2 and actual target qualification open.
- audio_modulation.hpp blob 4130b97f366a0899e80d6f3c181fb5431757cf2b SHA256 6b83a7f1fff0f3123935f4f6febd14ae9ceca3b9691343cea6e913c0a73f2443
- audio_modulation_timing_test.cpp blob 1db283e3ceb6b86c3cef4c0812e8439369c96141 SHA256 a1349db56b7f97ebc0ce6b7e49aa6cbee5ffd74508a20b33da2aea81e1c671e8
- test_audio_modulation_timing_mutants.py blob 92e9e3b7283fe8522bd30e133dbd260e8bdae309 SHA256 4ba4e6b740d6253878c9752bcee005ed28b993ab541058f8a04903fadfd6b3eb
- test_audio_consumer_mutants.py blob 002deb1e298e205a48949327a7c99ef5410800b6 SHA256 afdc676e4b0c33131747d2dde5fdc4338a8fe21b295b1d702e374de5b7078bfd
- Repo CMake registration blob 75c1233183a73270f80c105b6e5ce47776c4f8b3 (full repo NOT RUN); partial CMake SHA256 0f41d12bf4b2268ce4e00bf29061d83583fc0b2926f621dd257ddd7b99a05f1d
- GCC/Clang positives SHA256 b8f8666fc0db18c3ab05d404980ba85409ca387b6f3569cb031839aa450e288e / 5beea6055e1482295dd99408f42de978cdc8f13b16fa3eae03ed48b4b89b0323; consumer/ingress/stream GCC TSan 0deeed8c3d310c95760b8766e836592e3c13df447709c350910f56eb7f331bad / cc24e9b117d279c5b6441b91d248ff2349107b8ddca10693e4ced509dd652dd8 / d553bd756deb0dc4f72353660dbe8e7878a1944767baf2a56010fe1d56b50707. Baseline final log c2af8ccdd23682fbd68be0f6d9753ae5197f10fc8c7a247151ba5fd8986b7066.
- Luma_EV-HOST-034_partial_snapshot.zip 116 entries, 62 exact Git inputs, 147101 bytes, SHA256 43d3d26d4e1422912b16434915d8dd93b7aafb7c74086afacb3c62f230839e69. Reopened all entries and byte-compared; original baseline header archived separately from current repo inputs; logs and reproduction instructions.
HOST_EXECUTION partial. Direct Git DNS FAIL, SDK/cross compiler absent. Full repo CMake/CTest/guard, actual two static Node CLI, actual target builds/CI/HIL NOT RUN. B02/B03/B05/B07/B09 open. No gate/scope/threshold change, physical/paid/provisioning/release action or merge.


### EV-REF-016 — Post-EV-HOST-034 reconciled document regression
Input commit 90928209e7141f47bf737f4abb612faad5187fb6. Exact unchanged decision_consistency.js (9c39fb5f2448efd8e2c52b0403e060467c14191d) and work_plan_consistency.js (4622bc3c60cbed266e9614ab0d431be6eff13213) executed in V8 read-only in-memory fs/path adapter with 12 pinned remote documents. Both positives PASS; 8/8 and 10/10 negative fixtures rejected at expected reasons. 92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges unchanged. HOST_MODEL only; actual two static Node CLI/full checkout NOT RUN. Operational Node CLI42/42 under EV-HOST-034. No gate promotion.


## EV-HOST-035 — Same-runtime authorized audio capture lifecycle (partial)
Parent c1b5035503aecbb71d8f3ea490a19fc97793025b, tested implementation eb6be98967727bc5e7148f02ec4dfc540e0375bd, final test harness cf4c97edc983e2a335e496597dd53dbcb2947b43, tree 548b750193f0306e9aa821376e053e6792a52d54. Prior ZIP SHA256 43d3d26d4e1422912b16434915d8dd93b7aafb7c74086afacb3c62f230839e69 and all115 manifest inputs verified directly from 116 entries. 65 final local Git input hashes all match remote tree. Linux x86_64 GCC14.2.0/Clang17.0.0, Node22.16.0, CMake3.31.6/Ninja1.12.1. Commands from extracted snapshot:
```sh
# each c=g++ and clang++:
cmake -S snapshot-build -B /tmp/luma35-build-$c -G Ninja -DCMAKE_CXX_COMPILER=$c
cmake --build /tmp/luma35-build-$c -j 4
ctest --test-dir /tmp/luma35-build-$c -V -j 4 -E mutants
python tests/unit/test_audio_restart_mutants.py . "$c"
# unchanged runner selection-only where needed, e.g.
python snapshot-build/run_mutant_slice.py . "$c" tests/unit/test_maintenance_interlock_mutants.py 0 8
# interlock 8:16; consumer 0:7,7:13,13:20; ingress 0:8,8:15; scheduler and stream full
node tests/reference/operational_contract_models.js
# GCC TSan t=audio_restart and audio_stream:
g++ -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -pthread -fsanitize=thread -I firmware/main -I firmware/components/contracts/include -I firmware/components/platform/include -I firmware/components/render/include -I firmware/components/resources/include -I firmware/components/audio_dsp/include firmware/main/tests/${t}_test.cpp -o /tmp/luma35-$t-tsan
/tmp/luma35-$t-tsan
```
Final 66 new assertion groups; 34 successful capture lifetimes in main fixture using one address, old epoch and stale consumer/decision veto, two actual threads holding previous ingress through mute then join before reader proof. Actual portable scheduler/output owner/lease/ingress/consumer and synthetic native backend; no physical proof. Held stop/release/readers, fresh grant/epoch/lease, consent generation replay and expiry, initial boolean path unsupported, insufficient credits and unbound absence rollback, ambiguous native attach failure global drain, start-time mute/protection/expiry and no auto ON/LED arm preservation. Final host sizes ingress2312, restartable port2360, interlock88 B. Whole resident port charged once through checked Scheduler::credits; separate external dynamic minimum, no reclaimed resident RAM. Existing legacy one-shot and separate fresh-composition positive tests preserved. Initial53, then60, final66 groups. Initial combined build interrupted, resumed. First Clang partial suite failed audio_stream_test (exact assertion exit not recorded), direct rerun passed; prior test required positive successful writes during contended access despite legitimate all-dropped writes. Strengthened fixture with deterministic two-value handoff and retained 20000 contention attempts, no mailbox implementation change. Final GCC/Clang strict C++20 ASan/UBSan 20/20 uninterrupted positive partial CTest each (18 binaries and actual guard18 TUs/124 edges/14 fixtures). Final new mutation harness 13 exact exits 4/5/6/21/22/12/17/24/1/52/55/38/58 each compiler: 12 original final cases all PASS, new credit-only case plus cutoff repeated final slice11:13. Initial removed expiry mutant failed compile unused parameter, corrected replacement and rerun, not counted. Old ingress minimum anchor became ambiguous due second equivalent check; narrowed to legacy branch and added separate restart minimum mutant, 15 ingress cases complete (0:8 old unchanged entries, 8:15 final). Also 11 scheduler+16 interlock+20 consumer+8 stream exact-exit mutants each; total83/compiler. Other prior mutation sets NOT RUN. GCC restart and stream TSan exit0, no observed diagnostics; Clang TSan NOT RUN. Node operational CLI42/42.
- restartable_audio_port.hpp blob 603daa35091f8e16343bde3e17ab2fce194cece0 SHA256 64f1e3dfabd193b757a7fdbbeb3c938f9143ce148288c1ab84e7ed10511f106d
- maintenance_interlock.hpp blob 7ea6b302187d18bd697b2e70dd3211e7059fa9bc SHA256 d82317713fb55641af21784dbfe1cfbd8ddeecbdb7f35b2948d82fe0941758da
- runtime_scheduler.hpp blob 191e97d32a421bbed2eaf8135592d03d62485494 SHA256 b295b21874d3bcf3541a2fd501efdf012baa89c5496170135a9e81c98440a7bd
- audio_restart_test.cpp blob 8f3ebf2b9d3094c580e3efe41765184d788f8440 SHA256 a52fc32560d20d20811c97c2464c57bbdcacdecbbb0aaba5663b2a94c1db8cb4
- audio_stream_test.cpp blob 63260be75aac46dd1276972039943640ae0f4d98 SHA256 f0e41e472bad3fd978e74922f6826054970f7176a784366bb40ca492a6eb6490
- test_audio_ingress_mutants.py blob 96ed4a29332ca3d0729ae8efb4c4d165ec77b057 SHA256 a8a419125ec10ff6f3d8f80af98ae3c2cfbc8483433ac0d5ba5f3eec00184150
- test_audio_restart_mutants.py blob 79356b96598ae512cedaeb386b3fb89c4dde7fe9 SHA256 8d49aadfd0cfe6a7fd163be4e4b606461f97b10084650baa52690b73527ca4ce
- Repository CMake registration blob 14c448a819f2722437e37eec971ce4e4f8cb260c (full repository NOT RUN). Evidence-only build in archive.
- Final GCC/Clang positive log SHA256 3b66b087ec1cd421b6cecd5041ddd971048ef8bbf7583d72369af4df04ff285d / cb6491d6860574462d75390e473a1a52cca749f76786eb13e0c00d98d90ca8ee; restart/stream GCC TSan 0f0b312ef80239b5b2b9c33fab94ac481ea9eaa9b055b01445d073218ce6c2dd / a97281bafb1bd447cb763c706356940115747ee3302a5ae1f35fb4245b034d37.
- Luma_EV-HOST-035_partial_snapshot.zip 137 entries, 65 exact Git inputs, 165780 bytes, SHA256 eb6fe3242c1c0d0f016cb8d6de2991235ecb8fbd578167646fbdf284c2d19ceb. All entry bytes compared after reopening. Initial failed/interrupted runs retained, final logs identified in README and manifest.
HOST_EXECUTION partial. Direct Git DNS FAIL, idf.py and cross tools absent on PATH. Full repository CMake/CTest/guard, actual two static Node CLI, actual native I2S/ESP-DSP, both target builds/CI/HIL NOT RUN. Real local consent issuer and native proof/lifetimes remain unimplemented. B02/B03/B05/B07/B09 open. No gate/scope/threshold changes, hardware/paid/provisioning/release or merge.


### EV-REF-017 — Post-EV-HOST-035 static document regression
Input commit 02379c372c7c4b00efc10d9cc88d3fe1cba62ef9. Exact unchanged decision_consistency.js (9c39fb5f2448efd8e2c52b0403e060467c14191d) and work_plan_consistency.js (4622bc3c60cbed266e9614ab0d431be6eff13213) executed in V8 read-only in-memory fs/path adapter with 12 pinned remote documents. Both positives PASS; 8/8 and 10/10 negative fixtures rejected at expected reasons. 92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 nodes/32 edges, 16 packages/225 tasks, 31 core/35 total package edges unchanged. HOST_MODEL only; actual two static Node CLI/full checkout NOT RUN. Operational Node CLI42/42 under EV-HOST-035. No gate promotion.

### EV-HOST-036 — Exact local consent and bounded owner command admission (partial)
Parent fe351cb2d896fcec80123f342cf806950af2d6e5. Exact tested Git blobs: audio_start_grant.hpp 1840e3ddb47a4ce589ec831b9f4ca16d95dc663a; local_consent_authority.hpp a28a5d7184a1561694a19063575c909ae9d4a385; owner_command_admission.hpp e8a7041158ba9ebd6e1ca579862bed8ef8bcd926; maintenance_interlock.hpp c14887627d2d30210dc6b84b1a864bd3a6f333fb; consent_admission_test.cpp f9b02dc26db1725d524c4794ca420543877ac5e3; test_consent_admission_mutants.py c05344cda1724a430ac05035e52e27113d8ab55b. Interlock grant extraction only. 11 exact unchanged input blobs listed in archive manifest.
HOST_EXECUTION x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror, ASan/UBSan nonrecovering. Partial CMake/Ninja/CTest 4/4 uninterrupted each: 126 new assertion groups and 64 FIFO wrap cycles, control stamp 972 exhaustive+4 uint64 cases, light intent 27 groups+508 counter advances+256 enum cases, ledger17 groups+255 sequences. 38/38 exact-exit UBSan mutants each compiler (each builds and exits at named assertion, not compile failure). Sizes authority160 B, gateway2 312 B, fixture-only. TSan NA for new single-owner fixture; old threaded tests NOT RUN. No actual RuntimeScheduler/RestartableAudioPort/consumer integration in new fixture, real native identity/ACL, physical stop/delete/readers, light transaction or adapter network proof. No raw PCM or auto ON/restart.
Commands: cmake -S host036 -B build -G Ninja -DCMAKE_CXX_COMPILER=g++ (repeat clang++); cmake --build build; ctest --test-dir build --output-on-failure -V; python tests/unit/test_consent_admission_mutants.py . g++ (repeat clang++; logs split 0:19 and 19:38). Repository CMake registration added, full repository NOT RUN. CTest log SHA256 GCC ab2100c34a00f1f05531eb411d3bdb3c6cdad62d46d04c686d24e9da8b114599; Clang 7ca8710444ed41045bec3517c2e3ddd38b98700a05d4c336cbf47468b22bbc41. Mutant log hashes each compiler e8dfa42cbbd18912995b61636721b700821527ab04c6da5b6e9aafd73b19a051 and cada96a4f94528ebd5c234d1e192a42b59d17bcd72acd21852a304473c22d6ac.
Luma_EV-HOST-036_partial_snapshot.zip SHA256 3033c331b40fc37e2eef5536a05327611d142d27d0d9f2558bd4fab802e6cec7, 28 entries/17 exact Git inputs. All entry bytes rechecked after reopening. Direct Git DNS FAIL; SDK/cross tools absent. Full guard, all Node CLI, full prior suites, native SDK/ESP-DSP, target builds, CI/HIL NOT RUN. B02/B03/B05/B07/B09 open. No scope, gate, numerical budget, physical, paid, provisioning, release or merge changes.

### EV-HOST-037 — Scoped native admission and logical intent ledger transaction (partial)
Parent 46c344fea15395db792e9a508cb0c9882b9fb5f8. Exact tested changed Git blobs: owner_command_admission.hpp aeb5d832a8eb7abb5aadfd91ab9c86ccc6e9e2ac; ledger_light_commit.hpp 57cd1cddcc83a4d0a2ba874feb41e91ceee36703; scoped_request_admission.hpp 5ed7db726d115cbf77119358bc20dbe54e946f33; scoped_transaction_test.cpp dc9e66e1a35c344c241915e1ab05997503cc2f8d; test_scoped_transaction_mutants.py f09eaeef197872043a1edf4563532c00989d7618. Unchanged 20 exact Git inputs in archive manifest. Previous EV-HOST-036 ZIP SHA256 verified and 27 manifest entries/17 Git inputs verified.
HOST_EXECUTION x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror, ASan/UBSan nonrecovering, CMake3.31.6/Ninja1.12.1. Final 5/5 partial CTest each, 70 new assertion groups+253 counter advances, existing 126 groups/64 FIFO cycles plus control stamp/intent owner/ledger regressions. New mutants initial 19/23 each: principal scope, isolated cache saturation and wrong-owner fixtures not discriminating, redundant wrapper epoch check survived because gateway/key independently rejects. Strengthened three fixtures, removed equivalent mutant (positive epoch test retained); final 22/22 exact assertion exits each. Prior 38/38 exact exits each; first combined command Clang timed out before output, separate rerun exit0. Total final60 mutants/compiler (120 both), no compile-failure counted. Actual host compiler include guard5 TUs/21 observed edges/14 fixtures each. Exact operational Node CLI v22.16.0 42/42. TSan NA for new serialized owner fixture; previous threaded tests NOT RUN. Native identity/ACL/mute synthetic in new fixture, previous actual portable authority/interlock/issuer and synthetic native proof separately rerun. No actual scheduler/RestartableAudioPort/consumer integration, boolean-start bypass closure, wire adapters or real applied scene/native transaction. No target measurement or gate promotion.
Host fixture object sizes ScopedRequestAdmission<2,2,1>=624 B, LedgerLightCommit=96 B both compilers, excludes shared ledger/auth/mute and external costs. Native request ID uint64 internal, exact scope/payload/expiry; no live eviction, no cached normal rejection, receipt is admission not applied. Safety saturation unrecorded OFF/mute executes and unknown native normal IDs held until expiry horizon; no dedup guarantee for unrecorded safety. Ledger old/new shared peak logical credit accounting and rollback, wrong runtime veto, no-op avoids replacement credits; actual scene/DMA/physical proof not inferred.
Commands in README: cmake -S host037 -B /tmp/luma037-compiler -G Ninja -DCMAKE_CXX_COMPILER=compiler; cmake --build; ctest --test-dir ... --output-on-failure -V; python tests/unit/test_scoped_transaction_mutants.py . compiler; python tests/unit/test_consent_admission_mutants.py . compiler; real host_includes.py and fixture CLI; node tests/reference/operational_contract_models.js. Final GCC/Clang CTest log SHA256 aa7a6929bb127a51c8a19be8f5375271cf1f4de9a761c747ddaf2649302d1cfa / 3b423f97ff658068b25388f6227abdfafd3d61725170f2c15b7dcf7272ee8c64. New mutant log both SHA256 786b772ebdd5adcaeb98882d517de0049b5b6c22a7a0c5da5f4949047a7ceb58; prior mutant log both 2b3dcd80ae84c646e3e423aa5f1c46fcd208f8b68657a4d865ab53ab869faf3b; Node fc8c3bff6f50f304b4c170861d3516143b80a42508a9491802c758f8805b56b2. Initial failed/incomplete logs retained. Luma_EV-HOST-037_partial_snapshot.zip 63 entries/25 exact Git inputs, 63722 bytes, SHA256 8408141b8a46677cbeb3bbd982a2471a3fa2b2d335709c60c93aff86b87e22c3. All ZIP entry bytes verified on reopen. Full checkout/guard, repository CMake registration execution, two actual static Node CLI, EV-HOST-035 broad/TSan regression, SDK/cross builds/CI/HIL NOT RUN. Direct Git DNS FAIL, SDK/cross tools absent, prior 035 archive not accessible and dependency retrieval reached connector tool-call limit. B02/B03/B05/B07/B09 retained; no scope/budget/gate/physical/paid/provisioning/release/merge changes.

EV-REF-018: post-EV-HOST-037 static document regression at input commit 0c3def86560d4963f2b17058fa722695968c1645. Exact decision_consistency.js (9c39fb5f2448efd8e2c52b0403e060467c14191d) and work_plan_consistency.js (4622bc3c60cbed266e9614ab0d431be6eff13213) executed in V8 read-only in-memory fs/path adapter with 12 pinned remote documents. Both positives PASS; 8/8 and 10/10 negative fixtures rejected at expected reasons. 92 research, 51 F, 30 A, 38 R, 11 E, 34 HA, 123 refs, 15 groups/32 edges, 16 packages/225 tasks, 31 core/35 total package edges unchanged. HOST_MODEL only; actual two static Node CLI and full checkout NOT RUN. Operational Node CLI42/42 under EV-HOST-037. No gate promotion.

### EV-HOST-038 — mandatory stable capture authority, actual scheduler restart (partial HOST_EXECUTION)
Parent 29f0bcde552ca58b35d0227b5f2211324465c9a3. Previous EV-HOST-037 ZIP SHA256 verified (25 Git inputs); reconstructed 22 exact source inputs. Changed final tested Git blobs: audio_start_grant.hpp 2b1c979d9a8cd99b74a1a3405c280fae297f1d27; local_consent_authority.hpp 125cb83b79a2c2d83129d2a51ff3f18eab5abff0; maintenance_interlock.hpp 9f8be93f239001d6588877d524e20814bc541f37; restartable_audio_port.hpp 92e224195526510aad8eab8161655b3db5386f38; runtime_scheduler.hpp b2ad2f9e8a49d74ae4869e7e01ce3b4ff76e3e12; consent_admission_test.cpp 515f5fa365d721451a5f2d52548d793e476ba0e6; audio_restart_test.cpp 632a0f3b9658842c41769eb51577be48c8f4b36b; test_consent_admission_mutants.py 13649891c2db8c038aaf201c20cdccb3c5df8906; test_audio_restart_mutants.py e36b6f93c5a90349acb1cebab66590598f671951.
Actual x86_64 Linux GCC14.2/Clang17 strict C++20 -Os, ASan/UBSan, no RTTI/exceptions, warnings-as-errors, CMake3.31.6/Ninja1.12.1: 6/6 CTest per compiler. Restart 80 groups (34 same-runtime capture lifetimes main sequence); consent 144 groups/64 FIFO wrap; scoped transaction 70 groups/253 counter advances. Actual GCC TSan restart PASS. 35 consent +22 scoped+14 restart exact-exit mutations each compiler. Initial consent 31/37; corrected first assertion expectations/compile anchor, removed 2 redundant cases (expiry and sealed checked by independent gates), final35/35. Restart initial anchor ambiguity, then 12 exact exits before idle service expected9/actual11; corrected expected11 and reran last2 using same harness slice [12:], both exact. Combined14/14 not single uninterrupted final run. No compile failure counted. Guard6 TUs/36 edges/14 fixtures each; Node operational42/42. Actual native verifier and native stop/delete/reader proof synthetic. Stable raw boolean start closed, historical nonrestartable one-shot still remains/unqualified. Exact consent scope/authority/interlock, sticky revoke, idle service, no automatic ON/mic restart, reader proof retention. Actual scoped gateway and frame-boundary scene transaction pending.
Archive Luma_EV-HOST-038_partial_snapshot.zip SHA256 1ce87c0c32af246d0e83310cf2a8bba5593a191e555f9c6e41d60a1881dd10da, 91 entries/48 exact Git inputs, 117592 bytes; manifest + commands + raw logs including initial failures, verified all entry hashes after reopen. Commands: cmake -S host038 -B /tmp/luma038-fullgcc -G Ninja -DCMAKE_CXX_COMPILER=g++; cmake --build ... -j4; ctest --test-dir ... -V --output-on-failure; repeat clang++; actual mutation scripts with root and compiler; GCC restart -fsanitize=thread; actual guard and Node CLI as README038. Full repo checkout/CMake/guard, two actual static Node CLI, other transitive regressions, native SDK/target/CI/HIL NOT RUN. Direct Git DNS unavailable, SDK/cross tools absent. B02/B03/B05/B07/B09 retained. No gate/scope/budget/physical/paid/provisioning/release/merge changes.

### EV-HOST-039 — portable one-shot capability migration (partial HOST_EXECUTION)
Parent b8b729654d3a7eff29a9416f3ced1bff7cfbf480; prior archive SHA256 1ce87c0c32af246d0e83310cf2a8bba5593a191e555f9c6e41d60a1881dd10da verified 90 manifest entries/48 Git blobs. Local tested source changes: maintenance_interlock.hpp 2b81e3c8a0399b110337b0b274eb66d761993c10; audio_ingress.hpp 4f258bef73bf7c4b4ad142a1ed164fa6a2da9baf; tests local_consent_fixture.hpp 78f2e2e6f7d0bc5d69c6278c3ee44e3844463920; maintenance_interlock_test.cpp 66c7f549a067bdfdaa4ad098ffcfa6544e86f8ea; audio_consumer_test.cpp 8073f28a4a8a4a3ad56f139f5b2baa71cb0388f5; audio_dispatch_test.cpp 21b47cbc4a87344211b84be0595b7f39897a1e67; audio_ingress_test.cpp 1e5a429e7e0e486c1d05ff63df51c7329d76e3b0; audio_restart_test.cpp be08a66511581d998d00ac95b6d9100da901149b; audio_spectral_test.cpp e66d8cbff5fe72040d13f7008e5ce2547a41027c; mutation harnesses maintenance 962e0098b730aacd84c5aede108df18c977997c8, restart 2ccd020ed998997ebac9a3c23d124ad58b64c569, ingress 16d987700723bb96d9b8ad7087da29c02407f9db.
Linux x86_64 GCC14.2/Clang17 strict C++20 -Os ASan/UBSan, CMake3.31.6/Ninja1.12.1 11/11 each; 144 consent/64 FIFO wraps, 70 scoped, 75 maintenance, 80 restart/34 lifetimes, 50 consumer/40960 DC samples, 43 dispatch, 70 ingress/65536 Q15/10000 threaded hops, 44 spectral/6144 DFT bins. Actual GCC TSan restart+ingress exit0. Selected exact-exit mutants per compiler 34: maintenance18 (GCC first12+tail6, Clang first13+tail5; interrupted first batch and exit0 tail), restart13 (old unavailable boolean API replaced by compile-time negative interface tests), ingress3 ([12:15], first parallel timeout both, isolated reruns exit0). No timeout or compile failure counted. Partial guard11 TU/96 edges and14 fixture each, corrected missing-args fixture invocation; Node operational42. Other full mutant suites not completed; actual two static Node CLI/full repo build/guard/CI/SDK/targets/HIL NOT RUN. Native local identity and physical proof synthetic. No gate or budget changes.
Archive Luma_EV-HOST-039_partial_snapshot.zip SHA256 2eb2d0b0820ac8d0f06a26ff6a18bb2d1c8f58e8a0cd9a85a63b351136ca29d2, 153108 bytes, 127 entries/59 Git inputs, manifest039.json, README039.txt and actual commands/logs including initial failures. All entry hashes verified after reopening. Commands: cmake -S host039 -B /tmp/luma039-fullgcc -G Ninja -DCMAKE_CXX_COMPILER=g++; cmake --build ... -j4; ctest --test-dir ... -V --output-on-failure; repeat clang++; selected mutant scripts, guard, Node and TSan commands in README039. Real native scope, scene resource/command composition and target evidence remain pending. B02/B03/B05/B07/B09 remain open; no paid execution/merge.

### EV-HOST-040 — integrated portable runtime control and TX-free logical scene transaction (partial HOST_EXECUTION)
Parent e4558d7cc516a2972fa3f4564fb6b2c10102d0db. Prior EV-HOST-039 ZIP SHA256 2eb2d0b0820ac8d0f06a26ff6a18bb2d1c8f58e8a0cd9a85a63b351136ca29d2 verified 126 manifest entries and 59 Git blobs. Exact final changed tested blobs: runtime_control.hpp 4f5e616373432062af87bc329c020b34e29b781a; runtime_scheduler.hpp dffac6d581eedd3479e8a5ad6869d2e1ac2c3200; reservation_ledger.hpp a15390c55100635e36c9dd0fb01b0ecc7bf85172; runtime_control_test.cpp 951d4d67163933c74d6606dbfd7a839ed6a87d92; test_runtime_control_mutants.py 19bb11564f3ba3280196909f875f72087dd3bceb; test_audio_consumer_mutants.py c037013721d77663e8b3ab1bf3eb1d84b1851ffa (optional slice, unchanged full list). Existing LightSceneOwner, scene test/mutants and spectral mutant script restored from exact pinned blobs.
Linux x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror ASan/UBSan nonrecovering; CMake3.31.6/Ninja1.12.1 13/13 each (initial12/12 before independent scene test). Integrated75 assertion groups, independent scene130560 preparation combinations+23 groups. Existing 144 consent/64 FIFO wraps, 70 scoped/253 counter advances, 75 maintenance, 80 restart/34 lifetimes, 50 consumer/40960 DC samples, 43 dispatch, 70 ingress/65536 Q15/10000 threaded hops, 44 spectral/6144 DFT bins rerun. New 14 exact-exit UBSan mutants each, prior 105 each (35 consent,22 scoped,15 ingress,20 consumer,10 spectral,3 scene), total119/compiler=238; GCC consumer initial14 exact exits then timeout, Clang first10 and next4 then timeout, both last6 isolated exit0. No compile error/timeout counted. GCC integrated control TSan exit0 (thread protection notification); first combined guard+TSan timeout during build, isolated rerun PASS. Actual final host compiler guard13 TU/116 observed edges each, 14 fixtures each; combined final Clang guard timeout then isolated PASS. Node operational CLI22.16.0 42/42. Older maintenance/restart mutation suites not rerun this increment (positive tests rerun), full repo CMake registration/guard, two actual static Node CLI, other broad regressions, SDK/targets/CI/HIL NOT RUN. Host auth and native TX/I2S/reader/cutoff observations synthetic.
RuntimeControl host sizeof1432 B, Scheduler96 B. Private intent/gateway/scene, exact one-time runtime facade binding; logical ledger metadata old+new TX-free scene commit, failure preserves old eligible scene, independent OFF/mute and blackout credit retention, no auto ON/mic restart, clean runtime retirement returns metadata. Actual root, trusted wire adapters, allocator/effect renderer, measured unified budget/cadence and physical proof pending. Arm rejection after logical scene commit leaves historical scene but no live output, not native atomic apply. No product TTL/credit/capacity lock.
Archive Luma_EV-HOST-040_partial_snapshot.zip SHA256 bd14c929c3c527a7f6278ab84b4715f68a128850c2083052de16e0b863c3dad7, 173319 bytes, 149 entries/66 exact Git inputs, manifest040.json/README040.txt and actual logs including partial/initial failures, all entry hashes verified after reopen. Commands in README040: cmake -S host040 -B /tmp/luma040-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++; cmake --build ... -j4; ctest --test-dir ... -V --output-on-failure; repeat clang++; actual sliced mutation scripts, guard, Node and TSan. Direct Git DNS unavailable, SDK/cross tools absent; B02/B03/B05/B07/B09 open. No scope/budget/gate/physical/provisioning/paid/release/merge changes.

### EV-HOST-041 — shared aggregate ledger and maintenance seal (partial HOST_EXECUTION)
Parent f94685f365d79c75e5f160ae7b5587d6b7501f01. Prior EV-HOST-040 archive SHA256 bd14c929c3c527a7f6278ab84b4715f68a128850c2083052de16e0b863c3dad7 verified 148 manifest entries/66 Git blobs. Final tested changed blobs: reservation_ledger.hpp 4dbb67748680ea42f738694c4dd0647fcadcd87e; exclusive_lease.hpp 7181a6a57a8d733bb3620199add8b42e6509725a; maintenance_interlock.hpp 9391ddb9ecec4bb4eceab0b459897e1bde404116; runtime_control.hpp 8731c915aff8399cdab1556dc880dc67c91b913c; runtime_control_test.cpp 96eecde84881f31548c331ef121bf6f1531babc6; test_runtime_control_mutants.py aa94af3db222f804ea7387d73febc6d19cbbb31f.
Linux x86_64 GCC14.2/Clang17 strict C++20 -Os ASan/UBSan nonrecovering, CMake3.31.6/Ninja1.12.1 final13/13 each; 97 integrated assertion groups (22 added), all previous positive tests including independent scene130560 combinations+23 groups. 51 exact-exit mutants per compiler: 20 integrated (6 new), 18 maintenance,13 restart; final selected suites rerun after seal change. No timeout/compile failure counted. Initial 93-group/18-mutant interim results retained; combined final build timeout after GCC, isolated Clang retry PASS. GCC integrated TSan exit0; final actual partial guard13 TU/116 edges/14 fixtures each, Node22.16 operational42/42 unchanged script before seal-only final change. Shared issuer272 B, ledger232 B, RuntimeControl1432 B, scheduler96 B host observations; fixture external cost includes issuer. No product slot/TTL/budget lock. Exact identity, single shared issuer, tagged native credit, aggregate competition, proof retention and seal both domains tested. Exclusive quiescence is distinct from logical metadata retirement. Real native root/destruction/allocator/effect renderer/transport/auth/proof and measured target cadence/peak pending. Other broad mutant suites, two actual static Node CLI, full repo checkout/CMake/guard, SDK/targets/CI/HIL NOT RUN.
Archive Luma_EV-HOST-041_partial_snapshot.zip SHA256 633892ed78c974c5f41f833e794989af73f495ef36ea400e297f459775a52c75, 171433 bytes,133 entries/66 exact Git inputs, manifest041.json/README041.txt and logs. All entry hashes verified after reopening. Commands in README041 (cmake -S host041 -B /tmp/luma041-gcc -G Ninja -DCMAKE_CXX_COMPILER=g++; cmake --build ... -j4; ctest --test-dir ... -V --output-on-failure; repeat clang++; sliced mutation, guard, Node, TSan). Direct Git DNS FAIL; SDK/cross tools absent. B02/B03/B05/B07/B09 open. No scope, budget, gate, paid, physical, license, provisioning, release or merge change.

EV-HOST-042 — partial HOST_EXECUTION, parent de788a5fb3e893c59dc2cf2314219573200c648e. Prior EV-HOST-041 archive SHA256 633892ed78c974c5f41f833e794989af73f495ef36ea400e297f459775a52c75 verified 132 manifest entries/66 Git inputs. New RuntimeRoot/RuntimeDomain, exact restricted endpoints, separate local consent, parent envelope held through actual Graph destruction/deallocation, final held-proof and deadline retirement. Linux x86_64 GCC14.2.0/Clang17.0.0 ASan/UBSan 14/14 each; 78 root assertion groups, prior positives rerun; 15 exact-exit/stderr mutants/compiler (30 total); GCC root TSan exit0, 10000 stale callback invocations; actual host include guard14 TU/132 edges and14 fixtures each; Node22.16.0 operational42/42. Initial combined build interruption and Clang unused-test-constant error corrected, final passes. Graph6176 B/root104 B/domain24 B host only; synthetic envelope and native proof, actual aligned host allocation/deallocation. Older mutants not rerun. Archive Luma_EV-HOST-042_partial_snapshot.zip SHA256 6e9e9042671675b15bdfbf41d22bd5eb171bf7ac8fb77541b2e0d00dea53cd7c, 186013 bytes,162 entries/69 exact Git inputs, all entry SHA256 verified after zip reopen. New tested blobs runtime_root.hpp 944af88547f83a825243c675cd4856b947ab0911, runtime_root_test.cpp e94afc898a3b148e54a64e866a0bca600541b43d, test_runtime_root_mutants.py f539239aa632cfceb220ebec04f31264c47f04f8. Repository CMake registration separate, not executed. See README042.txt for commands and evidence logs; actual native root/app_main, allocator, identity, ISR/TX/reader proof, effect rendering/root audio modulation, static Node CLI, full repo/target builds/CI/HIL NOT RUN. B02/B03/B05/B07/B09 open; no release or gate claim.

### EV-HOST-043 — root-owned audio and generated-slot scene rendering (partial HOST_EXECUTION)
Parent 5c8a4f93bbea27175dbb0dba669311b74ebdc0ef. Verified EV-HOST-042 ZIP SHA256 6e9e9042671675b15bdfbf41d22bd5eb171bf7ac8fb77541b2e0d00dea53cd7c,161 manifest entries/69 Git inputs. Recovered six exact pinned effect/domain/geometry headers, basic-effect test and mutant harness. Changed tested blobs: basic_effects.hpp 1c09dbad1772d63cc5d3b7ab196418556cc33f88; output_coordinator.hpp 4fa32396555be95a31ecec3fcb93c1ffe15be910; output_owner.hpp 07a682cd6a00508f978ec64951ec58d18122e77c; runtime_scheduler.hpp 094f5b9e60b3ed1db2343cc9e8cb371a07edcb8d; runtime_control.hpp 5b1fd424ceda088a482d8c7d7de1220c71f0486b; runtime_root.hpp 2cd3309356b005e52e94b6318ee7f81d9aadba7d; runtime_root_test.cpp 82c441a530b30c1bfa36cbd6facd686af7fac656; generated_render_test.cpp bdbf694c36976ba079b84e51308aee71804aa4de; test_generated_render_mutants.py e3a2b3a9b45aa5166e01e3b01437441a6415a891; test_runtime_root_mutants.py 4f4af1cd1e205592ec3d2b074c376298f6700882; test_basic_effects_mutants.py a19dac07e872c766bdb7b5108b3e132dd5f11bf5. Repository CMake registration 98a57fd172beec31dc9b7f89c106f61ba6b30066 not executed; actual partial CMake used.
Linux x86_64 GCC14.2/Clang17 strict C++20 -Os ASan/UBSan nonrecovering; CMake3.31.6/Ninja1.12.1 final16/16 each. Root126 groups (48 new), generated21 groups/36000 gradient byte golden pixels/120 synthetic frames/5184000 rational ticks, existing basic effects65536 palette positions and5924 gradient/5924 solid pixels. Prior positive tests rerun. New11 exact exit+stderr mutations each, prior basic6 exact exit each, prior root GCC4 exact exit+stderr before timeout of combined [0:5] call, remaining11 GCC and15 Clang not completed. Total verified 21 GCC/17 Clang mutations, not full older regression; no timeout or compile failure counted. GCC root TSan exit0 (126 groups incl10000 stale callback invocations), actual partial guard16 TU/153 edges/14 fixtures each, Node22.16 operational42/42. No measured 60 FPS or real 24h soak. Actual aligned host allocator; Graph6568 B (+392), root104 B, domain24 B in one-pixel/two-hop fixture. Root derives Solid from exact committed/live scene; direct generated slot and final governor; root-owned consumer with exact live capture/scene and explicit config, stale/revoke/mute neutral, no auto restart; Gradient direct slot golden only, no persisted or wire schema. Native DSP, identity, proof and target scheduler/allocator not qualified.
Archive Luma_EV-HOST-043_partial_snapshot.zip SHA256 f5840b1e9c9e4e54575f51e32d0c67e012786cadd7bd51d772b2645e9f930d56, 201368 bytes,138 entries/79 exact Git inputs, manifest043.json/README043.txt and actual logs, all entry SHA256 verified after reopening. Commands in README043. Direct Git DNS FAIL, SDK/cross tools absent from PATH; two static Node CLI, full repository CMake/guard, remaining broad mutants, native SDK/targets/CI/HIL NOT RUN. B02/B03/B05/B07/B09 open. No scope, threshold, paid, physical, provisioning, license, release or merge changes.

### EV-HOST-044 — versioned effect scene transaction (partial HOST_EXECUTION)
Parent db0a1d73e871026da4239d7e1df2418fae700931. Prior archive SHA256 f5840b1e9c9e4e54575f51e32d0c67e012786cadd7bd51d772b2645e9f930d56 verified137 manifest entries/79 Git inputs. Typed internal EffectSelection Solid=1/Gradient=2 schema1, complete common replay/revision/scene equality; actual RuntimeRoot two fixed prepared metadata slots, old/new shared ledger scene reserve and TX-free commit, post-prepare auth recheck, discard staged before credit cancellation and destroy old before old release. Actual three-pixel two-refill wire fixture. No persisted/wire lock, animation/noise, extra framebuffer, per-scene heap or automatic ON/mic restart.
Linux x86_64 GCC14.2.0/Clang17 strict C++20 -Os ASan/UBSan nonrecovering, CMake3.31.6/Ninja1.12.1: final17/17 each. Existing root126 groups, control107 (+10), scene130560 combinations+25 (+2), new effect transaction38 groups/65536 ID/version combinations, Solid red and blue/green Gradient golden GRB, failed auth/resource rollback, busy TX, OFF fence, no auto ON/capture. Initial fixture chunk96 compile rejection corrected to48/two refills; initial midpoint golden red128 corrected to127 (32767 linear); early assertion15 return triggered fixture leak report, final sanitizer passes. Initial mutation harness NameError corrected. New12 exact exit+stderr each, scene4 exact exits each (3 prior+1 new), prior basic6 exact exits each, adapted generated [0:1], prior root [13:15], adapted runtime-control [2:3] joint auth removal exact exit+stderr each. Total26/compiler (13 new,13 selected prior); combined GCC [0:6] timeout after five exact rejections, [5:6] isolated PASS, no timeout counted. Remaining old root13 each and other broad mutants NOT RUN. GCC root TSan exit0,126 groups incl10000 stale callback invocations, actual partial guard17 TU/173 edges/14 fixtures each, Node22.16 operational42/42. Static Node CLI attempts MODULE_NOT_FOUND, actual static checks NOT RUN.
Host sizes one-pixel Graph6928 B (+360), Root104 B, Domain24 B, control1520 B (+88), 3-pixel Graph6944 B, EffectSelection5 B, LightPatch14 B, PreparedBasicEffect104 B. Synthetic credits, actual aligned host allocation, not target SRAM/stack/cycles. Archive Luma_EV-HOST-044_partial_snapshot.zip SHA256 3624f0e1f766f62579c438a5f3e02fcd2ba380b7c5190cff1e595603392df2c3, 213075 bytes,143 entries/81 exact Git inputs, manifest044.json and README044.txt with commands/logs; all entry hashes verified after ZIP reopen. Source/test Git blob hashes in manifest; repository CMake registration 0a8d2ab2d508abac8d1990a6e77bcc6eab40e733 separately updated not executed. Direct Git DNS FAIL, SDK/cross tools absent. Full repository CMake/guard/CI, actual native target builds/allocator/identity/held proof/ESP-DSP, measured target timing/heap, HIL NOT RUN. B02/B03/B05/B07/B09 open, no task/gate DONE, no scope/threshold/license/paid/physical/provision/release/merge change.

### EV-HOST-045 — deterministic Pulse/Noise and committed frame origin (partial HOST_EXECUTION)
Parent e328049db2d883f7fc2e3aad47f7357f853468f8. Prior archive SHA256 3624f0e1f766f62579c438a5f3e02fcd2ba380b7c5190cff1e595603392df2c3 verified142 manifest entries/81 Git inputs. Internal schema1 IDs3/4, explicit period and canonical seed, static registry metadata, deterministic integer triangle Pulse and temporally interpolated per-logical-pixel hash Noise (not sine/Perlin/cryptography), no extra buffer/task or mutable frame-count state. Root derives elapsed from exact committed origin and scheduled ticket start, retains origin on same-key/no-op and failed replacement; genuine scene change resets. Existing shared prepared-state old/new credit, auth/epoch/OFF/expiry/mute and final power/TX gates unchanged. Actual native scheduling, comfort and wire/persisted migration not qualified.
Linux x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os ASan/UBSan nonrecovering, CMake3.31.6/Ninja1.12.1: final18/18 each. New pure animation15 groups, 262144 period validations,76800 mapped Noise pixels against widened independent oracle incl UINT64_MAX and high tick halves, literal golden six timestamps/three pixels plus six Pulse timestamps. Root effect68 groups (+30)/65536 ID/version cases, actual portable three-pixel two-refill wire golden incl late/skipped tickets, no-op/rejected scene continuity, period/seed replay, OFF/expiry/no automatic ON/mic, retained allocator release. RuntimeControl110 (+3) timed publish after staging, root126 and all previous positives rerun (including 36000 gradient pixels/120 synthetic frames/5184000 synthetic ticks, not measured FPS/soak). New12 exact exit+stderr each, old root first5 each (GCC combined [0:5] timeout after4, isolated [4:5] PASS), adapted earlier publish-before-credit-release [9:10] exact exit+stderr each. Total18/compiler (12 new+6 selected older); remaining root10 each and other old mutants NOT RUN. GCC TSan root126 groups incl10000 stale callbacks exit0. Actual partial guard18 TU/178 edges/14 fixtures each. Node22.16.0 operational42/42; two static CLI attempts MODULE_NOT_FOUND, actual static checks NOT RUN. Host one-pixel Graph7024 B (+96), control1608 B (+88 included), root104/domain24, 3px Graph7040 B, selection12 B, patch24 B, prepared104 B. Synthetic credits not measured target SRAM/stack/cycles or comfort limits.
Archive Luma_EV-HOST-045_partial_snapshot.zip SHA256 e60605de84c8ad2b9ce21f8a8e106ed0597ade5d11186ede3e8625e8d839c34b,210841 bytes,114 entries/83 exact Git inputs, manifest045.json/README045.txt actual commands/logs and verified all entry hashes after reopening. Tested source hashes in manifest. Full repository CMake registration separately updated blob 784a91c9978416dd72165f0f2b0e037ef027d675 not executed. Initial tree creation rejected a mistyped CMake blob ID; corrected to exact created blob before updating branch. Direct Git DNS FAIL; SDK/cross tools absent. Full checkout/CMake/guard/CI, actual SDK builds/native root/allocator/identity/ISR/TLS/ESP-DSP/quiescence, measured target heap/cadence/comfort and physical HIL NOT RUN. B02/B03/B05/B07/B09 remain open. No task/gate DONE, no threshold/scope/license/paid/hardware/provision/release/merge change.

### EV-HOST-046 — bounded segment and palette scene integration (partial HOST_EXECUTION)
Parent df62e2ccc50b060158df3a794e125863a7df89d6. Prior archive SHA256 e60605de84c8ad2b9ce21f8a8e106ed0597ade5d11186ede3e8625e8d839c34b verified113 manifest entries/83 Git inputs. Internal schema1 candidate, whole strip default or up to two sorted disjoint ranges with group/reverse/mirror, explicit owned Gradient palette 2–4 stops, unused values canonical, exact real OutputOwner capacity bound to logical owner and checked after auth at admission and again in preparation. Full payload replay/revision equality, shared prepared input/segment-local mapping and full-frame direct generated slot with black gaps. Compact animated input, same scene origin/old-new credit and lifetime/OFF/expiry/mute/governor/TX proof. No separate effect per segment, persisted/wire lock, extra framebuffer/PCM/task/per-frame allocation or auto ON/capture.
Linux x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os ASan/UBSan nonrecovering, CMake3.31.6/Ninja1.12.1: final19/19 each. Pure27 groups,8100 exhaustive two-range layouts (capacity8),1200 mapped golden pixels across four 300-pixel reverse/mirror/group combinations, palette ownership, exact full output and black gaps, UINT32_MAX/UINT64_MAX boundaries. Root effect93 groups (+25)/65536 ID/version cases with actual portable three-pixel two-refill wire fixture, capacity/overlap rejection before mutation, auth before schema, mapping/palette replay conflict, rejected old scene retained, sparse/partial/grouped mapping, READY OFF/no auto capture. Root126/control110 and all previous partial positive tests rerun. New12 exact exit+stderr per compiler, previous root remaining10 each [5:15] and adapted prior render [0:1] each. GCC new [8:12] timed out after first exact case, isolated [9:12] PASS; Clang root [11:15] timed out after first exact case, isolated [12:15] PASS; initial GCC build interruption and guard combined timeout resumed. Total23/compiler (12 new+11 selected prior), no timeout counted. Previous root first5 each passed EV-HOST-045, not rerun in this increment; other broad old mutants NOT RUN. GCC root TSan126 groups incl10000 stale callbacks exit0. Actual partial guard19 TU/180 edges/14 fixtures each. Node22.16 operational42/42; two static CLI attempts MODULE_NOT_FOUND, actual checks NOT RUN.
Host one-pixel Graph7800 B (+776), control2320 B (+712 included), root104/domain24, 3px Graph7816 B, selection76 B, patch88 B, prepared136 B. Initial uncompact Graph7832 reduced to7800; fixed payload copies account for most increase; root envelope uses actual sizeof, synthetic credit and no measured target resource limit. Archive Luma_EV-HOST-046_partial_snapshot.zip SHA256 2d256aee6ef4d3425e872037c40908cf0cca1fc59f179857392463bb38c75e37,219122 bytes,124 entries/85 exact Git inputs, manifest046.json/README046.txt actual commands/logs; all entry hashes verified after reopening. Source/test hashes in manifest; full repository CMake registration separately updated blob 9f8d14ccdc57a12d21eb352e85d9527ba7b1f0a5 not executed. Direct Git DNS FAIL, SDK/cross tools absent. Full checkout/CMake/guard/CI, actual target builds, native allocator/identity/TLS/ISR/held proof/ESP-DSP, measured target heap/cadence/comfort, HIL NOT RUN. B02/B03/B05/B07/B09 open, no task/gate DONE, no scope/threshold/license/paid/physical/provision/release/merge change.

### EV-HOST-047 — compact owned command storage (partial HOST_EXECUTION)
Parent 25a2faedb226226ff8dc3b08033b3a2c1b980787. Prior archive SHA256 2d256aee6ef4d3425e872037c40908cf0cca1fc59f179857392463bb38c75e37 verified123 manifest entries/85 Git inputs. Actual CompactLightPatch and StoredOwnerCommand in normal FIFO, normal/safety replay, pending scene; preserve all typed fields incl invalid enum/range values and optional zero, reconstruct original epoch/revision and captured OFF fence, exact expanded equality/auth, independent value ownership across caller edit/cache reuse. No new shared handle/refcount/ABA/pool pressure, reduced capacities or per-frame allocation/codec. Existing intent/scene/old-new resource/phase/TX/root destruction contracts unchanged. ADR0004 candidate rationale; independently selectable segment styles deferred, not implemented.
Linux x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os ASan/UBSan nonrecovering, CMake3.31.6/Ninja1.12.1: final20/20 each, compact65536 cases (16 presence masks x4096 deterministic values, two round-trip assertions/case),6 groups incl engaged zero/detached copy, scoped84 (+14) incl full cache+distinct standard queue, expiration/receipt reuse and retire, prior root126/control110/effect93/65536 ID/version and all prior partial positives. Initial requires/noexcept compile error fixed; initial interrupted build resumed; actual guard rejected test/private app include, moved identical test to firmware/main/tests, final guard20 TU/185 edges/14 fixtures each PASS. New12 exact exit+stderr per compiler (final relocated path rerun; prior run not double-counted), selected previous scoped13 exact exit+stderr each [0:13], total25 distinct/compiler. Other older broad mutants NOT RUN. GCC TSan root126 incl10000 stale callbacks exit0. Node22.16 operational42/42; exact static checker dependency lists inspected, two CLI attempts MODULE_NOT_FOUND, actual static checks NOT RUN.
Host Graph7448 B (-352), RuntimeControl1968 B (-352 included), scoped fixture800 B (-224), OwnerCommand152/Stored120, LightPatch88/Compact68, selection76/prepared136/root104/domain24 unchanged, 3px Graph7464. Illustrative pool slot96/ref16, independent style44/two-style scene124, not measured target or general pool lower bound. Native stack/cycles/heap/flash unqualified. Archive Luma_EV-HOST-047_partial_snapshot.zip SHA256 19aa0189df0ce1b41509a3822ee07c39fd088fdb6061e66f204a8279f80c4f5a,255330 bytes,247 entries/88 exact Git inputs, manifest047.json/README047.txt actual commands/logs and exit statuses, all entries verified after reopening. Full repository CMake registration separately updated blob77f9077b1574d133d7b63deb9c68f94a2dd4324e not executed. Direct Git DNS FAIL, SDK/cross tools absent. Full checkout/CMake/guard/CI, actual target builds/native allocator/identity/TLS/ISR/held proof/ESP-DSP, measured target heap/stack/cycles/cadence/comfort, HIL NOT RUN. B02/B03/B05/B07/B09 remain open, no task/gate DONE, no scope/threshold/license/paid/physical/provision/release/merge change.

### EV-HOST-048 — independently styled segment scene (partial HOST_EXECUTION)
Parent 4db169980746f9972f9625d78103bdb20e0cdc20. Prior archive SHA256 19aa0189df0ce1b41509a3822ee07c39fd088fdb6061e66f204a8279f80c4f5a verified246 manifest entries/88 Git inputs. Optional owned SegmentStyle for second range only, first/shared/default preserved. Exact schema/period/seed/palette/capacity, complete replay via CompactLightPatch, actual two prepared inputs one generated slot, black gaps, one exact scene origin, old/new credits/TX-free atomic commit/rollback, OFF/mute/expiry and root proof unchanged. No additional framebuffer, per-frame heap/codec, pool or automatic ON/capture. ADR0005 candidate, no wire/persisted/capacity lock.
Linux x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os ASan/UBSan nonrecovering, CMake3.31.6/Ninja1.12.1 final21/21 each. Initial missing namespace and nonassignable test Result compile failures corrected. Pure22 groups,16 effect pairs x5 times including UINT64_MAX =640 differential pixels against separate local renders, literal Solid/Gradient palette, gaps/exact single writes. Actual three-pixel two-refill root effect134 groups (+41)/65536 ID-version cases, independent period/primary/palette/seed replay, real portable GRB golden, no-op/rejection/late-skipped phase, old scene on peak rejection, OFF and retirement. Compact65536 roundtrip cases including second style, invalid typed values; prior scoped84/root126/control110 and all partial positives. New11 exact exit+stderr each, previous segmented12 adapted and compact12 each, total35/compiler (70 checks). GCC root TSan exit0/126 groups incl10000 stale callbacks, actual partial guard21 TU/190 edges/14 fixtures each, Node22.16 operational42/42, two static CLI attempts MODULE_NOT_FOUND actual checks NOT RUN. Other broad prior mutations NOT RUN.
Host Graph8064 B (+616), RuntimeControl2408 (+440 included), scoped1000, selection120, patch132, Compact108, OwnerCommand200, stored160, prepared224, style40, root104/domain24,3px Graph8080. GCC -Os noninstrumented -fstack-usage individual commit_scene_with1168->1632 B, render_frame1168->1216 B dynamic bounded, wrapper96 unchanged; no complete stack/task high-water. 300px sample-sink 5x10000 median host process CPU ns/frame shared Noise GCC6439.6->6935.9, Clang4482.2->4398.0, same checksum14909369670695; mixed Noise/Gradient different workload GCC5541.1/Clang4386.3 checksum13662731382894. No target cycles/real FPS/comfort proof. Raw benchmark code/logs and compiler .su included.
Archive Luma_EV-HOST-048_partial_snapshot.zip SHA256 becadba86fab062178997acb3e17acffbea872feacef298ea5bc27ec77cbe273,281570 bytes,282 entries/90 exact Git inputs, manifest048.json/README048.txt actual commands/logs/exit files; all entry hashes verified on reopening. Source/test hashes in manifest. Repository CMake registration separately updated blob 5cabdd8e567fb58ea1df3e766d5f4bb40ed9cbfd not executed. Direct Git DNS FAIL, SDK/cross tools absent. Full checkout/CMake/guard/CI, native allocator/identity/TLS/ISR/held proof/ESP-DSP, both target builds/measured heap/stack/cycles/cadence/comfort and HIL NOT RUN. B02/B03/B05/B07/B09 open, no task/gate DONE, no scope/threshold/license/paid/physical/provision/release/merge change.

## Execution-method decision — ADR 0006 (2026-12-14)
Input HEAD `0365e9b37afde0be26e4751c1a058d95b111bcec`. DOCUMENT only; no implementation, feature, DAG, threshold, gate or risk status change. Editorial anchor and ADR link checks performed in connector script. Full reference scripts, actual Node CLI, source checks, CI, target builds and HIL NOT RUN for this documentation-only increment; existing blockers and applicable test obligations remain open. No gate promoted. No raw test artifact generated.

### ADR 0006 final consistency review (2026-12-14)
Input HEAD `c1918af0e8f14640864f6b15b6d076bfa1f915d9`. DOCUMENT/HOST_MODEL evidence only. Exact pinned versions of tests/reference/decision_consistency.js, work_plan_consistency.js and operational_contract_models.js were executed in isolated V8 with read-only in-memory node:fs/node:path adapters, resolving each source path to its pinned repository text. Invocation: new Function("require","__dirname","console",source)(adapter,"tests/reference",logger). All three returned without exception. Decision checker PASS: research92, F51 (P0=21/P1=12/P2=7/P3=1/X=10), A30, R38, E11, HA34, 123 explicit gate references, 15 nodes/32 edges, 3 cycle fixtures and 8/8 negative cases rejected; partition7, slot1835008 B, signed ceiling1559756 B. Work plan PASS: 16 packages,13 core,225 tasks,31 core/35 total edges, DAG true, 10/10 negatives rejected (including physical qualification bypass). Operational model PASS: 24 command/preset +18 abstract OTA =42 cases. Editorial review: canonical record map clarified in ADR 0006; AGENTS/master-plan wording aligned and architecture index links added; no script or checker input changed in this delivery. No standalone raw artifact/hash produced. Actual Node CLI, full CMake/source guard/target builds/HIL NOT RUN in this review; existing B02/B09 and all applicable product gates remain open. Observed input PR #1 draft, CI statuses0, workflow runs0, reviews0, no merge. No task DONE or gate promotion.

### EV-HOST-049 — bounded data-only scene preset codec and owner apply (partial HOST_EXECUTION)
Parent b085c1e8a19ac3759bfd10fa2b04e977c8c51a14; owner concurrent ADR0006/record-policy changes preserved (source tree unchanged since 0365e9b37afde0be26e4751c1a058d95b111bcec). Prior archive SHA256 becadba86fab062178997acb3e17acffbea872feacef298ea5bc27ec77cbe273 verified281 entries/90 exact Git inputs. Actual contracts ScenePresetCodec LP V1 68 B/V2 104 B, fixed LE, canonical absent, strict bounds/version/flags/typed validation; V1 candidate not deployed, V2 only encode/canonicalize. Root owner-only submit_preset uses normal authorized light patch, actual capacity after auth, no power/mic, exact equivalent-version typed replay. Real portable root apply/old scene rejection, ordinary VirtualStorage existing host record migration, not native durability/OTA selector. [ADR 0007](../adr/0007-scene-preset-codec-candidate.md).
Linux x86_64 GCC14.2/Clang17 strict C++20 -Os ASan/UBSan nonrecovering, CMake3.31.6/Ninja1.12.1 final23/23 each. Initial fixture name collision/GCC constexpr error corrected. Codec30 groups, 65536 valid roundtrips +65536 single-byte fuzz (9703 accepted valid canonical changes),16 effect pairs, full-width geometry, V1->V2. Storage14 groups/126 simulated byte-write cut points, corrupt staging and invalid import, old active slot preserved, migration readback. Root effect177 (+43)/65536 ID-version, off-preserving and actual GRB live replacement, equivalent V1/V2 replay, auth/capacity, dispatch reauth/expiry, old-new resource failure and OFF, no mic starts. Root126/control110/scoped84 prior positives included. New14 exact exit+stderr per compiler final incl3 storage faults; initial flag mutant rejected later at fuzz23 not expected10, explicit valid second-style flag test strengthened to30. Prior root identity cases [4:7] and independent style case[10:11] each, total18/compiler (36). Other previous broad mutation sets NOT RUN this increment (unmodified code; risk-based ADR0006), full applicable integration/release regression mandatory. GCC TSan root126 incl stale callbacks exit0, final guard23 TU/197 edges/14 fixtures per compiler. Operational Node42/42. Native Node filesystem decision/work-plan CLI MODULE_NOT_FOUND; exact reviewed pure checker functions run against exact parent text in V8, positive+8/8 and10/10 negative fixtures, research92/F51/A30/R38/E11/HA34/15 nodes32 edges, work16/225. Raw local CLI still NOT RUN, transcript and exact input hashes in archive static-v8-result.json.
Host Graph8064/root104/domain24/3px8080 unchanged, ScenePreset124 B, encoded104 B; host medium250 B/record125 B separately. GCC -Os -fstack-usage individual decode224 static, encode192 static, submit_preset592 dynamic bounded; commit_scene_with1632/render_frame1216 dynamic bounded same estimates as prior (different fixture TU). No full call chain/task stack/target cycles; cold optimization deferred as separate scoped change. No extra resident graph/frame/heap/per-frame codec. Archive Luma_EV-HOST-049_partial_snapshot.zip SHA256 32a7892889cb7ea878d1f892e321511795eda597abeec6dd0f3c296b17da7f39,298150 bytes,317 entries/96 exact Git inputs, manifest049.json/README049.txt actual commands/logs/exit files, all entry hashes verified after reopening. Repository CMake registration separately updated blob addb07a2de9ec7c144dd923d40c32d4f7b9c8c39 not executed. Direct Git DNS FAIL, SDK/cross tools absent. Full checkout/repo CMake/CI, target builds, native storage/OTA selector/identity/TLS/ISR/allocator/ESP-DSP, real heap/stack/cycles/flash/comfort and HIL NOT RUN. B02/B03/B05/B07/B09 open, no task/gate DONE, no scope/threshold/license/paid/physical/provision/release/merge change.

### EV-HOST-050 — bounded preset catalog staging and generation faults (partial HOST_EXECUTION)
Input HEAD `11ff6fd43cc0a076f35c4c1795a9948e67037c78`; prior EV-HOST-049 ledger read, raw prior archive unavailable in this conversation/library search. Reconstructed only seven unchanged transitive C++ headers and two unchanged adjacent tests; all nine exact Git blob IDs verified against this parent. New source/test/mutation script local Git blobs 5bef9accd2c50d298bd5fd154d3f7dc4e94f3a6a / 1db610479e629c99c46e3334e291a471fba1547b / 2e367faaa01aaa24ccdd973b0efb681f5693401a confirmed identical by remote create_blob before commit. Linux x86_64 GCC14.2.0 and Clang17.0.0. Actual direct compiler commands: `$CXX -std=c++20 -Os -fno-exceptions -fno-rtti -Wall -Wextra -Wconversion -Wsign-conversion -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -I firmware/components/contracts/include -I simulator/include tests/unit/$test.cpp -o /tmp/luma050-$CXX-$test`, execute each binary for preset_catalog_test, scene_preset_test and preset_storage_test. All 3/3 per compiler PASS; 42 catalog assertion groups, 1062 simulated byte-write cut points (354 per create/replace/delete), 332 truncations, 84992 byte substitutions with valid-candidate lookup/data-only check; prior 65536 scene round trips +65536 fuzz (9703 accepted), 30 groups, prior126 cuts/14 groups. Six isolated compiled mutants per compiler all rejected with exact exit/stderr: duplicate id17, no high-water advance5, uncleared tail11, no exhaustion22, invalid unused bytes24, skipped replace14. Command `python tests/unit/test_preset_catalog_mutants.py --root . --compiler "$CXX"`. Mutation builds non-sanitized strict flags; positives sanitizer. Host fixture catalog332 B, simulated medium706 B; formula 8+108*Slots; no new resident graph instance, no heap or per-frame path; actual stack/peak/flash/target costs NOT RUN. Archive Luma_EV-HOST-050_partial_snapshot.zip, SHA256 a9ae30deada3ed0c33d7e87abb618db1409917c50cc53486b96fc92971d982a4, 21133 B,17 entries, manifest050.json verifies included file hashes; logs/regression.txt and logs/mutants-final.txt exact commands and outputs. CMake registration added but full repository CMake/CTest and actual architecture guard NOT RUN: checkout unavailable (direct Git DNS FAIL). SDK/idf.py not on PATH; CI, target builds, HIL, native persistence, full owner storage transaction, authenticated management, OTA selector/rollback and target resource/RT tests NOT RUN. Other broad host suites/reference scripts not rerun: new isolated contracts header, no existing source semantics or plan/graph inputs changed; mandatory full applicable integration and release regressions remain due. No feature/threshold/risk status/task DONE or gate promotion; existing B02/B03/B05/B07/B09 remain open.

### EV-HOST-051 — generation-bound preset storage owner and trusted port faults (partial HOST_EXECUTION)
Input HEAD `47afca0d51910e2229eaf190f9d5b0911594d8c0`. Prior EV-HOST-050 ZIP SHA256 a9ae30deada3ed0c33d7e87abb618db1409917c50cc53486b96fc92971d982a4, all16 manifest entries verified, 12 source/test Git blobs equal pinned parent; additional exact host guard ec55a1a2f7d3587d16efc979775465169923088d, dependency policy 164dbb9901df754bc155ee8a8dda5e15382ff5d0 and operational script b9b56ad30b50131b605d7c3b4e6f32d6ee073538. Source e35e48f19ec47d64b77c9adf11972653876b2e23, test f1f5fe2b430e4be6493bce6ce2d503005873e923, mutant driver 154b3e3373f59eb84f5542eb02ce9ad8c8e2158a local Git IDs equal remote blobs before commit. Linux x86_64, GCC14.2.0 / Clang17.0.0, CMake3.31.6/Ninja1.12.1. Actual partial CMake strict C++20 -Os, no exceptions/RTTI, warnings-as-errors, ASan/UBSan nonrecovering, four direct tests per compiler: new store 66 groups/354 simulated write cuts and explicit lost ACK, bad readback, protected/missing generation, stale stamp, same-generation and unexpected pending-data substitution, duplicate claim, no auto-format, terminal and rollback-floor cases; prior catalog42/1062 cuts/332 truncations/84992 substitutions, scene30/65536 round trips+65536 fuzz, storage14/126 cuts. Actual commands `cmake -S . -B /tmp/luma051-cmake-$CXX -G Ninja -DCMAKE_CXX_COMPILER=$(command -v $CXX)`, `cmake --build /tmp/luma051-cmake-$CXX -j2`, `ctest --test-dir /tmp/luma051-cmake-$CXX --output-on-failure -V` on local partial driver. GCC7/7; Clang first4 PASS before tool time limit at guard, isolated `ctest --test-dir /tmp/luma051-cmake-clang++ -I 5,7 --output-on-failure -V` 3/3 PASS, total7 distinct; no timeout counted. Guard actual4 TUs/14 observed edges each. New six exact exit/stderr mutants each (stale stamp7, floor31, readback22, lock15, current CRC55, pending CRC66), prior six catalog mutants each, 24 distinct compiler+mutation executions PASS (strict unsanitized mutants). No physical/flash assertion; protected generation enforcement is fixture port policy. Node22.16 actual operational42/42. Exact pinned reference scripts decision 9c39fb5f2448efd8e2c52b0403e060467c14191d / plan 4622bc3c60cbed266e9614ab0d431be6eff13213 / operational executed in V8 connector read-only filesystem adapter over exact parent texts, PASS with decision8/8 negatives and3 cycle fixtures, plan10/10 negatives, 92 research/F51/A30/R38/E11/HA34, architecture15/32, plan16/225 and operational42; actual static Node filesystem CLI NOT RUN. Host fixture owner56 B/stamp16/receipt24, catalog staging332 B/medium706 B; noninstrumented GCC -Os individual -fstack-usage recover432, resolve528, edit(create/replace)416, codec decode224, host VirtualStorage save512 B; not sum of live call chain or target high-water. No new resident Graph instance, heap/task/frame/PCM buffer or hot path. Capacity and target stack/peak/cycles/flash still not qualified. Archive Luma_EV-HOST-051_partial_snapshot.zip SHA256 a92d1f9f50dab1c4512c9820afd1aeeba1dcdcdf9bc9cfeaec1e9b37cd517f99, 46726 B,38 entries/37 manifest-verified, actual logs/partial driver/compiler databases/stack .su and connector reference transcript summary included, prior logs clearly historical. Full repository CMake registration separately updated, NOT RUN. Direct Git DNS FAIL, idf.py and both cross compilers absent on PATH. Other broad regressions/guard negative fixtures not rerun (isolated storage group, no existing source/graph changes); mandatory integration/release regression outstanding. App authorized bridge, durable lineage/floor issuance, native storage/OTA selector, true maintenance, measured targets, full checkout/CI, both target builds and HIL NOT RUN. Existing B02/B03/B05/B07/B09, R11/R23 status and all product gates unchanged. No merge, task DONE, gate promotion, paid/physical/provision/release action.

### EV-HOST-052 — canonical identical replacement coalescing and encoded lookup (partial HOST_EXECUTION)
Input HEAD `5c24d86d5e2599caf0b5fb2a66ded97dc7e64263`. Previous EV-HOST-051 archive SHA256 a92d1f9f50dab1c4512c9820afd1aeeba1dcdcdf9bc9cfeaec1e9b37cd517f99, all37 manifest entries verified; 18 exact parent source/test/policy/guard Git blobs matched. Six modified local Git blob IDs matched remote create_blob: catalog13502196b2c730c4fa3e4850421d397c59f0964d, store945bf8bb6de5048e986ea1eda917db804209b5f4, store test669a28b085055f127957531c8acce014e1447c44, catalog test6649a7aa0f5e80a0902f4c8a7c8bb0bb3fac34bb, store mutant d91aab3e904d6e1d7e1ea10a7dd62f930c176fe8, catalog mutant109fa712161cb3fb2a8a35f948a08081183f234e. Linux x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os no exceptions/RTTI warnings-as-errors, four direct tests ASan/UBSan nonrecovering, partial local CMake/Ninja. Initial fixture variable-name collision corrected; final 7/7 distinct tests each (positive+guard slice1–5 and mutations6–7; after oracle extension rerun catalog/guard/catalog-mutants). Commands in archive README052: cmake -S . -B /tmp/luma052-$CXX -G Ninja -DCMAKE_CXX_COMPILER=$(command -v $CXX); cmake --build /tmp/luma052-$CXX -j2; ctest --test-dir /tmp/luma052-$CXX -I 1,5 --output-on-failure -V; -I 6,7; final scoped -R '^(preset_catalog_test|preset_catalog_mutants|host_include_guard)$'. Store87 groups (+21), 354 cuts,1024 repeated exact replacements zero writes and unchanged medium/stamp, equivalent V1/V2, protected slot, stale/invalid/missing/ambiguity/terminal-generation cases, genuine change advances once. Catalog55 groups (+13),1062 cuts,332 truncations,84992 byte substitutions, additional full 104-byte x256 differential replacement oracle26624 substitutions,7181 accepted different canonical scenes; complete read validation and owned copy. Prior scene30 groups/65536 round trips+65536 fuzz, storage14 groups/126 cuts. New five exact exit/stderr mutants per compiler (skip-noop71, wrong-change46, false-noop49, ignore-last-byte54, encoded corruption44), prior12 per compiler, total17/compiler,34 executions PASS. Partial actual include guard4 TUs/14 edges each; unchanged guard negatives not rerun. Node22.16 operational42/42 actual CLI; exact pinned decision/work-plan/operational scripts also executed with read-only V8 filesystem adapter, all PASS, decision8/8+3 cycle, plan10/10, 92 research/F51/A30/R38/E11/HA34,15/32 and16/225, actual static Node filesystem CLI NOT RUN. Host fixture owner56 B/stamp16/receipt24, catalog332 B and two-record medium706 B unchanged. Noninstrumented GCC -Os individual stack resolve528→512 B, recover432 unchanged, create edit416 unchanged, replace edit416→560 B (+144) plus new separate wrapper64 B; no aggregate live call-chain or target stack claim. No resident Graph instance, heap/task/frame/PCM buffer or hot path added. Archive Luma_EV-HOST-052_partial_snapshot.zip SHA256 706eef003903e85ee71d010a10be406bc72001081b495c6c386cc1dd7dbd4ae2,46510 B,34 entries/33 manifest-verified. Full repository CMake/CTest not run; existing registration unchanged. Direct Git DNS FAIL, SDK/cross tools absent on PATH. Other broad host suites including actual root/command, native authorization/storage/maintenance/OTA selector, full guard/CI, target builds, measured target stack/flash/wear/cadence and HIL NOT RUN. Isolated cold storage/contracts change; broad integration/release checks remain due. Existing B02/B03/B05/B07/B09, risk statuses and gates unchanged. No task DONE, merge, paid/hardware/provision/release action.

### EV-HOST-053 — authorized catalog access and checked storage transactions (partial HOST_EXECUTION)
Input HEAD `f735a8dc60bb6df4782b6a4624e83fd97362c02c`. Previous EV-HOST-052 archive SHA256 706eef003903e85ee71d010a10be406bc72001081b495c6c386cc1dd7dbd4ae2, 33 manifest entries verified; 28 exact parent source/test/policy/guard blobs matched remote tree (18 prior +10 scoped/intent/ledger/guard dependencies). Five changed local blob IDs matched remote create_blob: app bridge ffd5b0a8d58172119d2512d61954813d980fe476, store 38e3a64eefec4e155053d177b9a63b7c06c783cc, access test 5d8fba9d21de4c6c55024a630ffa352aac0e67d3, access mutant 88410761d19b676cffe25f0ba385a9701fc70bcb, store mutant 15dfaee0b84d555dedec1b966598329f3550d3be. GCC14.2.0/Clang17.0.0 x86_64 strict C++20 -Os, no exceptions/RTTI, warnings-as-errors, seven positive executables ASan/UBSan nonrecovering, partial local CMake/Ninja. Final 12 distinct CTest cases per compiler (9 positive/guard +3 mutation suites), access69 groups, store87/354 cuts/1024 no-op saves, catalog55/1062 cuts/332 truncations/84992 substitutions plus 26624 differential substitutions, scene30/65536 fuzz+65536 round trips, storage14/126 cuts, scoped84, compact6/65536 round trips. New 11 exact mutants/compiler, prior17/compiler; total56 executions PASS. Clang combined mutation invocation timed out after two suites and partial access; isolated full access suite completed PASS, timeout not counted. Guard7 TUs/29 edges, 14 fixture checks/compiler PASS. Node22.16 operational42 actual CLI PASS. Pinned decision/work-plan/operational scripts executed in connector V8 read-only filesystem adapter PASS (decision92 research/F51/A30/R38/E11/HA34/123 refs/15 nodes32 edges/8 negatives+3 cycles; plan16/225/10 negatives; operational42). Actual static Node filesystem CLI NOT RUN. Commands/logs in README053 and logs053; final positive slices -R '(_test$|^host_include_guard)', final mutants -R '_mutants$', isolated Clang -R '^preset_catalog_access_mutants$'. Host access40 B, request64 B, store56 B unchanged. GCC -Os individual bounded stack select final976 B with actual logical ledger fixture; earlier same simpler fixture 1280→960 B by removing second intent snapshot; checked edit replace560/erase448/create432 B, low-level create416→432 B, replace560 unchanged, recover432/resolve512 B. No aggregate live call-chain or target stack claim. No resident Graph instance, task/frame/PCM buffer or hot path added. Archive Luma_EV-HOST-053_partial_snapshot.zip SHA256 07c89ec6473511c6efdb579f822b1459a032f87a616ceff83fcd695d663ceac5,90498 B,55 entries/54 manifest-verified. Full repository CMake registration added but full checkout/CTest NOT RUN, direct Git DNS FAIL and SDK/cross tools absent. Actual RuntimeRoot source closure not available locally; endpoint-shaped host fixture calls actual PresetStore/ScopedRequestAdmission/OwnerCommandAdmission/LightIntentOwner/LedgerLightCommit/ReservationLedger. Native authority and maintenance are injected fixture facts, no actual native security/flash proof. Selected preset association/Manual, durable lineage/floor, protected selector/undo, complete root and broader regressions, CI, both target builds, target budgets/latency/wear/HIL NOT RUN. No gate promotion, task DONE, risk closure, merge, paid or physical/provision/release action; B02/B03/B05/B07/B09 open. ADR 0011 candidate.

### EV-HOST-054 — owned preset reference and fail-closed admission capability (partial HOST_EXECUTION)
Input HEAD `8d7b045a2456b5e319b01affe25824c91512faca`. Previous EV-HOST-053 ZIP SHA256 07c89ec6473511c6efdb579f822b1459a032f87a616ceff83fcd695d663ceac5, 54 manifest entries verified; 33 exact parent source/test/policy/guard blobs matched remote tree, including reconstructed compact/scoped mutation scripts. Four changed local blob IDs matched remote create_blob: owner fb12c1db616c89670d717325dc7b5de474380fc9, scoped 9e360a649cde86c1e64619c14902f3c29fa9226f, test 65f79d2431a631622cd010cd9bd218699d0e2a36, mutant 41ed56dad9265b165a01bc1e17d1adc0288b5424. Linux x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os no exceptions/RTTI warnings-as-errors, eight direct executables ASan/UBSan nonrecovering, partial local CMake3.31.6/Ninja1.12.1. Final 10/10 positives/guard each, four distinct CTest mutation suites per compiler PASS across slices (14 distinct CTest cases each). GCC combined CTest invocation timed out after first two mutation suites, access and new suite separately completed; no timeout credited. First new GCC mutant run had incorrect expected earliest rejection assertion42 vs actual2, corrected test harness to actual earliest rejection then reran all17. New reference42 groups,65536 full reference round trips, exact replay identity/shape/authority/capability/epoch/generation/OFF and ordinary command compatibility. Existing scoped84, compact65536/6 groups, access69, store87/354 cuts/1024 no-op saves, catalog55/1062 cuts/332 truncations/84992 substitutions/26624 differential substitutions, scene30/65536 round trips+65536 fuzz, storage14/126 cuts. New17 + prior28 mutations per compiler PASS; additional exact pinned compact driver slice0..10 11/11 and scoped driver22/22 per compiler PASS; total78/compiler =156 exact execution successes. Compact case12 requires unavailable effect_scene_transaction source closure NOT RUN. Guard8 TUs/34 observed edges and14 negative fixture checks each PASS. Node22.16 actual operational CLI42 PASS. Pinned decision/work-plan/operational scripts executed in connector V8 read-only filesystem adapter PASS (92 research/F51/A30/R38/E11/HA34/123 refs/15 nodes32 edges/8 negatives+3 cycles; plan16/225/10 negatives; operational42). Actual static Node filesystem CLI NOT RUN. Exact commands/log paths and intermediate failures in README054 and logs054. Host PresetReference24 B, OwnerCommand200->224 B, StoredOwnerCommand160->184 B, small scoped fixture1000->1120 B, transaction96 B unchanged; actual Graph unmeasured. Noninstrumented GCC -Os individual -fstack-usage fixture submit448, scoped submit528, direct dispatch752, scoped dispatch16 B; no live call-chain/target measurement. No heap/task/frame/PCM buffer/per-frame IO or dependency change. Archive Luma_EV-HOST-054_partial_snapshot.zip SHA256 b3d9c3578936c926edd611cc49d67cf50749ac73d70424ee4fd89421cd952fdb,90680 B,60 entries/59 manifest-verified. Actual root/bridge not opted in; test fixture only observes logical commit, no selected applied association. Full repository CMake registration added but full checkout/CTest NOT RUN, direct Git DNS FAIL, SDK/cross compilers absent. Full root/control/effect/consent transitive tests, actual root integration, native authority/maintenance, Manual/association, durable floor/lineage, selector/undo, CI, target builds and HIL/resource/RT proof NOT RUN. No task DONE/risk closure/gate promotion, merge, paid/hardware/provision/release action; B02/B03/B05/B07/B09 open. ADR 0012 candidate.

### EV-HOST-055 — naturally aligned compact command storage (partial HOST_EXECUTION)
Input HEAD `8fefc8ec7fcca300f5d8d58a60032203e7e506e4`. EV-HOST-054 ZIP SHA256 b3d9c3578936c926edd611cc49d67cf50749ac73d70424ee4fd89421cd952fdb and 59 manifest entries verified; 35 original source/test/policy/guard local Git blob IDs matched pinned parent remote tree. Five changed local blob IDs matched remote create_blob: compact patch 9a88e020d62f07be2fc7e1b2416cfdd27947aed3, owner 942f1e8b8b8c12fec1378f30670030b07edce328, compact test 1ee12f62d7c7113633748c78969e2c66b77be7ea, compact mutant 7ca416a0130ffa03e373e460a3056b34f8493f39, reference mutant edc73a65473290116e29a5d66ce73e83b172aaa6. Linux x86_64 GCC14.2.0 and Clang17.0.0 strict C++20 -Os no exceptions/RTTI warnings-as-errors; eight direct executables ASan/UBSan nonrecovering; partial CMake/Ninja. Final 14 distinct CTest cases/compiler across slices (8 positive +2 guard +4 mutation suites), reference42/65536 provenance round trips, compact8 groups/65536 combined exact full-value round trips +512 independent zero/max boundary combinations, scoped84, access69, store87/354 cuts/1024 no-op saves, catalog55/1062 cuts/332 truncations/84992 substitutions/26624 differential substitutions, scene30/65536 fuzz+65536 round trips, storage14/126 cuts. Initial 128 boundary cases expanded to 512; compact positive and both mutation slices rerun each compiler. New 16 exact mutation probes/compiler (14 compact +2 reference), prior78; total94/compiler =188 exact exits: reference19, compact25, scoped22, storage/access28. Compact index11 (full root effect scene) NOT RUN. Combined storage mutation command timed out after GCC all3 and Clang first2 completed; isolated Clang access suite final PASS, no timeout counted. Guard8 TUs/34 edges and14 fixtures per compiler PASS; Node22.16 actual operational42 CLI PASS. Pinned decision/work-plan/operational scripts executed in V8 read-only filesystem adapter PASS (decision92 research/F51/A30/R38/E11/HA34/123 refs/15 nodes32 edges/8 negatives+3 cycles; plan16/225/10 negatives; operational42). Actual static Node filesystem CLI NOT RUN. Exact commands/logs in README055 and logs055. Host CompactLightPatch108->104 B, StoredOwnerCommand184->168 B, typed224 B unchanged, scoped fixture1120->1040 B, reference fixture2712->2504 B, transaction96 B unchanged. Same command GCC -Os -fstack-usage on parent and candidate: direct submit448/scoped submit528/direct dispatch752/scoped dispatch16 B unchanged (capacity3 fixture); no full live-chain/target claim. No new task/heap/frame/PCM/per-frame IO; same capacities and exact types. Archive Luma_EV-HOST-055_partial_snapshot.zip SHA256 f083f7e605b77389f483125d4c624e7d6943c1a974f0f3cfbabc8c5a077affc6, 97307 B,65 entries/64 manifest-verified. Root/control and relevant root/control/effect/consent test sources inspected via connector; no actual root compile. Direct Git DNS FAIL; previous full-root archives not found; connector dependency traversal exceeded per-call limit and private archive materialization unavailable. No full checkout/CMake/CTest, root/effect/control/consent transitive regression, actual tagged bridge/selected-ID/Manual, native policy/maintenance/durable floor/selector/undo, CI, target build, HIL or target resource/RT proof. No task DONE, risk closure, gate promotion, merge or paid/hardware/provision/release action. B02/B03/B05/B07/B09 open. ADR 0013 candidate.

### EV-HOST-056 — lineage-bound retained preset history and forward undo (partial HOST_EXECUTION)
Input HEAD `2d0c75fa500ac4af6af94229392e319f38ae2ca8`. EV-HOST-055 ZIP SHA256 f083f7e605b77389f483125d4c624e7d6943c1a974f0f3cfbabc8c5a077affc6, 64 manifest entries verified; 35 original source/policy/test Git blob IDs matched exact parent remote tree. Four changed local blob IDs matched remote create_blob: catalog cabd7760fe8de57abde6acf1e82e171904ded995, history bbb814cb1f8e254393cc398d05892b3296b6707e, history test 69d4167ffdad08fc06a040c776067e3d55ea93b3, mutation test 1a12d1bd1a7b7d15127d6c0988bad7bcc75cc563. Linux x86_64 GCC14.2.0/Clang17.0.0 strict C++20 -Os no exceptions/RTTI warnings-as-errors, nine direct positive executables ASan/UBSan nonrecovering, partial CMake3.31.6/Ninja1.12.1. Both full positive slices 11/11 (9 positives plus 2 guard tests) after selector transition strengthening at history59 groups; final history67 groups after boundary/foreign-lineage extensions rebuilt and rerun separately both PASS. New 1772 transaction cuts (four data+selector and two selector-only operations) +416 initialization cuts =2188, exact active/retained bytes, stale sequence, explicit pin/release, forward undo retaining high-water, no ordinary reuse, bad/duplicate/foreign records, recomputed CRC structural cases, terminal exhaustion and lost ACK forward recovery. Prior scoped84, compact65536+512, reference42/65536, access69, store87/354 cuts/1024 no-op saves, catalog55/1062 cuts/332 truncations/84992+26624 substitutions, scene30/65536 fuzz+65536 round trips, storage14/126 cuts all positive. New 12 compiled exact mutants per compiler (24 total) PASS. Prior GCC store7/catalog10 exact suites PASS; combined call timed out during access after seven exact probes; incomplete access suite not credited, remaining Clang old mutations and other old mutation suites NOT RUN (unchanged old APIs except additive restore helper). No timeout counted as success. Partial actual include guard9 TUs/37 edges and14 fixtures each PASS. Node22.16 actual operational42 CLI PASS. Exact pinned decision/work-plan/operational scripts executed in connector V8 read-only filesystem adapter PASS (92 research/F51/A30/R38/E11/HA34/123 refs/15 nodes32 edges/8 negatives+3 cycles; plan16/225/10 negatives; operational42); actual static Node filesystem CLI NOT RUN. Commands and raw logs in README056/logs056. Host medium1189 B, plan424 B, floor32 B at three test catalog entries; GCC -Os -fstack-usage individual prepare1392 B bounded, recover288 B, encode_data368 B, initialize848 B; no whole live-chain or target stack claim. No resident Graph/task/heap/frame/PCM or hot-path IO added. Archive Luma_EV-HOST-056_partial_snapshot.zip SHA256 efe635184f21b892816a64992a4fed1178a9e8c4e682b5e82853adcca6d26995,103005 B,65 entries/64 manifest-verified. Full repository CMake registration added but actual full checkout/CTest NOT RUN. No complete root archive in mounted files, B02/B09 access constraint unchanged; no repeat clone attempted. PresetStore history port and real ACK writer, durable independent floor source, app authorization, image/schema selector, actual native flash/power cut/maintenance, root/association, CI/targets/HIL/target resource and RT proof NOT RUN. This is a portable planner with independent host byte-write fixture, not physical durability or OTA qualification. No task DONE/risk closure/gate promotion/merge/paid/hardware/provision/release action. B02/B03/B05/B07/B09 open. ADR 0014 candidate.
