# EV148: isolated MQTT native producer witness (candidate, not admitted)

`mqtt_native_producer_exit_witness.hpp` and its adjacent C++20 host test model
an immutable, one-shot producer registration / deletion-callback receipt.
There are no ESP-IDF calls, no task deletion, no task state queries, no native
graph pointers or release, no scheduler or automatic native composition.
The host can exercise the state transitions, not authenticate a FreeRTOS
execution context. This proposal does not change the vendor candidate or
constitute a successful SDK/target qualification.

## Pinned source facts

Luma source reference: `b0c7b2b1a82f2c294d26ba4c603e8d30f326df63`.

ESP-MQTT `2c3e1e0942afcc5b3cea2710ffe220fe699da02a`:

- `mqtt_client.c` blob `dd0ca7f2146b3345471c769391943aa86551a4a2`,
  lines 1837–1842: MQTT task closes transport, expires outbox, marks state,
  calls `xEventGroupSetBits(client->status_bits, STOPPED_BIT)` and then
  `vTaskDelete(NULL)`. Lines 1927–1956: stop waits on the bit (potentially
  indefinitely); lines 923–946: destroy can delete the event group and free
  client. Stop sends a disconnect and may synchronously dispatch an error
  via lines 1943–46, 727–738, 2346–62 and 1060–78. Lines 898–902 configure
  the no-task event loop; lines 1650–1662 and 1701–1702 generate/process
  BEFORE_CONNECT from the MQTT task. Queue processing and callback transport
  must be examined together, not trusted merely from a payload event ID.
- `mqtt_client_priv.h` blob `c1ed038842f1641d2d45cab3d68755bd2639d65e`,
  lines 50–55: recursive API locking. `mqtt_client.c` lines 762–769 run the
  event loop with zero wait; normal admission must exclude additional
  producers, external loop runners, and custom event posting.

ESP-IDF `051e4c4eb20346e043cdd47bc388fde75ff8af63`:

- `event_groups.c` blob `108061b25422fd315a26a9c4b55b583a8e7e7a20`,
  lines 632, 645–649, 652: setting the bit can wake the waiter, release the
  lock, and then read `uxEventBits` from the group. Lines 689–702 can free
  the dynamic event group. The permitted interleaving is a proof gap; this
  is not a claim that a particular target has reproduced a fault.
- FreeRTOS `idf_additions.h` blob `a56504f79499584dae957867b5a7d7e2678e6571`,
  lines 216–243: public setter `vTaskSetThreadLocalStoragePointerAndDelCallback`.
  `freertos_tasks_c_additions.h` blob
  `ace35fcf59d64271766526ac5fd27dfedce2f24a`, lines 782–816: setter writes the
  selected TCB's pointer and deletion callback for an admissible index.
  A public pointer getter cannot read the callback function itself. Setter
  is void; pointer readback is not an independent callback readback.
- Xtensa `port.c` blob `558475de23195c8dec5b86251f1cda5156152118`,
  lines 606–630 and 658–675: TLSP cleanup invokes deletion callbacks.
  `tasks.c` blob `ee5b800eabd136efded02fdcfb179f6a07ef4495`,
  lines 4586–4609: idle cleanup establishes task not running on either core
  before TCB cleanup; line 4627 is the uniprocessor path; lines 4895–4915
  invoke port cleanup before freeing resources. A callback runs in cleanup
  context. It is not proof that stack/TCB/heap release has happened yet.
- FreeRTOS Kconfig blob `7df72816bff068275caf7593f3f2afaf35789462`,
  lines 81–90: slot count defaults to one, with index zero used for pthread;
  lines 397–406 control deletion callbacks. Both boards need actual config
  verification: slot count >=2, deletion callbacks enabled, positively
  reserved dedicated nonzero index, and qualified TCB memory overhead.
- `esp_event.c` blob `594679f34387cbcb60545e930ba37747aff98266`,
  lines 693–777 and 932–973: event-loop callback dispatch and unregister
  synchronize on its loop mutex. This alone does not establish producer
  exit, exact registration identity, or other API caller exclusion.

## Proposed qualified adapter boundary (pseudocode, not compiled)

1. Before startup, allocate a permanent anchor for a positive unique session,
   a real positively reserved nonzero TLSP index and qualified slot count.
   Anchor address and generation cannot be reused this boot. It is not a
   member of the disposable registration/client graph. Retain it even when
   quarantined, after receipt consumption or following an unexpectedly late
   native callback. Own all API access and callbacks, with no raw native
   handle/transport escaping and no custom event posting or other loop runner.
   Do not install from a guessed task handle, from the owner task, from a
   worker, or on the strength of start returning success.
2. At first authentic BEFORE_CONNECT only: independently establish actual
   producer context from pinned dispatch paths, exclusive startup/caller
   ownership, correct native client and registered handler/session, actual
   event ID and correct configuration. Actual SDK event queue and dispatch
   context must be source-audited. Reject missing/ambiguous paths. Reconnect
   notification must NOT create another registration; a qualified adapter
   must independently recognize an already installed matching task/session
   and not overwrite the slot, or quarantine instead.
3. Producer itself reads current task token (`xTaskGetCurrentTaskHandle()`),
   checks actual configured slot and positive slot reservation **including
   the hidden deletion callback field**. `pvTaskGetThreadLocalStoragePointer`
   readback of null is only a defensive collision check; not proof of empty
   deletion function slot. Prepare witness with the actual session/task/slot
   and prior pointer scalar; require success. Then in this same authenticated
   task, execute only the exact native setter:

   ```cpp
   // Illustrative only; not a stand-alone SDK adapter.
   vTaskSetThreadLocalStoragePointerAndDelCallback(nullptr, index,
                                                   &permanent_anchor,
                                                   exact_cleanup_callback);
   // Validate actual task, actual index and pointer-only readback after
   // setter returned. Source audit establishes exact function installation.
   auto observed = pvTaskGetThreadLocalStoragePointer(nullptr, index);
   // commit_install(prepared_key, actual_current_task_token, index,
   //                reinterpret_cast<std::uintptr_t>(observed)) == ok
   ```

   Commit only after successful exact call/return and readback, never in
   advance. No other writer to this slot is allowed during that task's entire
   lifetime. Source and configuration qualification, not host values, are
   the authority. If any part fails, permanently quarantine.
4. Owner acquire-observes `observe_binding(session)` to receive the exact
   registration only once. Pending is not proof of startup. The owner must
   keep independent callback/worker/session identity and verify the live
   running observation before its native retirement gate admits stop. Arm the
   witness with that exact registration and admitted stop session BEFORE
   releasing the native stop ticket to the worker. Explicitly prohibit
   external task deletion. Unexpected native deletion before arming is a
   quarantine condition, not proof that the stop path completed.
5. Kernel deletion callback receives actual index and pointer value, not
   deleted task identity. Exact callback function, permanently installed
   pointer, dedicated slot and no substitution bind it to the recorded task.
   Never query the current task in this callback (that identifies idle or
   cleanup context, not the deleted producer). The callback must perform
   only a small, bounded lock-free scalar state transition with release
   publication. No log, allocation, blocking, SDK call, graph/worker access,
   application callback or resource release. Callback entry pointing to an
   arbitrary or invalid pointer is not safely dynamically recognizable;
   provenance must be established by the actual source-bound installation:

   ```cpp
   // Illustration only. Callback-value provenance must already be proven.
   static void exact_cleanup_callback(int actual_index, void* actual_value) {
       auto* const witness = static_cast<MqttNativeProducerExitWitness*>(actual_value);
       // Actual callback signature provides no independent deleted task ID.
       (void)witness->record_delete_callback(actual_index,
           reinterpret_cast<std::uintptr_t>(actual_value));
   }
   ```

   Host tests of a foreign value passed to a known witness do NOT model
   arbitrary native pointer dispatch. If a broken native installation sends
   the wrong valid anchor pointer to this function, the callback itself has
   no independent task-ID signal with which to detect the substitution.
   Explicit exact source/config installation discipline is indispensable.
6. Producer acknowledgement may precede native stop's return. Retain it,
   but independently require accepted exact stop and unregister worker
   completions, every callback invocation (including rejected and synchronous
   stop/error callbacks) returned, local queue/fence drain, other API callers
   excluded, and the gate's same absolute deadline before applying the
   producer receipt to native detach. Do not destroy until all conjuncts are
   independently established. Do not automatically chain vendor operations.
   Observe the exact receipt once; recheck quarantine at gate admission.
   A receipt consumed and then invalidated cannot be retroactively revoked:
   source admission must establish exactly one cleanup callback/no duplicate
   dispatch; any observed ambiguity permanently quarantines retained state.
7. Unknown start, unobserved/incorrect task, ambiguous slot reservation,
   wrong context, missed callback, failed stop/unregister, deadline or
   anomalous receipt: quarantine this anchor and its dependent state;
   late acknowledgement never revives it. Do not wait in owner or kill/poll
   the task to manufacture proof. Never-started disposal must be a separate
   positively proven path, not inferred from start failure or run flag.
8. Even a valid TLSP cleanup receipt is not proof of freed TCB/stack/heap or
   elapsed-time budget; independently account for retained permanent storage
   and resources. No automatic resource-charge release based on the receipt.

If the TLSP mechanism cannot be source/config qualified, the unmodified
vendor remains blocked. A separate sanctioned patch could capture an immutable
permanent receipt pointer and identity before the last client access, publish
only a release scalar **after `xEventGroupSetBits(...STOPPED_BIT)` returns and
before `vTaskDelete(NULL)`**, and perform no subsequent client/group access.
Do not add this patch without distinct vendor/architecture admission and exact
source, patch, compile/link, target and scheduler evidence. This fallback has
no TCB/stack reclamation proof either.

## Host execution and mutations

Example commands from this directory (candidate, not a claim of execution):

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic -pthread mqtt_native_producer_exit_witness_test.cpp -o witness-test
./witness-test
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic -pthread mqtt_native_producer_exit_witness_test.cpp -o witness-test-clang
./witness-test-clang
```

Host tests assert early/pending receipt denial, one-shot bind handoff,
one-shot receipt, acknowledgement before worker return, bad slot bounds,
nonempty previous pointer, different task/session/index/readback/address,
stale foreign registration, early callback, duplicate callbacks, foreign
observer, timeout/late acknowledgement, failed stop and cross-thread scalar
publication/quarantine. They do not run MQTT or FreeRTOS. Mutation candidates
which must be rejected by host tests: permit slot zero; remove prep/commit
or owner handoff stage; skip identity/callback-value/index/readback checks;
allow callback before arm; reset/reuse anchor; permit second receipt; allow
late callback to clear a quarantine bit. Host tests alone do not detect every
memory-order mutation; review/analyze generated target code and race-test
separately. Target qualification must demonstrate lock-free bounded 32-bit
atomic instruction path (no libatomic/blocking), setter/getter and expected
cleanup call/link provenance, dedicated slot across all linked components,
exact native callback dispatch context, and per-board config/memory cost.
Scheduler tests should force the STOPPED_BIT waiter to return before event
group final access and show no detach/destroy until the independent witness;
test stop failures, no-start and synchronous retirement callbacks separately.
These target tests and any physical board execution remain separate pending
qualification and authorization, not inferred from a simulated host schedule.

Local execution status (initial baseline before subsequent threaded fixture refinements): GCC/Clang were not available on PATH and the WSL
query returned `Wsl/E_ACCESSDENIED`. Visual Studio BuildTools 2022 was
located off PATH and initialized from `vcvars64.bat`. The following host-only
MSVC x64 build and test completed with exit code 0, no compiler warnings and
stdout `MQTT portable producer-exit witness tests passed`:

```bat
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 mqtt_native_producer_exit_witness_test.cpp /Fe:witness-test-msvc.exe
witness-test-msvc.exe
```

This is a local host result only, from Visual Studio Developer Command Prompt
v17.14.42. GCC/Clang and actual native SDK/board tests remain unexecuted here.
