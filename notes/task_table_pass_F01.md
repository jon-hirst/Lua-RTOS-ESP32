# `task_table_pass.lua` under design fix F01 (single-owner VM with an event queue)

How `fs_images/gdisplay/task_table_pass.lua` would work if PLAN.md flaw F01 is
fixed with the proposed single-owner VM task + event queue.

## What `thread.start` becomes

Under the F01 fix, `thread.start(producer)` and `thread.start(consumer)` still
create two Lua threads (each thread has its own `lua_State` sharing the same
`global_State` — the script's comment at lines 7–9 stays literally true). What
changes is that neither becomes a FreeRTOS pthread that calls `lua_pcall` from
its own task. Instead, `thread.start` creates a `lua_State` via `lua_newthread`
(or a coroutine), puts it in the scheduler's runnable table, and marks it ready.

**The single VM task is the only OS task in the system that ever executes a Lua
instruction.** The two producer/consumer "threads" live inside that task and are
interleaved by a cooperative scheduler.

## How the script's control flow maps

The script works *unmodified* — every blocking call it uses becomes a yield
point:

| Script call | Current design | Under F01 |
|---|---|---|
| `event:wait()` (lines 32, 59) | Blocks the task in FreeRTOS | Parks the coroutine; the scheduler runs the next runnable one |
| `event:broadcast()` (48, 74, 89) | FreeRTOS event, listener list required | Queues the event to the target thread; makes it runnable |
| `tmr.delayms(500/100/200)` | `vTaskDelay` in the thread's task | Yields to the scheduler; the coroutine is re-queued after expiry |
| `table_mutex:lock/unlock` (43–45, 61–63) | Real pthread mutex, could be held across a preempted thread | Runs as-is, but see below |
| `thread.stop(producer/consumer)` (103–104) | Raw `vTaskDelete` — may kill a thread mid-Lua | Cancel flag; the thread terminates at its next yield point |

Execution order: the main script body runs first (`thread.start` just registers
the coroutines), reaches the pcall loop at line 97, and yields every 100 ms.
During those yields the scheduler runs producer (builds the table, deposits it,
broadcasts `data_ready`, delays 500 ms), then consumer (prints, broadcasts
`data_consumed`), then parks both. The producer→consumer→producer handshake then
continues to cycle correctly. Output is unchanged.

## What the fix makes simpler in this exact script

1. **Line 19 `table_mutex` becomes redundant.** In the cooperative model a
   running coroutine is never preempted except at its own yield points, and
   lines 43–45 contain no yields — no other coroutine can observe
   `shared_table` mid-update. That is not an accident of the fix; it is the
   model: lock-protected sections shrink to zero cost. (Keep it if you want
   the script portable to both models.)

2. **The 200 ms "guarantee both registered" hack (lines 81–89) becomes
   unnecessary** *if* the event implementation is the queued design: under a
   per-thread event queue, `broadcast` before `wait` is no longer "silently
   dropped" (the comment at lines 10–12) — it is delivered when the thread
   next waits. That comment documents a race-condition workaround for exactly
   the flaw this design removes.

3. **`thread.stop` stops being a dice roll.** At the moment
   `thread.stop(producer)` runs, the producer coroutine is parked inside
   `data_consumed:wait()` — under the current design that is a `vTaskDelete`
   on a blocked task; under F01 it is a safe unlink of a parked coroutine,
   with its registry refs unref'd cleanly (this is half of the F18 fix for
   free).

4. **Ctrl-C becomes unambiguous.** SIGINT currently lands in whichever
   coroutine's inherited hook fires first (flaw F08's wrong-thread routing).
   With everything running in the one VM task, the hook's interrupt targets
   the running coroutine — the pcall at line 97 catches it from the coroutine
   that was actually interrupted.

## The one companion change this script forces on the design

The single-owner VM only works if blocking primitives are **yield-based**, not
`vTaskDelay`-based. If `tmr.delayms(500)` stayed a busy `vTaskDelay` inside the
VM task, the whole VM — consumer, the main pcall loop, the event scheduler —
would freeze for 500 ms every cycle. So `tmr.delayms`, `event:wait`, and
`thread:sleep` must be reimplemented as "park me, wake me at time T / on event
X". The same rule applies to driver callbacks: GPIO ISR, MQTT `msgArrived`,
etc. — the native task enqueues, and the callback Lua code runs in the VM task
between scheduling quanta. This is also why F01 and F10 ("no unbounded Lua
execution inside library-critical contexts") are two halves of the same fix.

One honest limit of the model: a *genuinely* blocking C binding (a raw `uart`
read with no timeout, a flash write) can still stall the VM task, because there
is only one task. Cooperative scheduling hides that behind a uniform yield rule
at binding boundaries; it does not make blocking C calls disappear — that is
F15's (timeout policy) job.

## Conclusion

The test script creates two threads; they run *sequentially interleaved* inside
the single-owner VM, and the script's logic — the handshake, the output, even
the stop at the end — is preserved, and one of its documented race workarounds
becomes unnecessary.
