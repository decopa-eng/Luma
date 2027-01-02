# EV-HOST-175B | WP09.07 | 2027-01-02

[Run 53319864505](https://github.com/decopa-eng/Luma/actions/runs/53319864505) on 59fad93c573f6f88ddbee4d436ca78cd77225624, tree 8e24707a0ff69503a31aae5600bf28f6e5dbc6c1. Commands and environment in [.github/workflows/ev160-power-narrow-native-full.yml](../../.github/workflows/ev160-power-narrow-native-full.yml) at that revision. Original failure and timer archive links in [EV175A/176A](EV-HOST-175A-graph-and-176A-timer.md).

- HOST_EXECUTION PASS. Windows x64 MSVC run_local.cmd after correction 87+52+48+40 groups and 10/10 mutants. Enabled three-pixel test owner 1536 B and coordinator 840 B on this host. GCC and Clang each 235/235 (119+2+95+17+2), 235 JUnit cases each with no failure/error/skip, including preview_output_owner_test, preview_mailbox_test and preview_mailbox_mutants. Source unchanged.
- TARGET_COMPILE_LINK PASS for the default esp32 native-increment, 16/16 required steps, unchanged checkout. 62 public and 36 app-private headers, 12/12 manifest negatives. 149504 B unsigned image. Original 8192 B fixture assertion unchanged. Default composition excludes the opt-in preview storage. Header parsing does not establish preview-enabled target execution or memory fit.
- EV176A supplement: 8/8 selected source SHA-256 per compiler matched local inputs. Real clock and dispatch remain open.
- Numbered log transport, ZIP length, SHA-256, CRC and full manifests verified, 23+23+34 inner hashes.
- [GCC](raw-public-runner-evidence/Luma-EV175A-CI-GCC-53319864505.zip) job 165125907098, 64974 B, SHA-256 ba7c8479b2942f3342e229b987ed932192a8396ac56dda858905e79e99758d18
- [Native](raw-public-runner-evidence/Luma-EV175A-CI-Native-53319864505.zip) job 165125907507, 49400 B, SHA-256 349450db17bd8d0733cca528c03c47b36863c27aa246413ca1d9970182bc43c1
- [Clang](raw-public-runner-evidence/Luma-EV175A-CI-Clang-53319864505.zip) job 165125907429, 65116 B, SHA-256 5b28ced8b50a62584d9d5710cd10b95db553ee450ba0146d9ad1b8e937bae06c

No physical tests, network preview, product admission, flash or release. Before live preview enablement, account for mailbox, admission copies and task stack in a measured enabled composition. Verify slow consumer isolation and authority revocation through the real adapter.
