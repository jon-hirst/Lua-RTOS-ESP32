# F01 alternative design: per-task Lua threads with a corrected global VM lock

An alternative to the single-owner VM + event queue fix for PLAN.md flaw F01.
The thread model stays unchanged: `thread.start` spawns a FreeRTOS task holding
its own `lua_State` (via `lua_newthread`), and all threads share `global_State`.
Correctness comes from fixing the *lock* instead of replacing the threading
model with a scheduler. The correctness comes from four composed fixes.

---

## A. Make the VM lock itself sound (the load-bearing fix)

Replace the bare pthread recursive mutex (`LuaLock`,
`lua/modules/sys/lua_adds.inc:66-91`) with a **project-owned recursive lock**:
one global instance, with an owner-task handle and an explicit depth counter
rather than pthread magic.

- **Longjmp safety.** Add `int vm_lock_depth` to `struct lua_State`
  (`lua/src/lstate.h`). `luaD_pcall` already saves a restore context per
  protected call — save the depth there too, and in its error path call
  `vm_unlock(depth_now − depth_saved)` before returning the error status. The
  hook-throw corruption (the hook releases the lock, the hook throws,
  `lua/src/ldo.c:556-567` re-lock is skipped) disappears: every error unwinding
  past locked frames releases exactly the locks those frames believe they
  hold, at the pcall boundary where Lua already resynchronizes everything
  else. This fixes the same class for every future throw site — the fix lives
  *in the unwind machinery*, not per call site.
- **Coarse granularity, on purpose.** Sound multi-threaded Lua must lock at
  *whole-call* (including whole-pcall) granularity, not at each `lua_*` API
  call — inside one C binding the Lua stack spans incoherent states across
  multiple API calls, so only the outer call boundary is GC-consistent. Keep
  the `lua_pcallk`/`lua_callk` locking as is; the depth accounting makes it
  repairable rather than fatal. The project's current "lock across whole
  pcall" shape is not itself wrong — the missing depth restoration is.

## B. Every entry into Lua takes the lock — including foreign tasks

- `luaS_callback_call` (`lua/common/sys.c:109-125`) acquires the VM lock
  around its `lua_pcall`. This fixes the "absent" half of F01: the
  MQTT/telnet/http/CoAP/LoRa/websocket callbacks, the timer daemon, and the
  sensor tasks all become serialized participants instead of racing ones.
- The lock implementation is task-identity-based recursion: a callback
  arriving on a task that is not currently running Lua blocks on the lock; a
  nested call from the same task re-enters normally.
- Never call `vm_lock` from ISR context — ISR-origin events must go through
  F13's deferred-task primitive (the pattern already used by the LoRa
  gateway's DIO ISR). The generic `mtx` wrapper's broken ISR branch (F12)
  must not be reused here.

## C. The "sleep freezes the VM" problem: release the lock at blocking primitives

With a coarse lock, the fix is an explicit blocking protocol:

```c
/* inside a binding, at the block point */
vm_unlock(L);                       /* depth 1 → 0; other tasks may run */
rc = block_here(&timeout);          /* vTaskDelay, xEventGroupWait, recv, ... */
vm_lock(L);                         /* re-acquire before touching the stack */
```

Wired into: `thread.sleep/sleepms/sleepus`, `event:wait` (parked waiting),
timer delay, `tmr.delayms(100)` loops, blocking reads/writes with finite
timeouts, MQTT connect waits, HTTP reads. Two rules make it safe:

- **Release only at GC-consistent points** — inside a C binding before the
  blocking call, when the stack is at a call boundary (which is exactly where
  blocking code already sits).
- **Never hold a foreign C lock while waiting for the VM lock** — this is the
  F10 deadlock cycle (Paho's `msgArrived` runs on the library's receive
  thread under `mqttasync_mutex`). The middleware glue must copy the payload
  and drop its own mutex *before* calling into Lua; for library-owned threads
  (Paho's receive thread also holds the library-internal mutex) use F13's
  dedicated dispatcher task: enqueue a payload copy, the dispatcher takes only
  the VM lock, runs the callback, frees the copy. The library thread never
  waits for Lua.

While a released thread is parked, nobody mutates its `lua_State` stack — its
own task is blocked, other tasks touch only their own states — so the GC
(running under the same global lock on whichever task allocates) can safely
traverse the parked thread's stack. This is the same guarantee the current
design accidentally has, now made explicit.

Also: use a FreeRTOS mutex with priority inheritance (the recursive variant
has it) so a low-priority task inside a long C region cannot starve the
priority-12 Lua task indefinitely, and feed the TWDT at the block point
(which is where a task can stall for real).

## D. Lifecycle and cancellation become lock-aware

- **`thread.stop` stays a real task kill, but only ever kills a parked task**:
  set a cancel flag, let it reach its next yield point (the blocking primitive
  returns `cancelled`), and `vTaskDelete` only if the task is parked — never
  while it owns the VM lock (the owner-dead freeze from F18 is structurally
  removed). For a thread stuck in C that never yields, fall back to
  force-kill *after* the lock is confirmed free — with a logged warning.
- **The thread body is wrapped in its own `lua_pcall` inside the spawned task**
  (`lua/modules/sys/thread.c:131-176` — currently `luaL_checktype` is
  unprotected and `luaD_throw` would longjmp across the task boundary):
  errors are contained, exit cleanly unrefs the registry references, and the
  thread's `lua_State` is closed under the lock by the exiting task itself.
- **VM restart (`main/main.c:69-84`)**: `lua_close` runs under the lock after
  all Lua threads are stopped or parked, so the stale-`gL` and
  dangling-`thread->L` problems from the restart entry get a defined protocol
  instead of luck.

---

## How `fs_images/gdisplay/task_table_pass.lua` behaves under this design

Unlike the single-owner design (see notes/task_table_pass_F01.md), the script
is preserved *with real threads*: producer and consumer are two actual
FreeRTOS tasks, each with its own `lua_State`, and the shared-global +
`table_mutex` pattern stays meaningful. No script edit is needed.

- The two tasks run in parallel until either of them calls into Lua; the VM
  lock serializes the Lua portions. Interleaving happens at the blocking
  points (`event:wait`, `tmr.delayms`) where each task releases the lock.
- The handshake (`data_consumed` → build table → `data_ready` → print) works
  exactly as today. The event drop-before-registration behaviour (script
  comments, lines 10–12) is unchanged by this design — the 200 ms
  registration workaround at lines 81–89 is still needed unless the event
  layer is separately changed to a queued design.
- `table_mutex:lock/unlock` remains genuinely load-bearing here (cross-yield
  races on `shared_table` are still possible, unlike in the single-owner
  model).
- `thread.stop(producer/consumer)` is safe under rule D: both tasks are
  parked in `event:wait` (or `tmr.delayms`) at stop time, so the stop is a
  clean cancellation at a yield point, never a `vTaskDelete` of a task that
  owns the VM lock.
- Ctrl-C routes to the running task's hook as today; the lock-depth
  restoration from fix A means an interrupted pcall no longer leaves the
  global lock corrupted — which is what today's REPL Ctrl-C path silently
  does.

---

## Trade-offs vs the single-owner design

| | Single-owner VM + event queue | Per-task threads + corrected lock |
|---|---|---|
| Script semantics for `task_table_pass.lua` | Cooperative coroutines; mutex becomes redundant | Unchanged — real tasks, mutex still meaningful (cross-yield races stay possible) |
| Migration size | Large (scheduler, event plumbing, every blocking primitive reworked as "park") | Smaller (depth fix + lock in `luaS_callback_call` + release-at-block-point helpers) |
| Ordering deadlocks | Mostly impossible by construction | Still possible — disciplined by the two rules in B/C instead of enforced by the architecture |
| Memory/RT overhead | One task, small per-thread stacks | One FreeRTOS task + stack per Lua thread (the 10 KB each the Kconfig already budgets), plus task-switch overhead |
| Blocking C binding stalling the VM | Inherent limit | Same inherent limit |
| Callback latency | Events processed between scheduler quanta | Callback task blocks on the VM lock (bounded by whatever holds it) |

The honest characterization: this design removes the **corruption** and the
**lock leak on error** with a contained, mechanical fix, and removes the
**freeze** with an explicit release protocol — but it keeps
*deadlock-by-composition* as a possibility in a way the single-owner design
does not. The rules ("no Lua under foreign locks", "release before blocking")
have to be enforced by review; an unlucky future binding can still reintroduce
an ABBA cycle. The single-owner model is architecturally stronger; this
alternative is the smaller, incremental change that preserves
`thread.start`'s existing semantics.

---

## Component checklist

1. `lua/src/lstate.h`: `int vm_lock_depth` in `struct lua_State`.
2. `lua/src/ldo.c`: save/restore `vm_lock_depth` in `luaD_pcall`; unlock the
   difference on the error path. (Also covers the `luaD_hook` throw path.)
3. `lua/modules/sys/lua_adds.inc`: replace the pthread recursive mutex with
   the project-owned recursive lock (owner task handle + depth), with
   priority-inheritance semantics.
4. `lua/common/sys.c`: `luaS_callback_call/_return` acquire the lock around
   `lua_pcall`.
5. Blocking-primitive helpers (`vm_unlock` at block, `vm_lock` after):
   `thread.sleep*`, `event:wait`, timer delay, finite-blocking reads/writes,
   MQTT/HTTP waits; TWDT feed at the block point.
6. Middleware glue: no Lua under foreign locks (`mqtt.c:433-459` copy-then-
   call); Paho callback dispatcher task per F13.
7. `lua/modules/sys/thread.c`: pcall-wrapped thread body; cooperative
   `thread.stop` (cancel flag + yield-point check; kill only unlocked parked
   tasks); registry refs unref'd on exit; thread `lua_State` closed under the
   lock by the exiting task.
8. Restart path (`main/main.c`): join/stop threads, `lua_close` under the
   lock, clear the cached global `gL`.
