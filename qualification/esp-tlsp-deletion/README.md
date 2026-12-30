# Candidate: isolated TLSP deletion callback API witness (not product)

**State:** source-only candidate; native compile/link and target artifact audit must be run on the authenticated pinned SDK runner before receipt acceptance. No device, SDK API, task, callback, flash or product execution was performed. Source candidate is separate from default firmware. Public compile/link qualification pending; no SDK operation execution.

## Pinned SDK observations

ESP-IDF `051e4c4eb20346e043cdd47bc388fde75ff8af63`, tree `798452144f9675ca32cd3700eac2f0b961da279a`. Exact input blobs are embedded in the audit script. Key source coordinates:

- `components/freertos/Kconfig` blob `7df72816bff068275caf7593f3f2afaf35789462`, lines 81–90 (1–256 user pointers; default 1; index 0 reserved) and 397–406 (callback config and extra backing storage).
- `components/pthread/pthread_local_storage.c` blob `a9e17a7a6806d1548df0a544226f0fe6bcd06d56`, lines 18–23, 159–177 and 192–225: pthread uses slot 0. Slot 1 is allocated only for this isolated witness—not reserved in Luma's product architecture.
- `components/freertos/config/include/freertos/FreeRTOSConfig.h` blob `4634a2dec086b823e4994e2dad391ead7cc5180e`, lines 116–124, 285–292: callbacks double physical backing count (pointer slots first half, callback pointers second). Validate positive slot against configured **user** count, not doubled count.
- `components/freertos/esp_additions/include/freertos/idf_additions.h` blob `a56504f79499584dae957867b5a7d7e2678e6571`, lines 207–245: exact callback type `void (*)(int, void*)` and combined setter `void (TaskHandle_t, BaseType_t, void*, TlsDeleteCallbackFunction_t)`.
- `components/freertos/esp_additions/freertos_tasks_c_additions.h` blob `ace35fcf59d64271766526ac5fd27dfedce2f24a`, lines 780–834: actual combined setter updates pointer and deletion callback in paired halves; bounds check uses half the doubled count; no return receipt. Do not use dynamic indexes.
- `components/freertos/FreeRTOS-Kernel/include/freertos/task.h` blob `a52179fccd3abb2515e13a7e5e153239a7d1a181`, lines 1574–1584, and `tasks.c` blob `ee5b800eabd136efded02fdcfb179f6a07ef4495`, lines 4469–4510: exact getter `void* (TaskHandle_t, BaseType_t)`. Getter and plain setter use the full backing array limit. Getter alone does not lock, reserve, establish synchronized ownership or validate task generation. Plain setter is not used by witness. `tasks.c` line 6474 includes additions, so both native get/set symbols should link from `esp-idf/freertos/libfreertos.a(tasks.c.obj)`.
- `components/freertos/FreeRTOS-Kernel/portable/xtensa/include/freertos/portmacro.h` blob `34f387ff25c766b5acf2d2ccd4b7ab76be31f56d`, line 511 maps cleanup to `vPortTCBPreDeleteHook`.
- `components/freertos/FreeRTOS-Kernel/portable/xtensa/port.c` blob `558475de23195c8dec5b86251f1cda5156152118`, lines 606–633 and 658–675: cleanup invokes the indexed callback with stored pointer, validates executable callback pointer and then continues port cleanup. Native hook should be owned by `port.c.obj`. The comment concerning critical section at line 624 must not be turned into a universal scheduling/locking guarantee.
- `tasks.c` lines 1342–1461 and 4595–4627: currently running/self-delete tasks reach cleanup through idle termination processing; non-running targets may reach cleanup directly through deleting caller. `prvDeleteTCB` lines 4895–4945 invokes port hook **before** remaining TLS block and conditional stack/TCB reclamation. Never equate callback observation with TCB freed, callback identity authenticated, all producers detached or scheduler completion. The pinned source comments and actual lock-release path disagree in general wording; no callback execution context/reentrancy or time guarantee is inferred.

## Candidate build and evidence

- Same ESP32, revision, Picolibc, `-Os`, strict C++20, exceptions/RTTI disabled, 4 MB/partition profile as previous isolated witnesses. Explicit legacy non-SMP dual-core SDK, two user slots, callbacks enabled. C++ asserts positive slot 1, configured user-slot count at least 2, physical backing count double user slots, precise function signatures, 32-bit pointer/index ABI, two cores. The exact resolved profile records 2 user / 4 backing slots.
- Exactly three C++ TUs, main only component with explicit FreeRTOS dependency. `app_main()` retains probe/layout addresses without invoking them; no product includes. The probe contains only calls to get pointer and combined setter, plus a reference to callback defined separately. The hypothetical probe's null checks and read-before-write do **not** make it a product runtime implementation or atomic ownership operation. The callback is deliberately inert, performs no publication or dereference, and has no external direct reference.
- Audit validates clean exact Luma/SDK commit and selected SDK blobs, separate build directory, generated SDK configuration, selected source compile rows, actual Xtensa 15.2.0 compiler, direct undefined references and relocations, linked ELF/map ownership of pointer get/set functions, callback and port hook, target layout equality before/after link, `ninja -t deps` requirements, image/partition inspection, plus no calls in disassembled entry/callback and positive call receipts in probe/port hook. The script does not invoke or execute linked image or call SDK APIs.
- Build command (Linux with existing candidate SDK activated and exact source commit):

```sh
mkdir -p "$RUNNER_TEMP/tlsp-deletion"
python3 tools/qualify_esp_tlsp_deletion.py \
  --source-commit "$EXACT_LUMA_COMMIT" \
  --output "$RUNNER_TEMP/tlsp-deletion/esp32"
```

Use only `build`, never `flash`, `monitor`, `run`, device, provisioning or SDK runtime. Requires reusable native ESP32 candidate runner; runner output location absent before starting. Receipts and artifact naming are `esp_tlsp_deletion_qualification.json`, `luma_esp_tlsp_deletion_qualification_not_product.{elf,map,bin}`, selected original objects, compile DB, sdkconfig and generated header. Retain audit failure for diagnosis; never convert an absent or failed native receipt into PASS. Parent may adapt evidence profile/action to the dedicated script with an isolated artifact naming suffix, no new product component and no changes to production SDK configuration. Exact runner execution is migration integration work not performed by this agent.

## Remaining gates

- Product slot ownership registry across all SDK clients and per-task sites, no handle ABA/stale TCB, stable retained registration/context with immutable generation identity, controlled worker-owned install point and checked-read policy, explicit callback identity and bounded publication/consumption, no callback reuse after teardown. Non-null task handles alone are insufficient; reading a value neither authenticates a task generation nor reserves/locks its slot.
- Contract for callback may be invoked from idle cleanup or deleting context, not necessarily deleted worker. No lock-free claim, scheduler progress/time, blocking, allocation, network or native callback lifetime proof. No callback means fail closed: do not infer completion from worker return or deletion request acceptance.
- Compile/link witness can establish only selected type, config, symbols, emitted references and code ownership. No proof of real deletion callback execution, producer quiescence, physical task lifecycle or hardware authorization. The inert callback must not be connected to the portable identity/evidence gate until a separately accepted binding/lifetime design and qualified runtime witness exist.
