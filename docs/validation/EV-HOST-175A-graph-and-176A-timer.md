# EV175A and EV176A | 2027-01-02

## WP09.07 · failed graph fit and correction

[Run 53319323156](https://github.com/decopa-eng/Luma/actions/runs/53319323156) at 0f8eaf71ba473090f89c1a55f3f891e216bf2add failed all three profiles. Both host compilers stopped in qualification_core.cpp:291. GCC reported 8528 > 8192 B and ESP32 8304 > 8192 B. The local three-pixel fixture did not exercise this graph. Verified numbered transport, length, SHA-256, ZIP CRC and complete inner manifests (7+7+27).
- [Clang-FAIL](raw-public-runner-evidence/Luma-EV175-CI-Clang-FAIL-53319323156.zip) job 165124165907, 5614 B, SHA-256 0eb36491b0372ba0917e3bc81116bda1d7f0bb6ee6a0d9e98cb60b183af18fdc
- [GCC-FAIL](raw-public-runner-evidence/Luma-EV175-CI-GCC-FAIL-53319323156.zip) job 165124166384, 5287 B, SHA-256 022ec923d22953048f7f98008fc7f1b4d84828f6495457c5bb4d0ed72e5cd482
- [Native-FAIL](raw-public-runner-evidence/Luma-EV175-CI-Native-FAIL-53319323156.zip) job 165124166325, 31845 B, SHA-256 a81775b90af9e1d3996df29d3d51f001386ee572cf9c43dc03c91106247bb292

The unconditional mailbox and two admission copies were charged even in a graph with no consumer. Keep the original 8192 B arena and assertion. Default owners omit preview state. The explicit preview owner pays its full sizeof, with a compile-time relative footprint check. Re-run both profiles and native from this change. No preview-enabled RuntimeRoot admission, target runtime, network consumer, A15 or physical result. Step 12 needs a separately budgeted enabled composition before exposing a subscriber. Rollback must restore the pre-EV175 graph and tests together.

## WP11.01–03,08 · isolated timer

[Run 53319391873](https://github.com/decopa-eng/Luma/actions/runs/53319391873) at 79db886892372cbf6c3aeea4dedf0b36c032b69c, tree 8874d131af37f273a886be8d202b2e214b07f38f. HOST_EXECUTION PASS. See .github/workflows/ev176-daily-timer.yml for exact commands. Each compiler passed 5/5 steps with unchanged sources, ASan/UBSan, 100000 synthetic samples, 70 due slots, 14 candidates and 56 vetoes, 59 repeated fold boundaries, 42 groups, 23 exact mutants. Desktop owner/observation 120/72 B. Verified numbered transport, length, SHA-256, ZIP CRC and 6+6 inner hashes. No clock resolver, real dispatch, durable history or device acceptance.
- [Clang](raw-public-runner-evidence/Luma-EV176-CI-Clang-53319391873.zip) job 165124390975, 2871 B, SHA-256 fa251f30013d87c12ef2a2e1a72428d5539b0cf4827aa9ce46eef22a6f8b21c5
- [GCC](raw-public-runner-evidence/Luma-EV176-CI-GCC-53319391873.zip) job 165124391342, 2956 B, SHA-256 cb7ea9bed670697a1e9eb2f544ff743c912b2244d2c3ae9db6fd59f003f270a5
