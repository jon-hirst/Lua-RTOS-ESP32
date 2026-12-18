# Design flaws — Lua-RTOS-ESP32-v5.5

Architecture audit of the whole project: Lua core (`lua/src`), driver framework
(`sys/drivers`, `sys/sys/driver.c`), VFS/filesystems (`sys/vfs`, `sys/sys/mount.c`,
`sys/syscalls`), networking (`http`, `telnet`, `websocket`, `coap`, `mqtt`,
`lora`, `captivedns`, `net_*`), threading (`pthread/`, `lua/modules`), and
display/sound/misc (`gdisplay`, `FabGL`, `sdisplay`, `sound`, `motion`,
`rc-switch`, `edit.c`, `nmea`). Findings are ranked worst first. Every finding
was verified against source; line references are from the working tree at audit
time. Line-level bugs cited are evidence of the underlying design pattern, not
the inventory itself.

---

## 1. The Lua VM has no thread-ownership model — mutual exclusion is simultaneously absent *and* broken

The worst flaw in the project. It fails in both directions at once:

- **Callbacks into Lua run with no lock at all**: `luaS_callback_call/_return`
  (`lua/common/sys.c:109-125`) is a bare `lua_pcall` on the shared `lua_State`,
  and it is the funnel for callbacks from the Paho MQTT receive thread
  (`lua/modules/middleware/mqtt.c:428-463`), one telnet thread per connection
  (`telnet/telnetsrv.c:199-214`), *two* http worker threads that can run the
  same Lua page simultaneously (`http/httpsrv.c:1477,1492`), CoAP, LoRa,
  websocket, timer, sensor, and rc-switch tasks. Two threads inside one
  `global_State` means string table / GC list / stack corruption — concurrency
  bugs guaranteed by design, patched one callback at a time.
- **Where locking does exist, it is the wrong shape**: one global recursive
  mutex is taken at entry of `lua_pcallk`/`lua_callk` and released at return
  (`lua/src/lapi.c:1076-1093`), i.e. held across *all* Lua execution — a thread
  `sleep()`ing inside a pcall freezes the entire VM. Worse, `luaD_hook` releases
  the lock around the hook (`ldo.c:556-567`); when the hook (Ctrl-C / execution
  timeout) throws, the re-lock is skipped and the longjmp unwinds frames that
  "believe" they hold it — the recursion count is permanently wrong after every
  ordinary interrupt.
- **Safety depends on an unused Kconfig pair**: `luaconf_custom.h:13-28` —
  flipping `CONFIG_LUA_RTOS_LUA_USE_JIT_BYTECODE_OPTIMIZER` silently removes all
  VM locking.

Bug classes it keeps producing: random data corruption that looks like GC bugs,
total freezes, "works until two events coincide" heisenbugs.

**Highest-leverage fix in the entire codebase**: a single-owner VM task with an
event queue — foreign threads enqueue events, the VM task executes them.

## 2. Any malloc failure anywhere runs a full Lua GC, twice, from an arbitrary task, with no VM lock

`__wrap__malloc_r/_calloc_r/_realloc_r` route every OOM in the image — lwIP,
openssl, IDF internals, anything — into `__garbage_collector`
(`sys/syscalls/common.c:53-78`), which calls `luaC_fullgc()` twice with no
LuaLock, and re-enters itself since the GC allocates. That is unrecoverable
heap corruption waiting to happen, not a patchable bug. It is also ineffective
by construction: the Lua heap is in PSRAM (`lauxlib.c:1051-1059`), so the
failing internal-RAM pool is never the one the GC frees.

**Fixed with a correction to the "ineffective by construction" claim** — `CONFIG_SPIRAM_USE_MALLOC=y` with
`SPIRAM_MALLOC_ALWAYSINTERNAL=16384` means large `malloc`s (and small ones
when internal RAM is full) are served from PSRAM, so a GC that frees the Lua
heap *can* rescue real OOMs; the decision was to fix, not remove. Now
(`sys/syscalls/common.c`) the hook: gates on `LuaVMActive()` (boot/teardown/
VM-restart dead zone), holds an atomic re-entry guard, serialises with the VM
via `LuaTryLockRaw(20 ms)` — a raw recursive take that never touches
`L->vm_lock_depth` — re-checks liveness after the take (closes the
park-during-shutdown race), then runs `luaC_fullgc(L,1)` twice and releases
via `LuaUnlockNoState()`. Every bail-out leaves the allocation simply failing.
Lua's own allocations already emergency-collect in `lmem.c` and never pass
through `_malloc_r`.

## 3. LoRa node: LMIC's critical sections were compiled out, and the driver has a verified permanent deadlock

- `#define LMIC_HAL_INTERRUPTS 0` (`lmic_hal.c:63`) makes
  `hal_disableIRQs/hal_enableIRQs` no-ops — the LMIC scheduler's only critical
  section is silently deleted while foreign tasks mutate
  `OS.scheduledjobs/runnablejobs` concurrently with the run loop.
- LMIC caps payloads at 52 bytes, but `lora_tx` allows >52 bytes:
  `LMIC_setTxData2` returns −2, the return is **ignored**
  (`lmic_hal.c:407-415`), and `lora_tx` then blocks forever on `portMAX_DELAY`
  *while holding `lora_mtx`* (`lora_lmic.c:620`) — the entire LoRa driver
  deadlocks permanently with no diagnostics.
- The IRQ wakeup path is a **1-slot queue with two producers and ignored send
  failures** (`lmic_hal.c:201,101-105,299-303`) — a dropped event means the
  transceiver IRQ is never processed and LMIC waits forever.

**Fixed (F03)** — the three items above are now: (1) `hal_disableIRQs/
hal_enableIRQs` are a real recursive-mutex critical section on `lmic_hal_mtx`
(the old `mtx_init(..., 0)` never created a semaphore at all, per
`sys/sys/mutex.c`'s early return, so the section could not work on any build);
task-context mutual exclusion rather than a global interrupt freeze, which is
the shape that protects `OS.scheduledjobs/runnablejobs` against the real
foreign caller (`lora_setup` → `os_setCallback`) since the DIO ISR only posts
a wakeup. (2) The wakeup queue is replaced by the runloop task's latched
task notification (`LMIC_WAKE_DIO`/`LMIC_WAKE_RESUME` bits, `xRunLoop` now
set at `os_runloop` entry where it had only ever been an initialized-to-NULL
dead global): wakes arriving while the runloop runs a job are retained, not
dropped; the `!OS.scheduledjobs` sleep test also moved inside the critical
section. (3) `LMIC_setTxData2`'s return is checked in `hal_lmic_command` and
rejections free the payload and signal `evLORA_TX_REJECTED` (new
`LORA_ERR_TX_REJECTED`, "payload rejected: exceeds MAC frame size"), which
`lora_tx` waits on, so an oversized payload errors back instead of deadlocking
the driver. Remaining, out of F03's scope: `lora_tx` still mutates LMIC state
directly from the lora task (`LMIC.seqnoUp`, `LMIC_setDrTxpow` →
`engineUpdate` → radio SPI) instead of routing through `lmicCommand`, so the
runloop and the lora task can still race around the radio; that belongs to
the F10 one-event-queue rule.

## 4. Filesystem: mount/umount has no error contract, and umount/format destroys live open files

- `mount_backend()` returns success regardless of backend result —
  `if (mount->mount(npath) == 0) {...}` then falls through to `return 0`
  (`sys/sys/mount.c:712-730`), and backends never set errno on failure
  (`lfs.c:814/858`, `romfs.c:566`, `ramfs.c:603`). `umount()` ignores the
  backend return and clears `mounted` unconditionally. Callers (including Lua
  `os.mount`) cannot detect failure.
- `vfs_lfs_umount` frees the filesystem while the IDF fd table still holds fds
  into it; `lstdestroy(&files, 1)` frees live `vfs_file_t` objects
  (`lfs.c:861-883`; same in spiffs/ramfs). `format` does umount+remount under
  live handles. No "filesystem busy" concept exists; fd ownership is split
  across three tables with no reference counting.
- The logical→physical path invariant ("fs is registered at /<its-name>") is
  undocumented and only *sometimes* held: lfs/spiffs/romfs/ramfs hardcode their
  `esp_vfs_register` path while FAT registers at the logical target it receives
  (`fat.c:196-198`) — FAT mounts are broken by the mismatch.

**Fixed (F04)** — (1) `mount()`/`umount()` in `sys/sys/mount.c` enforce the
contract: a missing backend or a backend failure returns −1 with errno
(EINVAL / the backend's errno or EIO) and leaves the mount table unchanged;
`umount()` passes the normalized path and only releases the mount point on a
zero backend return; `os_format` reports the format result. All backends set
errno on their failure paths. (2) Reference counting + "fs busy": `lstcount()`
(sys/sys/list.c) counts live fd wrappers per backend, a per-backend
open-directory counter lives in `sys/vfs/vfs.c` (`vfs_dir_open_count`), and
lfs/ramfs/romfs/spiffs umount refuse with `errno=EBUSY` while either is
nonzero. Teardown additionally: a per-backend mounted flag — cleared first
thing in umount and gated at the top of open/opendir — makes opens racing the
teardown self-reject instead of touching freed state, and the files list is
destroyed and re-initialised empty so a stale fd after removal returns a
clean EBADF instead of hitting a freed list mutex. Formats propagate the
umount/umount+remount results (busy refuses the erase) and esp_vfs_register/
unregister results are checked instead of `ESP_ERROR_CHECK`-abort or ignored.
(3) FAT now holds the invariant: fixed `FAT_PHYSICAL_PATH "/fat"` registration
(`fat.c`), with umount/format/fsstat addressed by the stored physical path,
and `sd.c`'s bind-level `sd:mount/umount` go through `mount()/umount()` so
the framework's logical table and the physical registration can no longer
diverge. Remaining gaps, documented honestly: fd operations already in flight
across a umount's teardown, or an open/close racing the busy check exactly,
are outside a wait-drain policy (F05 scope); and the IDF-managed fd table
behind FAT cannot be counted without IDF-private APIs, so FAT umount has no
fs-busy rejection.

## 5. No teardown/lifecycle convention anywhere

The driver framework has `setup`/`DRIVER_REGISTER` but no teardown phase:
display, CAN, uart, eth, stepper, rmt, and most other drivers never unlock the
GPIO locks they take at init (lock/unlock census: uart 2/0, can 2/0, eth 9/0,
ili9341 3/0, st7735/st7789/tm1637/pcd8544/owire/MCP23S17/adc/dac 2/0; only
encoder, i2c, nzr, pwm, spi call `driver_unlock` at all). Displays cannot be
torn down at all; `uart_stop` never releases locks. Servers fare no better:
`vTaskDelete()` of tasks blocked in `recvfrom` leaves lwIP API locks held, and
the LoRa gateway's DIO ISR handlers are never detached while their queue is
deleted (`gateway.c:927-961,948-951`). Every future "close/uninit" feature must
rediscover what to release. This is the generator of the largest PLAN.md
category ("locks/handles not released on every path").

**Fixed (F05, framework + two worst cases implemented; census continues)**
The teardown convention now exists: a driver registers an optional destroy
function into the `.driver_destroy` linker section (`DRIVER_DESTROY(lname,
destroyf)` in driver.h — zero touch for the ~40 registration sites),
collected with a null terminator in `sys/ld/lua_rtos.ld` and run by
`driver_destroy(name)` / `_driver_destroy_all()` in driver.c. The contract
is on the macro: the destroy function owns releasing what its units hold
(locks via `driver_unlock_all`, queues, tasks, ISRs) and must be idempotent.
Implemented: **uart** — `uart_stop` is a real per-unit teardown (IRQ handle
stored in the new `struct uart.intr` and esp_intr_free'd — the handle was
discarded before, CONF0 stopped, RX queue deleted, flags cleared, and
`driver_unlock_all` releasing the RX/TX GPIO locks; previously uart held 2
locks and released 0), with a driver-level `uart_destroy` registered.
**LoRa single-channel gateway** — `lora_gw_unsetup` detaches the DIO ISRs
before deleting the queues their ISR posts into (the deleted-queue send),
exits the three tasks cooperatively (`gw_running` flag, bounded queue wait
in the DIO task, flag checks on each wake — the ttn waits already time out),
then deletes the queues and only then closes the sockets. Remaining census
(explicit, each closed when its uninit feature is implemented): CAN, eth,
ili9341/st7735/st7789/tm1637/pcd8544/owire/MCP23S17/adc/dac still release
nothing; displays are not yet tearable; the other servers' vTaskDelete-of-
blocked-tasks teardowns (http/telnet/websocket) belong to F10/F14's
conventions.

## 6. The return-value/error convention conflates three meanings of NULL — and `driver_error()` structurally returns "success" on internal OOM

- `net_http_get` returns NULL on transport/header error with uninitialised
  `response->code` (`net_http.c:223-225`); `net_http_read_response` *never*
  returns an error, producing infinite read loops at the Lua layer
  (`net_http.inc:90-99`, `lua_pushlstring` with a possibly negative length).
  `net_lookup` returns success having resolved nothing (`net.c:314-356`).
- `driver_error()` mallocs per error and on OOM returns NULL — indistinguishable
  from success across 557 call sites; no `free` helper exists anywhere,
  `driver_lock`'s fast path leaks the wrapper struct (`driver.c:295-307`), and
  two drivers malloc the `msg` field (`wifi.c:293-306`, `eth.c:98-108`) while
  the rest use literals — any consumer's "free the struct" rule leaks one shape.
- `esp_err_t` → error translators are whitelists that swallow unknown codes
  (`rmt.c:297-306`, `i2c.c:384-392`) — bad-argument failures become success.
- Error attribution is decoupled from message tables (`rmt` raises GPIO-driver
  errors carrying RMT codes, `rmt.c:310-311,447-448`).

**Fixed (F06)** — (1) `driver_error()` never returns NULL: an OOM during
error reporting returns a shared static fallback driver_error_t (generic
message; `driver_get_err_msg` tolerates its NULL driver), so the ~557
`if (error)` sites can no longer read internal OOM as success; the `unit`
and `lock_error` fields, never previously initialised on the malloc path,
are set. One free rule exists as `driver_error_free()` (driver.h/driver.c):
frees the wrapper, a heap msg only for OPERATION errors
(`memory_check_in_heap`, the same shape error.c used to hand-roll — heap
messages in wifi/eth are now ownership-clean), and `lock_error` for LOCK
errors; the fallback and NULL are accepted no-ops; `luaL_driver_error`
routes through it. `driver_lock`'s revoked fast path no longer leaks the
wrapper returned by `lock_resources` (it extracted `lock_error` and
returned it bare). wifi/eth's unformatted-message path no longer
panics on its own 40-byte malloc failure — it returns a fixed-message
error instead, and eth's copy-paste message says eth. (2) The NULL
conflation trio: `net_http_get` returns `NET_ERR_INVALID_RESPONSE "no
response line"` on a failed header read (was NULL success with
`response->code` unset); `net_http_read_response` errors on `SSL_read <= 0`
(was: silent `size` undecrement → infinite Lua read loop; `readed == 0`
means peer closed with bytes owed since a completed transfer reduces size
to 0 first); `net_lookup` returns `NET_ERR_NAME_CANNOT_BE_RESOLVED` when
getaddrinfo succeeds with no AF_INET result (was: NULL success, caller's
address left as-is). (3) Translators: `rmt_check` errors on everything
except `ESP_OK` (unknown codes → generic `RMT_ERR_FAIL "esp error not
mapped"`), with the four ESP_ERR_INVALID_STATE-tolerant sites verified to
still pre-filter; `i2c_new_master_bus`'s check gained its missing else
branch. rmt's sanity checks attribute `RMT_DRIVER`, matching the tables the
error layer resolves.

## 7. Every driver and Lua binding hand-writes its error-path cleanup

There is no error-unwind convention (no goto-clean, no RAII helper; the binding
layer's `luaL_exception` explicitly documents "instructions after this call are
not executed" — `lua/modules/sys/error.c:56-147`, with ~208 call sites across 34
files). Live instances:

- One bad RMT allocation in `stepper_setup` leaves the global stepper mutex
  *permanently locked* (`stepper.c:509,596-622`).
- `rmt` setup failures leak the global mutex + receive queue + pin locks
  (`rmt.c:327,359,367,409-427`).
- `sensor_setup`'s teardown ladder is repeated four times and its `default:`
  case leaks instance+mutex (`sensor.c:437-514,461-463`); `encoder` setup
  failures leak ISRs pointing at freed structs (`encoder.c:265-306`).
- `lmqtt_subscribe`'s failure path leaves `mqtt->mtx` held → the whole MQTT
  client hangs (`mqtt.c:693-697`).
- `levent_create` calls `free()` on GC-managed Lua userdata (`event.c:196,214`);
  `levent_broadcast` double-unlocks on the wait path (`event.c:420,441`).

This is the single biggest generator of the recurring PLAN.md categories.

Fixed by PLAN.md F07 (steps 1-4), with the convention stated in F07 itself:
a setup that acquires resources in sequence unwinds them in reverse order
through one cleanup label — goto fail — instead of a hand-written ladder
per error site; no error path may leave a lock taken, an ISR attached or GC
memory freed; a binding must not hold a mutex across a throwing call
(luaL_error longjmps — `lua/modules/middleware/mqtt.c`'s
lmqtt_subscribe/add_subs was the live example). stepper_setup (one ladder;
unit marked setup only when fully built, channel/encoder/locks/memory
freed), rmt_setup_rx/rmt_setup_tx (same, plus receive-queue creation before
the pin lock; also made dead devices[].rx_config/tx_config flags real so
the already-setup guard and the internal unsetup paths work at all),
sensor_setup (four ladders collapsed to one, bounded by
interfaces_configured so never-configured interfaces stay untouched, and
the previously-bare `default:` case now goes through cleanup), encoder_setup
(every gpio_pin_input before any ISR attach; ISR attach results checked;
detach-on-fail before free) and the event/mqtt bindings.

## 8. `vm_hook`: four watchdogs collapsed into one count hook with global shared state

SIGINT flag + wall-clock exec timeout + TWDT feeding + forced yield share one
firing condition and one set of file-static globals
(`lua/modules/sys/lua_rtos_main.c:73-95`). Consequences:

- An interrupt aimed at the REPL can be raised in a background Lua thread —
  hooks are inherited by `lua_newthread` (`lstate.c:288-291`) and
  `g_sigint_received` is cleared by whichever hook fires first.
- The wall-clock timeout counts time inside *blocking C calls*: legitimate
  `tmr.delay(60)` or a long network read trips it (currently masked because
  `CONFIG_LUA_RTOS_LUA_EXECUTION_TIMEOUT=0`).
- The TWDT is fed only while in bytecode, so any slow C path or lock-wait
  panics a healthy system (`CONFIG_ESP_TASK_WDT_TIMEOUT_S=5`, panic enabled);
  Lua-thread tasks at priority 20 starve CPU1 while the REPL task is the only
  one subscribed.
- The hook calls `vTaskDelay(1)` while holding the VM lock (see flaw 1).

Fixed by PLAN.md F08, split into four mechanisms hanging off the brackets
every blocking primitive already runs through
(`LuaSuspendVM`/`LuaResumeVM`, one translation unit): SIGINT is consumed
only by the REPL VM (`L == g_L`), so inherited hooks in background threads
cannot eat it; the exec timeout counts bytecode time into an accumulator
fed at every hook fire and frozen while parked in C, REPL-VM only; the
TWDT subscription is parked (deleted/subscribed) by
`LuaSuspendVM`/`LuaResumeVM` with per-task nesting, so it exists exactly
while bytecode executes — a healthy blocking path can no longer trip the
watchdog and a bytecode spin still can; the forced yield is `taskYIELD()`
per fire with the VM lock released for one tick only every 10th fire (at a
GC-consistent boundary), ending the every-fire `vTaskDelay(1)` while
holding the VM lock.

## 9. The HTTP server substitutes truncation for protocol handling

Fixed 1 024-byte buffer (`HTTP_BUFF_SIZE`), byte-at-a-time
`recv(..., 1, MSG_WAITALL)` on the plain path, `strtok_r` parsing with no
url-decoding, request lines silently truncated into header desync (no 414),
POST bodies read as *lines* keeping only the last (binary/multipart bodies
destroyed), Content-Length capped instead of parsed (`httpsrv.c:1195-1347,
262, 1029-1059`). A dribbling client holding the serial server forever is a
DoS with one socket (`SO_RCVTIMEO=60s` per byte). The write path sends with
`MSG_DONTWAIT` and no caller checks the result while Content-Length was
already declared (`169-171,286-305,669`). `SSL_new` failure `break`s the
accept loop permanently (`1306-1313`). Per-request state lives in a Lua global
(`http_internal_handle`, `402-458`) — the server cannot grow to concurrent
requests without a rewrite.

Fixed by PLAN.md F09: `http/httpsrv.c` now reads through a framing reader —
CRLF-terminated lines with an explicit maximum (overflow answers 414 for the
request line, 431 for a header line, the old code truncated at 1 024 and fed
the garbage onward), count-framed binary-safe POST bodies (Content-Length is
no longer silently capped and bodies are not read as lines), and a
per-connection deadline set at accept that bounds a dribbling or slow-loris
client in seconds. The request line is tokenized explicitly and
percent-decoded (malformed line or escape → 400, no `strtok_r` recovery).
Plain writes retry through `send_all` under the existing SO_SNDTIMEO instead
of one-shot `MSG_DONTWAIT` sends nobody checked under a declared
Content-Length; `SSL_new` failure closes the connection and continues the
accept loop. The per-request handle left the Lua global namespace
(`http_internal_handle`): a single serialized current-request static,
cleared when the page ends, error or not.

## 10. Unbounded Lua execution runs inside library-critical contexts

Lua callbacks run synchronously from foreign library threads while those
threads hold their own locks: the Paho receive thread holds `mqttasync_mutex`
around subscriber Lua code (`MQTTAsync.c:1962-2161`), so one slow handler
freezes the entire MQTT library; LMIC event callbacks run during µs-level RX
windows (`lora_lmic.c:206-217`); the timer daemon blocks in Lua with the timer
registry unguarded; CoAP/WS tasks each run Lua inline. Combined with flaw 1
this forms a provable deadlock cycle (mqtt msgArrived holds `mqtt->mtx` and
waits on the VM lock while a Lua subscribe holds the VM lock and waits on
`mqtt->mtx`, `mqtt.c:433-459` vs `693-697`). The correct pattern exists in
`event.c` (queue + listener resumes in its own task, `event.c:295-327`) but is
not a layer-wide rule.

Fixed by PLAN.md F10 with the rule stated in F10 itself. Already conforming
before it: the Paho message dispatcher (`msgArrived` copies, holds and
enqueues; `mqtt_disp` runs the Lua), the lora rx dispatcher (LMIC `onEvent`
sets event-group bits and defers the rx callback through `lora_rxq`), and
event.c itself. Newly conformed by F10: the timer paths (`callback_hw_func`
on the alarm task and `callback_sw_func` on the FreeRTOS timer daemon now
capture-and-hold under the new `callbacks_mtx` and enqueue to one `tmr_disp`
task), the websocket paths (all six httpd-task/rx-task callbacks enqueue to
one `ws_disp` task, payload copied for messages, `cli_on_open`/`cli_on_close`
no longer run Lua without a VM-lock bracket at all), and the CoAP paths (the
method handler enqueues and waits bounded — 5 s — with an atomic claim
handoff for item ownership, filling the response PDU from the dispatcher's
result; `observe_lua_cb` is fire-and-forget through the same `coap_disp`
task, off the 4 KB observe task).

## 11. Memory limits and failure reporting untethered from real constraints

OOM during Lua stack/CallInfo growth is reported as "stack overflow"
(`ldo.c:423-484`, `lstate.c:74-76`) — three unrelated conditions (real
overflow, PSRAM OOM, OOM-with-emergency-GC-disabled) share one label, so every
fragmented-PSRAM failure is misdiagnosed as deep recursion. The stack-realloc
failure path disables emergency GC (`ldo.c:428-434`), and emergency GC cannot
defragment external heap anyway. `LUAI_MAXCCALLS=200` (`ldo.h:60-64`) assumes a
C-stack cost that is never checked against the real per-task stacks: 40 KB
(REPL task), 10 KB (Lua threads), 2 KB (pthread minimum) — real C-stack
exhaustion is reached before the counter trips on threads and it trips far too
early to matter elsewhere. "Works in REPL, panics in thread" is structural.

**Fixed (F11, PLAN.md):** the rule is now: an allocation failure is a memory
error and never a stack-overflow label; the C-call counter only trips at a
limit derived from the real host-task stack. Three pieces:

1. Error reporting — `luaD_growstack` raises a memory error (`luaM_error`,
   the preregistered "not enough memory") when the value-stack realloc to a
   legitimate size fails, instead of falling through to "stack overflow";
   `luaE_extendCI` does the same for CallInfo OOM. Only real overflow (new
   size crossing MAXSTACK, or the C-call counter trip) keeps the
   "stack overflow"/"C stack overflow" labels. This deliberately reverses the
   earlier PLAN.md workaround that mapped OOM onto "stack overflow" to pass
   coroutine.lua.

2. Tethered C-call limit — each `lua_State` carries `cstack_max` (default
   LUAI_MAXCCALLS, set in `preinit_thread`, inherited by coroutines in
   `lua_newthread` since a coroutine runs on the task that resumes it), read
   everywhere through `getCcallmax(L)` (lstate.c `luaE_checkcstack`,
   `luaE_incCstack`; ldo.c `checkminstack`, `ccall`, `lua_resume`). Public
   `lua_setcstackbytes(L, bytes, bytes_per_level)` sets it: limit =
   min(LUAI_MAXCCALLS, bytes/bytes_per_level), floored at 10. RTOS wiring:
   threads (`thread.start/create`, per-thread `stack` × 1536 B/resume level →
   limit 6 on the 10 KB default), callback Lua threads (`luaS_callback_create`
   × 1536 against CONFIG_LUA_RTOS_LUA_THREAD_STACK_SIZE → 6 — the dispatcher
   tasks all run the full thread stack per the Flaw 10 rule), interpreter
   main state (CONFIG_LUA_RTOS_LUA_STACK_SIZE × 200 B/plain C level → caps at
   200, unchanged). Divisors in `luaconf_custom.h`: a resume level costs
   ~1172 B marginal + ~1.8 KB base + ~1 KB task overhead on Xtensa (measured,
   coroutine.lua sieve); 1536 keeps the derived limit inside the 10 KB stack
   (6 ≈ 7 KB + base). `luaE_checkcstack`'s errerr margin (`max/10*11`) gained
   an absolute floor of 4, because for small limits like 6 the integer
   expression rounds to 0. One counter covers both cost classes, so deep
   plain-C nesting (>6 levels) on a thread now stops cleanly instead of
   running past the stack edge; host builds are untouched (never tethered).
   Residuals: the interpreter keeps the compiled-in 200 (the parser needs the
   depth), so coroutine nests beyond ~32 in the REPL are bounded only by the
   40 KB stack; a separate resume-depth counter is the future fix.
   bluetooth.c's scan_cb builds its own TL and runs it inline on the NimBLE
   stack task — a Flaw 10-class site, out of scope here.

3. Allocator fallback — `luaL_alloc` (lauxlib.c) was SPIRAM-only; a failed
   move into the external pool now falls back to internal 8-bit RAM (new
   block + memcpy + free; an internal block resizes inside its own pool), so
   a fragmented external heap no longer starves allocation while internal RAM
   has room, and the emergency-GC retry gets a second pool to land in. The
   final failure logs (rate-limited, one line per 16) the largest free block
   and free size of each pool — using `esp_rom_printf`, not stdio, because
   the FILE-lock/stdout machinery has already been a crash class here. The
   standing limit stands documented: emergency GC frees but cannot
   defragment the external heap; the fallback mitigates, defragmentation
   still does not exist.

## 12. Mutex discipline is a zoo with an unsound ISR branch

Four locking primitives (pthread recursive mutex, hand-made FreeRTOS recursive
semaphores, the `sys/sys/mutex` wrapper, raw `portMUX`), per-driver choice, no
framework rule. pwm, gpio, encoder and most chip drivers have none.

- The generic wrapper implements ISR-context `mtx_lock` via
  `xSemaphoreTakeFromISR`, which on a taken semaphore silently fails — ISR
  "protection" is a no-op (`sys/sys/mutex.c:44-52`; sensor ISR paths read as
  protected but are not).
- `mtx_init` silently creates nothing for any opts value other than 0/1
  (`mutex.c:14-19`) — a misconfigured mutex protects nothing and no error is
  reported.
- SPI locking is an implicit external protocol only: `spi_ll_select/deselect`
  lock, `spi_transfer`/`spi_bulk_*` do not, `spi_set_speed` does
  (`spi.c:810-841,1073-1197,1066-1068`).
- RMT per-channel mutexes are lazily created with a non-atomic
  check-then-init (`rmt.c:430-432,553-555`).

**Fixed (F12, PLAN.md):** the rule, stated once in `sys/sys/mutex.h`: the
generic mtx wrapper is the project's task-context mutex and nothing else —
task context only, `MTX_DEF`/`MTX_RECURSE` are the only valid opts, and an
ISR branch can never be the fix (`xSemaphoreTakeFromISR` on a held semaphore
silently protects nothing, so `sys/sys/mutex.c`'s old ISR paths were dead,
unsound code — verified no current caller runs it in ISR context).
`mtx_init` with an unknown opts value, and any wrapper call in ISR context,
now panic with a "mutex misuse" message instead of silently protecting
nothing. ISR-safe producers keep using `portENTER_CRITICAL_ISR`
(gpio_debouncing) and ISR→task queues (the Flaw 10/13 machinery). Also: the
four-primitive zoo (pthread, hand-made semaphores, wrapper, portMUX) is a
migration effort, not this flaw's concrete defects — documented, not
converted here.

- SPI `spi_master_op` (the core under every `spi_ll_transfer`/`spi_ll_bulk_*`)
  now takes the (recursive) bus mutex itself, so a single-shot transfer is
  safe on its own while sequence-style callers (`select … ops … deselect`)
  re-take it recursively; the rule is stated at the lock helpers. Audit
  correction: `spi_set_speed` did lock (the public entry locks on behalf of
  the ll callee).
- RMT: all per-channel mutexes are created unconditionally at device-table
  creation; the setup paths' conditional creation and the teardown's
  `mtx_destroy` are both gone, so a channel mutex has no conditional path
  left and lives for the life of the driver. Audit correction: the lazy
  sites ran inside the global RMT mutex and were serialized rather than
  racy; the real defect was the fragile conditional init/destroy pair.

## 13. ISR→task callback machinery is re-invented six times, with unowned argument lifetimes

uart, sensor, timer, encoder, gpio_debouncing, and rmt each hand-roll their own
deferred queue+task machinery, with teardown logic duplicated four times
differently. Specific structural hazards:

- `rmt` runs its TX-done callback *directly in the ISR* and installs
  `callback_args` pointing at stack locals that die when `rmt_tx_rx` returns
  (`rmt.c:117-127,718-725`) — while RX-done events go through the queue. One
  file, two callback policies.
- `encoder_setup`/`sensor_gpio_setup` attach ISRs to heap structs *before*
  finishing validation — a later failure leaves live ISRs whose argument is
  freed (`encoder.c:295-306`, `sensor.c:218-242`).
- The sensor ISR mutates `unit->latch/unit->data` without the instance mutex
  (`sensor.c:140-164`).
- `gpio_get_pulse_time` busy-polls with interrupts disabled up to 10 s
  (`gpio.c:1159-1192`).

**Fixed (F13, PLAN.md):** the rule, stated in `sys/sys/isr_work.h`: every
ISR→task hand-off goes through one shared primitive (`isr_work`), whose queue
owns each fixed-size item (value-copied); a pointer payload must outlive
delivery (producer hold, or the teardown's flush-before-free contract); the
dispatcher task is created lazily and lives for the driver's lifetime (the
Flaw 10 dispatcher policy), so no callback is ever left running on freed
memory — a teardown flushes (exact pending counter, bounded wait) before
freeing anything an item points to.

- uart ({type,data} signals), timer (alarm units), encoder (handle + counts)
  and sensor (payload copy + instance) all use the primitive now; the
  timer/encoder/sensor teardowns' `vTaskDelete` + `vQueueDelete` (which could
  delete the dispatcher mid-callback, then free the struct) are replaced by
  flush-before-free for every unsetup.
- The sensor edge ISR (and the debouncing() task twin) and
  `sensor_update_data` share a per-instance spinlock (`sensor_instance_t.
  slck`) around every `{data, latch}` access — a mutex does not stop an ISR,
  so the task side takes the spinlock too.
- `gpio_debouncing`: the edge ISR's 64-bit `mask`/`mask_ext` writes are
  guarded by the (already existing) spinlock; the debouncing task uses the
  task-variant critical section per channel (callback read + mutation
  inside, callback call outside), and its old in-task
  `portENTER_CRITICAL_ISR` misuse is gone.
- `rmt`: one-file policy — the only TX-done callback is the internal
  hardware-only rx-arming hook (`switch_rx`), whose args are stack-owned by
  the `rmt_tx_rx` frame that waits for the done event and cleared before
  return; user callbacks never run in ISR; the dead `rmt_callback_t
  callback` parameter of `rmt_setup_tx` (every caller passed NULL) is
  removed.
- `gpio_get_pulse_time`: interrupts go off only around the measured pulse
  (edge-to-edge); the wait-for-pulse loops keep interrupts on, so a missing
  echo can no longer freeze the machine for up to the 10 s default.

Audit corrections: `encoder_setup`/`sensor_gpio_setup` already configure pins
and build failure ladders before attaching any ISR (prior passes fixed that
bullet); `rmt_tx_rx`'s stack-local `switch_args` is only dereferenced inside
the frame that waits for the done event, so it dangles nowhere — the real
remaining defects were the divergent teardowns, the unlocked shared fields
and the dead callback parameter.

## 14. Server lifecycle races and unowned handles

- CoAP observe handles are malloc'd with no owner and never freed
  (`coap/coap_net.c:498-520`); the Lua glue leaks one per `observe()` call.
- `telnet_start` destroys the previous callback while detached per-connection
  threads still hold the pointer (`telnetsrv.c:412-415`).
- The websocket `client_fds[]` table is mutated from httpd worker threads with
  no lock and pruned only by CLOSE frames — 8 abrupt disconnects and every
  later client is silently ignored (`websocket/websocket_server.c:26-47`).
- The LoRa gateway teardown deletes tasks blocked in `recvfrom` and queues
  their ISRs still post into (see flaw 5).
- Paho's porting layer half-mutates structures on OOM (guards added without
  unwinding: `Socket.c:188-201,540-556`, `MQTTAsync.c:2108-2116,2414-2430`).

**Fixed (F14, PLAN.md):** the rule: every server handle has exactly one
owner, and teardown JOINS the backing task before freeing anything the task
dereferences; a shared callback pointer is exchanged under a guard mutex and
its structure dies only when every user's refcount hold is released; on OOM,
allocation paths unwind (report the failure, free what was built, transfer no
ownership that was never taken).

- CoAP observe (`coap_net.c`): the handle is owned by its creator; every
  observe-task exit path sets `done`, and `coap_observe_cancel` joins
  (bounded 5 s) before freeing the handle — the per-`observe()` leak is
  closed and no notification reaches freed glue.
- telnet (`telnetsrv.c`): every read of the global callback goes through a
  guard mutex plus a `luaS_callback` hold (dropped after the invocation);
  `telnet_start` swaps out and destroys the old callback outside the mutex —
  the refcount decides the lifetime, not the pointer.
- websocket (`websocket_server.c`): one `portMUX` guards `client_fds[]`
  against httpd worker mutations and owner-task reads; broadcast snapshots
  under the lock and sends outside it; a failed send prunes the dead fd (the
  Lua `server:send` opts in), so abrupt-disconnect slots free up on the next
  send attempt instead of starving new clients. Residual: no passive idle
  probe — an fd dead with no later send attempt lingers until CLOSE or a
  failed send.
- Paho: all four guarded OOM paths now unwind — `addSocket` returns
  SOCKET_ERROR instead of silently leaving the socket unregistered;
  `Socket_putdatas` mallocs before registering and, on failure, registers
  nothing (the old order created a pendingWrite whose retry entry was
  skipped, stalling the socket); the SUBACK success callback is not called
  with a NULL qos list; `processPublication` bails before transferring
  ownership (no NULL payload to the application, partially built message
  freed, topic left for `MQTTPacket_freePublish` instead of leaked).
- The LoRa gateway teardown bullet is Flaw 5 work (see there).

## 15. No timeout policy anywhere: blocking primitives default to "forever"

`portMAX_DELAY` while holding driver mutexes (lora tx/join, stepper),
unbounded DNS/connect on the Lua thread (`net_lookup` up to 4×20 s,
`net.c:318-350`), `net_http` has no connect timeout (`net_http.c:140-143`),
60 s per connection in a serial HTTP server, telnet "inactivity timeout" fed
by `clock()` — process CPU time, not wall time (`telnetsrv.c:183,218-227`).
Each recorded PLAN.md "wait/lock never released" incident is this pattern with
a different name.

**Fixed (F15, PLAN.md):** the rule: no blocking wait on a Lua thread, or
while holding a driver mutex, defaults to forever; each wait class gets a
Kconfig constant, and a timed-out wait reports an error and releases
everything it holds before returning; inactivity detection uses wall time
(gettimeofday), never `clock()` (process CPU time). The knobs live in a
Lua/Tuning timeouts block: NET_LOOKUP_TIMEOUT_MS (15 s), HTTP_CONNECT_
TIMEOUT_MS (10 s), LORA_JOIN/TX_TIMEOUT_S (30 s), STEPPER_MOVE_TIMEOUT_S
(60 s), HTTP_SERVER_SOCKET_TIMEOUT_S (60 s).

- lora: the setup/join/tx event waits take the Kconfig bounds; every timeout
  unlocks `lora_mtx` and returns the new LORA_ERR_TIMED_OUT error.
- stepper: the synchronous move wait is bounded by the motion profile's own
  computed total time (slowest started unit) plus the margin; on timeout the
  stale active bits are cleared and the wait returns. Stepper's audit
  correction: the wait was already outside the mutex (stepper_start unlocks
  before waiting — a prior pass).
- net_lookup: one overall wall-clock budget replaces the fixed retry count;
  net_http: non-blocking connect + bounded select per candidate address.
  Residual: SSL_connect has no timeout mechanism in this port and remains
  blocking.
- telnet autoclose measures wall time; the http server's magic 60 s socket
  timeouts are Kconfig'd, and each request already had a wall-clock deadline
  (REQUEST_TIMEOUT_S, prior pass).

## 16. Sensor property tables are positional — the proven root cause of the wrong-index bug family

Properties have string ids and the framework has `sensor_get_property()`
(`sensor.c:369-381`), but every driver accesses `unit->properties[0..3]`
hardcoded (`bme280.c:2402-2589`, `ML8511.c:88-142`), the id list is maintained
by hand in three places, a fourth index is packed into interface-flag bits
(`sensor.h:123`), and the declared `.type` is never enforced against the union
member used (`ML8511.c:91` integer vs `:131` float, same slot). Reordering or
commenting out one row — exactly the recorded bme280 bug — silently shifts
everything. No compile-time or runtime check ties the index in code to the id
in the table.

**Fixed (F16, PLAN.md):** the rule: a driver property access resolves its
index through `sensor_property_index(sensor, id)` — directly, or once at
setup into a per-instance struct — never through a hand-maintained
positional index; and the framework validates what it can mechanically.

- `sensor_property_index()` resolves a declared id to its index (or -1).
- `sensor_setup` validates every ON_OFF interface's packed
  SENSOR_FLAG_PROPERTY index against an existing declared property row
  before any interface is touched: a reordered or removed row errors with
  SENSOR_ERR_INVALID_PROPERTY_INDEX instead of silently writing the wrong
  slot.
- After every driver get the framework checks the stored value's union type
  tag against the declaration and syslog-logs a loud mismatch, so union-
  member offenders surface at runtime; the Lua-facing set path had always
  converted the incoming value to the declared type
  (lsensor_set_prepare).
- Migrated: ML8511 (per-instance index cache on `unit->args`, freed by a
  new unsetup; the calibration union mixing fixed — declared float, now
  written as float) and bme280 (a bme280_props table resolved at presetup,
  all 16 positional uses replaced). The other ~14 drivers keep their
  positional style for now — the setup-time and runtime checks make the
  recorded bug family loud for them too; they migrate opportunistically.

## 17. `gdisplay_begin/end`: a global uint8_t nesting counter conflated with the display lock

`gdisplay_lock()` = mutex + `begin`, `gdisplay_unlock()` = `end` + unlock —
"inside a batch" and "display owner" are the same variable
(`gdisplay/gdisplay.c:79,581-593,780-802`). ~25 hand-paired begin/end sites
(font, rect, circle, ellipse, triangle, arc, bmp, jpg), no unwind when a Lua
frame is abandoned (the Lua-side QR binding has live unlock-skip error
returns, `lua/modules/hw/gdisplay.c:1206-1237`), `gdisplay_end()` swallows
unmatched calls, and re-init papers over imbalance with `nested = 0`
(`gdisplay.c:236-247`). The counter also caps silent at 256. No teardown
exists: frame buffer and driver buffer are allocated once and never freed
(`gdisplay.c:275-291`, `dgdisplay.c:149-165`), and re-`init` silently ignores
a chipset change — attaching ST7789 to a bus running PCD8544 keeps PCD8544.

**Fixed (F17, PLAN.md):** the rule: a display batch (mutex + begin) is owned
by the task that took it; it closes during unwinding, never leaks; unmatched
begin/end and the nesting counter are loud, not silent; buffers have a
teardown.

- The Lua binding makes `display:lock()` a scope object: the first error
  crossing a locked frame closes a to-be-closed token whose `__close` calls
  `gdisplay_reclaim()` — the abandoned frame can no longer leak a locked
  display. `gdisplay_unlock` refuses non-owners; the QR function's two
  unlock-skipping error returns are a cleanup ladder.
- The nesting counter is uint16_t with a loud bound warning (the old uint8_t
  wrapped silently at 256); unmatched `end()` warns; the re-init `nested = 0`
  band-aid fires loudly.
- Re-init refuses a chipset change (GDISPLAY_ERR_CHIPSET_MISMATCH) instead of
  silently keeping the old controller.
- `display:stop()` frees the frame buffer and the driver buffer (one
  `gdisplay_ll_free_buffer` in the dgdisplay ll layer covers all five
  frame-buffer chipsets) and clears `init`. Residual: the low-level layers
  have no hardware deinit — after a stop, re-init may fail on non-idempotent
  bus attaches (it errors, it does not half-work).

Audit corrections: the Lua module itself contains no raw begin/end sites —
the ~25 hand-paired pairs live inside gdisplay.c's internal functions as
exactly paired calls (set_pixel, clear); the live defects were the QR
unlock-skip, the swallow/cap/paper-over trio, the chipset-change acceptance
and the never-freed buffers.

## 18. The pthread emulation lacks a destroy convention, cancellation, and durable thread identity

- `pthread_cancel` is a stub; stop = raw `vTaskDelete` — if the victim holds
  the VM lock the whole VM freezes forever with no owner-death recovery
  (`_pthread.c:501-515`, `mutex.c:113-143`); suspend has the same hazard.
- Thread ids handed to Lua are raw `struct pthread*` heap pointers, freed and
  recycled at thread exit (`thread.c:614,172`, `_pthread.c:403-415,666-678`) —
  an old saved id will stop/suspend the *wrong, newer* thread. No generation
  counter, no validity check.
- Cleanup handlers run while holding the non-recursive `thread_mtx` (self-
  deadlock trap; safe today only because the single Lua handler touches only
  `lua_mutex`, `_pthread.c:353-401`) and OOM during `cleanup_push` silently
  swallows the handler (registry refs leak, `_pthread.c:333-337`).
- No uniform destroy convention: `pthread_mutex_destroy` crashes on the
  INITIALIZER sentinel and frees locked mutexes (`mutex.c:192-204`) while
  `cond.c` does check — two objects, two hand-rolled lifecycles. Lua-facing
  mutexes have no destroy and no `__gc` — every `thread.createmutex()` leaks.
- TSD is broken by design: destructor never invoked, setspecific leaks,
  unset removes from the wrong list (`pthread/key.c`).
- Thread exit never reaps the Lua thread state: detached threads are
  unjoinable, registry refs keep the dead state alive, and VM restart leaves
  dangling `thread->L` pointers (see flaw 24).

**Fixed (F18, PLAN.md):** the rule, stated once: a thread id is a durable
value from a never-reused counter, never a heap pointer; a dead task's
resources are recovered by whoever kills it (cleanup handlers run before
the struct dies, a VM lock's dead owner's holds are released); handlers run
outside `thread_mtx`; destruction is uniform — destroy refuses what is in
use, treats the uninitialized sentinel as success; TSD entries are replaced
not duplicated, removed by their own index, and reclaimed at thread death.

- Durable identity: `struct pthread` carries an id from a global counter;
  all 18 list-lookup sites use `_pthread_get_by_id` (active then inactive);
  the TCB stores the id. An old id can no longer hit a recycled address's
  newer thread.
- `pthread_cancel` = immediate stop with cleanup (not cancellation-point
  semantics); `_pthread_stop` deletes the victim, recovers the VM lock
  through the weak/strong `_pthread_vm_recovery_hook` seam (implemented in
  `lua_adds.inc`: release `LuaLockOwnedByTask` holds one by one until the
  dead task holds none), runs the victim's handlers outside `thread_mtx`,
  and frees the struct (the old code leaked it and left the VM frozen).
- Cleanup machinery: handlers copied out under `thread_mtx`, run after the
  unlock; the exit path drains the whole list; `cleanup_push` OOM is loud.
- `pthread_mutex_destroy`: sentinel = success (was: crash dereferencing
  0xFFFFFFFF), locked = EBUSY (was: freed under a holder), normal path
  deletes and resets. `thread.createmutex()` gained `destroy` and `__gc`.
- TSD: `setspecific` replaces the same (key, thread) entry (was: appended
  duplicates and `getspecific` returned the stale first value); `unset`
  removes by the walked entry index (was: by the KEY id, wrong list and
  item); `pthread_key_delete` frees the specifics; `_pthread_run_key_
  destructors` at thread exit invokes destructors and reclaims values for
  the first time.

Residuals, documented: the dead victim's Lua thread state is still not reaped
(detached threads unjoinable, registry refs outliving the task — Flaw 24
work); SUSPEND of a VM-lock owner is refused at the Lua layer (it cannot be
safely recovered — a suspended owner will release its own holds when
resumed), and the POSIX-cancellation-point model is not provided.

## 19. Driver families are copy-paste, and the copies have already hurt each other

Three hand-maintained display drivers (st7735 527 lines, st7789 360, ili9341
446) with byte-identical `addr_window` functions — coordinate fixes must be
hand-applied N times (the recorded st7735/st7789 off-by-one fixes). Worse,
`ili9341.c` not only reuses `st7735_addr_window` but *assigns st7735's
file-static chipset variable* — an ILI9341 attached makes st7735's variant
indexing go out of bounds (`ili9341.c:74,209-216`). Eight near-identical CAN
timing blocks, one with a wrong constant (`can.c:389-392`); `net_eth_check_error`
is a copy of `wifi_check_error` down to its "missing wifi error case" text and
its malloc-msg leak (`eth.c:98-108`); `sensor_get` returns the *set*-undefined
code copied from `sensor_set` (`sensor.c:707-710`).

**Fixed (F19, PLAN.md):** the rule, stated once: a function that exists
byte-identical in N places becomes one shared function in the lowest layer
they all already use, and table-shaped repetition becomes one table.

- Displays: the three byte-identical `addr_window` copies (st7735/st7789/
  ili9341, three macro spellings of the same MIPI-DCS values 0x2A/0x2B/
  0x2C/0x2E) are one `gdisplay_ll_addr_window` in the dgdisplay ll layer,
  wired through `caps->addr_window`. Bonus bug fixed during the migration:
  `st7735_init` indexed the variant table before assigning `chipset` (the
  previous value, possibly 0 → `variant[-1]`). The variant indexes are
  bounds-checked at both sites (the audit's out-of-bounds hazard class,
  mechanically impossible now for these two sites).
- CAN: the eight timing case blocks are one rate-to-config table; the wrong
  constant is fixed — `case 250:` configured 250 kbit/s as 25 kbit/s.
- sensor: `sensor_get` has its own SENSOR_ERR_GET_UNDEFINED instead of the
  set path's code.

Audit corrections: `ili9341.c` holds its own file-static `chipset` today, so
the "assigns st7735's file-static" aliasing cannot occur in the current code
(and the shared functions ili9341 reuses do not index st7735's variant
table); the eth "leak" is already handled by the driver_error one-free rule
(heap msgs belong to the error, freed via driver_error_free) and the text
already reads "missing eth error case". The wifi/eth check-error families
stay separate rather than shared: their error domains (ESP_ERR_WIFI_* vs the
eth set) genuinely differ, and a merged switch would be a copy of neither.

## 20. Newlib `--wrap` syscall shimming: process-global, incomplete, and coupled to newlib internals

Only 11 symbols wrapped (`sys/CMakeLists.txt:194-227`), forced in with `-u`
link-order hacks, `lstat/chdir/realpath` via plain globals, `realpath` a stub.
Every `_open_r`/`malloc` in the image — IDF internals, openssl, lwIP — is
silently routed through Lua-RTOS path translation and the GC-on-OOM allocator
(see flaw 2). `link`, `truncate`, `scandir`, `utime`, `seekdir` etc. are
uncovered so new libc entry points bypass mapping silently. The wrap list is
an implementation detail of one newlib revision — the recorded compile
breakage across IDF/newlib versions is this design's recurring cost.

**Fixed in part (F20, PLAN.md):** the rule, stated once: the syscall shims
change behaviour only for Lua-world callers — a foreign task's failed malloc
keeps plain-allocator semantics. And the three concrete defects:

- The GC-on-OOM rescue is scoped: `__garbage_collector` additionally requires
  the calling task to carry a Lua-RTOS TCB thread id, so a foreign
  allocation failure (IDF internals, lwIP, openssl — ids resolve to 0) can
  no longer grab the VM lock and run a full collection under a
  timing-sensitive non-Lua task. Path translation remains applied to every
  `_open_r` in the image: it is side-effect-identical for paths outside the
  mounted space (the resolver passes them through when no mount matches),
  which is what made the global wrap survivable so far.
- `realpath` is real: canonicalization through `mount_normalize_path` (the
  stub strncpy'd its input verbatim).
- The three hand-copied CMake flag groups are one `WRAPPED_SYSCALLS` list
  with a foreach emitting `--wrap`, `-u <sym>`, `-u __wrap_<sym>` per entry
  in one place (the old list had drifted: four symbols lacked their `-u`
  pair, three lacked their `__wrap__` inclusion).

Audit corrections: `lstat` was covered (a stat passthrough) and
`chdir`/`getcwd` exist as plain overrides — the shim layer is less uncovered
than the audit's list. The full redesign — replacing `--wrap` with a real
syscall table layer, independent of newlib's internal naming and of link
order — stays on record as the actual goal; the wrap list's coupling to one
newlib revision remains, now concentrated in the single `WRAPPED_SYSCALLS`
block.

## 21. The global mount mutex sits on every path-based syscall, with flash erases under it

`mount_resolve_to_physical` locks the global recursive mutex on every
open/stat/rename/opendir (`mount.c:330,646,746`), and the same mutex is held
while the backend runs — including LFS format-on-mount, which erases a 12 MB
partition sector by sector (`lfs.c:834-836`) — a minutes-long stall of the
entire VFS, priority-inverting the Lua task and tripping boot watchdogs.
Layering is inverted: the most frequent operation (path lookup) guards a tiny
table through the same lock that guards the slowest.

**Fixed (F21, PLAN.md):** the rule, stated once: the hot-path mutex guards
the mount TABLE only (take, touch, release — microseconds); slow
file-system backends run under a dedicated `backendmtx`, so a partition
erase blocks other mount operations — that is its job — but never a path
lookup. Lock order: backendmtx is acquired without holding mtx and nests
mtx inside; an mtx holder never acquires backendmtx — no deadlock by
construction. `mount()` and `umount()` are three-phase (prepare under mtx →
backend with no mutexes under backendmtx → commit under mtx) with
shared prepare-check helpers re-run after backendmtx is taken and held
through the commit, so mutators never interleave their sequence mid-backend.
Extra fixes during the restructure: the commit's strdup failure undoes the
already-live backend (the pre-existing wart let a mounted filesystem sit
behind an unregistered mount point). Audit corrections: the Lua
`fs.format` path already released the lock before formatting — the recorded
minutes-long hold is mount-on-first-use (LFS formats on mount failure,
inside the backend call). Residual: the hot-path mutex is still one
recursive lock for lookups; a per-mount-table read-copy or finer sharding
is future work, not needed at the observed lookup costs.

## 22. Silent-failure and dead-stub APIs

- Five I2C APIs are `#if 0`-gutted but keep real signatures —
  `i2c_flush/setspeed/start/stop/write_address` all return success doing
  nothing (`i2c.c:259-635`).
- `spi_get_speed` echoes its argument back (`spi.c:701-706`).
- Timer re-setup silently no-ops: `tmr_ll_setup` returns 0 for "already setup",
  so changing callback/period on an existing timer does nothing
  (`timer.c:165-168`).
- `can_setup`'s switch default silently accepts *any* unknown speed as
  25 kbit/s (`can.c:409-413`).
- Both display `addr_window` functions silently return on out-of-window
  coordinates (`st7735.c:401-404`, `st7789.c:206-209`).
- `rmt_unsetup` returns void with all errors swallowed (`rmt.c:785,797`).
- Validation itself is re-derived per function and already wrong in several
  idioms: RMT setup_rx validates the RX pin against the OUTPUT mask and
  setup_tx against INPUT — exactly inverted (`rmt.c:310` vs `447`); PWM
  auto-assign writes `pwm[unit][-1]` and returns success when all channels are
  taken (`pwm.c:228-255`).

**Fixed (F22, PLAN.md):** the rule, stated once: no driver API returns
success while doing nothing — a dead service refuses loudly, a silent no-op
becomes real behaviour, and validation runs in the right direction.

- I2C: the five `#if 0`-gutted transactional APIs (flush/setspeed/start/
  stop/write_address) return I2C_ERR_NOT_SUPPORTED instead of NULL; the one
  live caller (ht16k33) migrated to the working buffer-based `i2c_write`.
  Two live bugs fixed during the migration: ht16k33 attached with device
  address 0 and resolved its default address only after attach (even the
  live path would have transmitted to address 0), and its data writes
  carried a dead transaction handoff.
- SPI: `spi_device_t` records the speed (setup + set_speed) and
  `spi_get_speed` answers from it (the old `spi_ll_get_speed` was
  commented-out dead code).
- Timer: re-attaching a live timer tears it down and re-creates it with the
  new period and callback (the old already-setup path returned success
  doing nothing).
- RMT: `setup_rx`/`setup_tx` pin-capability checks un-inverted (capture =
  input-capable, transmit = output-capable); `unsetup_tx/rx` syslog loudly
  when the backend leaves a channel configured.
- PWM: auto-assign returns "no free PWM channel" instead of writing
  `pwm[unit][-1]` and reporting success.
- Display: the shared `gdisplay_ll_addr_window` clips the rectangle
  (normalising swapped bounds) instead of silently dropping the whole draw.
- Corrections: `can_setup`'s unknown-speed default was fixed as part of F19
  (syslog + explicit fallback to 25 kbit/s).

## 23. Per-call state held in file statics with no owner

- `gdisplay/image/bmp.c:91` `static uint8_t *palette`, freed-not-nulled on two
  error paths — the next 24-bit load **double-frees** the stale pointer. The
  palette is also read out-of-bounds for any BMP with fewer than 256 colours
  (`:273` indexes with a full 8-bit pixel).
- `sound/tone_dac.c:62,97-99`: re-setup frees the old device while the Lua
  `sound_userdata.h` still holds it — use-after-free / double-free by design
  ("two non-owning copies of the same handle, freed by whichever notices
  first").
- `sound/sound.c:69`: `whole_duration` global — attaching a second buzzer
  silently retimes the first.
- `rc-switch/rc-switch.c:67-69`: single global receiver multiplexed by
  argument-value call modes across concurrent detached threads; each async
  listen call spawns another thread overwriting the previous callback ref.

**Fixed (F23, PLAN.md):** the rule, stated once: per-call state lives in
automatic storage owned by the call, or in a device object with one owner;
a file static may only hold state with exactly one writer and one
lifecycle.

- bmp: the palette is a local of the load (freed on every exit path,
  ending the double-free via the freed-not-nulled errors); `ncolours` is
  clamped to 256 and the 8-bit pixel index masked to the palette the file
  actually carries.
- tone: a DAC channel refuses re-setup while its attached sound device
  owns it (`tone_dac_setup` used to free it under the old owner — two
  non-owning copies of one handle); PWM channels refuse through
  `pwm_setup` (F22).
- sound: the music context (whole note duration) is initialised only if
  unset — `sound_music_time_signature_default()` — so a second
  `sound.attach` no longer silently retimes the running one; an explicit
  `timesignature` call still sets it deliberately.
- rc-switch: a guard mutex owns the `receive_callback` exchange; the
  running invocation holds the callback (luaS_callback_hold) and drops it
  after the call, so a teardown destroys nothing under a running callback;
  a second async listen is refused ("already listening, cancel first");
  the blocking listen mode (which intentionally re-purposes the single
  receiver) and `rcswitch_destroy` release the owner state under the
  guard.

## 24. Misc architecturally fragile pieces

- **`portDISABLE_INTERRUPTS` as a pseudo-critical section** for multi-second
  operations (`sensor_unsetup` including I2C teardown/free, encoder
  setup/register, gpio pulse-time) — it does not even cover the second core on
  the ESP32-S3 (`sensor.c:524-589`, `encoder.c:311-403`, `gpio.c:1159-1192`).
- **REPL EOF → hot busy loop**: `linenoise` EOF is indistinguishable from a
  transient read failure, so a broken console yields an unthrottled prompt +
  read loop unsubscribed from the TWDT (`lua_adds.inc:252-253`,
  `lua_rtos_main.c:237-304`, `linenoise.c:434-448`). The prompt builder also
  appends unconditionally past its stack buffer (`lua_adds.inc:93-110`).
- **Restart-on-exit leaks a half-dead system**: the cached global `lua_State`
  (`gL`) is never cleared on `lua_close`, detached Lua threads still run on
  freed states, the TWDT subscription persists, and the EXIT_SUCCESS branch is
  dead code (`main/main.c:69-84`, `sys/freertos/adds.c:126-160`,
  `lua_adds.inc:265-291`).
- **Two competing exception mechanisms in the Lua core**: the active,
  hand-rolled Xtensa windowed-ABI trampoline in `ldo.c:104-208` coexists with
  a stale, dead `#define` override in `luaconf_custom.h:51-58` (wrong arity)
  that no core file includes — "which one is real?" regressions on the next
  toolchain bump.
- **FabGL (vendored)**: allocation failure has no propagation channel — counts
  mutate *before* realloc commits (`Sprite::addBitmap`,
  `displaycontroller.cpp:189-205`), failed `savedBackground` reallocs are
  swallowed (`:578,708`), `StringList::insert` increments before the
  allocation succeeds (`fabutils.cpp:455-481`) — OOM is heap corruption; three
  consecutive fault-sweep commits testify to it.
- **Editor** (`sys/editor/edit.c`): unchecked undo-node/payload mallocs linked
  straight into the undo list (`:513-529`); failed search/replace allocations
  silently abort mid-edit (`:1550,1591`).
- **NMEA**: the native reader task holds a raw pointer into collectible Lua
  userdata with no `__gc` (`lua/modules/hw/nmea.c:86-96,118-124,175-180`),
  close is a 600 ms timing-poll race, and two instances share one module-global
  parser.
- **LoRa single-channel gateway is a stub**: PULL_RESP parsed and logged only,
  downlink path `#if 0`, `tmst` = `time(NULL)` instead of a radio timestamp
  (`gateway.c:586-622,447`) — the upstream packet-forwarder interface is
  presented with half of it silently unimplemented.
- **Paho porting fidelity**: Paho's blocking model is copied but the platform
  cannot satisfy its assumptions; the port adds a Kconfig-minus-3072 stack
  magic (`Thread.c:74-78`), errno-as-return conventions, and synchronous flash
  I/O inside send/receive threads (`MQTTPersistenceDefault.c:166-260`). TLS is
  default-unverified on both HTTP (`net_http.c:145-165`, TLSv1_1, no CA store)
  and MQTT (`mqtt.c:569-572` — silently unauthenticated without a trust store).
- **On-disk/driver format constants with no single source of truth**: partition
  subtype 0x40/0x41 in `vfs.h` vs `partitions.csv` vs Kconfig (the recorded
  SPIFFS→LFS mount failure), LFS block size configurable below the 4 KB flash
  erase granularity with no boot-time validation (`lfs.c:739-745`,
  `main/Kconfig:378-394`), ROMFS's 6-bit name length inside a multiplexed
  flags byte with no spare bits and no version field (`romfs/romfs.h:132-145`).
- **`sdisplay`/`motion` scaffolding without guards**: `sdisplay_write` etc.
  dereference `device->display` with no setup check, and the Lua binding leaves
  failed-setup userdata without its metatable (`sdisplay.c:97-148`);
  `motion_prepare` calls the profile vtable unconditionally with no range
  check (`motion.c:30-69`).
- **HTTP/telnet trust model is implicit**: remote-triggered Lua execution with
  no boundary layer, and per-request state in a Lua global (see flaw 9).

**Partially fixed (F24, PLAN.md):** the carried-out subset, and the
audited residuals that stay on record (each is its own design task):
- Carried out: the stale, dead Lua-5.4-convention LUAI_THROW/LUAI_TRY/
  luai_jmpbuf overrides in luaconf_custom.h (a silent arity trap next to
  the core's hand-rolled Xtensa trampoline); the REPL's outer loop gained
  a 200 ms backoff (doREPL returns only on console EOF/read failure — the
  audit's hot prompt+read spin) and the prompt builder appends are
  bounded; the remaining pseudo-critical sections no longer hold slow
  calls (xTaskCreate in sensor/encoder register_callback moved outside
  the interrupts-off window — the audit's named multi-second offenders
  were already gone via F13/F15); sdisplay drops the device vtable on
  failed setup and its surface functions refuse (new
  SDISPLAY_ERR_NOT_SETUP) instead of dereferencing a half-set-up display;
  motion_prepare/constraint_t guard the profile and the _prepare pointer;
  edit.c's undo node and payloads are checked and unwound on failure.
- On record (documented, not done): the restart-on-exit stale-state set
  (cached `gL`, detached threads on freed states, TWDT subscription);
  FabGL's vendored OOM propagation (counts before commits, swallowed
  savedBackground reallocs, StringList::insert); the NMEA native task's
  raw pointer into a collectible Lua userdata plus its 600 ms close race
  and shared module-global parser; the LoRa single-channel gateway's
  silently unimplemented downlink (`tmst` from `time(NULL)`); the Paho
  port fidelities (stack magic, sync flash I/O in transport threads) and
  the default-unverified TLS on HTTP (TLSv1.1, no CA store) and MQTT;
  the partition subtype / LFS block size / ROMFS format constants with no
  single source of truth or boot-time cross-validation; the
  HTTP/telnet trust model (cross-referenced to flaw 9, whose framing
  parser work already landed).

---

## Common thread

PLAN.md's dozens of one-off fixes are not drift from a good design — they are
the predictable output of a design that places correctness obligations on call
sites instead of in the framework: no lifecycle, no error-ownership contract,
no locking rule, no allocation-failure channel, no ISR/callback-lifetime
primitive, no timeout policy. Each individual fix was local; the categories
keep regenerating at every new driver, binding and server.

## Highest-leverage fixes, in order

1. Single-owner VM task with an event queue (fixes flaws 1, 10 globally).
2. Remove the OOM→GC hook, or lock it and target the failing pool (flaw 2).
3. A teardown/lifecycle contract for drivers and servers, with unwind-safe
   conventions (flaws 5, 7, 14).
4. One error model whose NULL means one thing (flaw 6).
5. Restore LMIC critical sections; route TX errors back with bounded waits
   (flaw 3).
6. One mutex primitive with a stated per-function rule, and remove the ISR
   branch from the generic wrapper (flaw 12).
7. Replace the HTTP parser with a framing state machine over a buffered read
   with per-connection deadlines (flaw 9).
