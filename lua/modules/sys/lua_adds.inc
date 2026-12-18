/*
 * Copyright (C) 2015 - 2020, IBEROXARXA SERVICIOS INTEGRALES, S.L.
 * Copyright (C) 2015 - 2020, Jaume Olivé Petrus (jolive@whitecatboard.org)
 *
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the <organization> nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *     * The WHITECAT logotype cannot be changed, you can remove it, but you
 *       cannot change it in any way. The WHITECAT logotype is:
 *
 *          /\       /\
 *         /  \_____/  \
 *        /_____________\
 *        W H I T E C A T
 *
 *     * Redistributions in binary form must retain all copyright notices printed
 *       to any local or remote output device. This include any reference to
 *       Lua RTOS, whitecatboard.org, Lua, and other copyright notices that may
 *       appear in the future.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Lua RTOS, lua.c additions
 *
 */

#include "pthread.h"
#include "linenoise.h"
#include "shell.h"
#include "cache.h"
#include "luaconf.h"

#include <limits.h>

#include <unistd.h>
#include <sys/status.h>
#include <sys/debug.h>

static int dofile (lua_State *L, const char *name);

extern void luaos_register_io_adds (lua_State *L);
extern void luaos_register_os_adds (lua_State *L);
extern void luaos_open_modules (lua_State *L);

extern int threadInited;

#if CONFIG_LUA_RTOS_LUA_USE_LOCKS && !CONFIG_LUA_RTOS_LUA_USE_JIT_BYTECODE_OPTIMIZER
#include "lstate.h"  /* struct lua_State: vm_lock_depth hold-count accounting */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

/*
 * The project VM lock: one global FreeRTOS recursive mutex.
 *
 *  - Task identity: the kernel keeps the owner and the recursion count;
 *    nested calls from the holding task re-enter, other tasks block.
 *  - Priority inheritance protects the Lua task from a low-priority owner
 *    in a long C region.
 *  - Never call LuaLock/LuaUnlock from ISR context; ISR-origin Lua events
 *    go through their own deferred task.
 *
 * C-core lock points (llimits.h lua_lock/lua_unlock) and common-side
 * remapped call sites route here. L->vm_lock_depth tracks holds per
 * lua_State and is restored by luaD_pcall/lua_resume across error
 * longjmps. */
static SemaphoreHandle_t vm_mutex = NULL;

/* 1 while a VM is open and not in its shutdown dead zone. The malloc-failure
 * GC hook (__garbage_collector) keys on this: in the window between
 * "VM closed" and the next LuaLockInit the cached global state (gL) may
 * already be freed, so the hook must not reach for it. */
static int lua_vm_active = 0;

void LuaLockInit(lua_State *L) {
    (void)L;

    /* Re-entry (VM restart) keeps the existing lock: restart is only safe
     * when no task still holds it (see LuaStopAllThreadsAndClose). */
    if (vm_mutex == NULL)
        vm_mutex = xSemaphoreCreateRecursiveMutex();

    lua_vm_active = 1;
}

void LuaVMInactive(void) {
    lua_vm_active = 0;
}

int LuaVMActive(void) {
    return (vm_mutex != NULL) && lua_vm_active;
}

void LuaLock(lua_State *L) {
    (void)L;
    xSemaphoreTakeRecursive(vm_mutex, portMAX_DELAY);
    L->vm_lock_depth++;
}

void LuaUnlock(lua_State *L) {
    (void)L;
    L->vm_lock_depth--;
    xSemaphoreGiveRecursive(vm_mutex);
}

/*
 * TWDT parking: see sys/twdt.h — the Lua task's subscription to the Task
 * Watchdog Timer exists exactly while bytecode executes. LuaSuspendVM
 * removes it before the task parks in a blocking primitive and
 * LuaResumeVM restores it after, so a legitimate long blocking call can
 * never starve its (not-fed) subscription, while a VM left spinning in
 * bytecode without a feed point still trips the watchdog.
 *
 * Per-task nesting depth table. Every operation runs with the VM lock held
 * by the calling task (LuaSuspendVM acts before releasing its holds,
 * LuaResumeVM after re-acquiring them), so the global VM mutex serializes
 * all table access:
 *
 *   hold:  first suspend for a subscribed task deletes the subscription,
 *          deeper suspends just count; if the table is full the
 *          subscription is left in place (behaviour falls back to today's:
 *          a long park may trip the watchdog)
 *   resume: only re-subscribes when the entry is found, symmetric with hold
 */
#define WDT_PARK_SLOTS 16
typedef struct { TaskHandle_t task; int depth; } wdt_park_t;
static wdt_park_t wdt_parks[WDT_PARK_SLOTS];

static void wdt_park_hold (void) {
    TaskHandle_t t = xTaskGetCurrentTaskHandle();
    int i;

    for (i = 0; i < WDT_PARK_SLOTS; i++) {
        if (wdt_parks[i].task == t) {
            // Deeper nesting: the subscription is already deleted
            wdt_parks[i].depth++;
            return;
        }
    }

    if (esp_task_wdt_status(NULL) != ESP_OK) {
        // This task was never subscribed: never create one here
        return;
    }

    for (i = 0; i < WDT_PARK_SLOTS; i++) {
        if (wdt_parks[i].task == NULL) {
            esp_task_wdt_delete(NULL);
            wdt_parks[i].task = t;
            wdt_parks[i].depth = 1;
            return;
        }
    }

    // Table full: leave the subscription in place (see above)
}

static void wdt_park_resume (void) {
    TaskHandle_t t = xTaskGetCurrentTaskHandle();
    int i;

    for (i = 0; i < WDT_PARK_SLOTS; i++) {
        if (wdt_parks[i].task == t) {
            if (--wdt_parks[i].depth <= 0) {
                wdt_parks[i].task = NULL;
                wdt_parks[i].depth = 0;
                esp_task_wdt_add(NULL);
            }
            return;
        }
    }

    // No recorded park for this task: subscribe nothing here
}

/*
 * Release every VM-lock hold this task owns for the duration of a blocking
 * primitive, and re-acquire them after. Call ONLY at GC-consistent points
 * (inside a C binding, at a call boundary): while parked, other tasks may
 * run Lua and the GC. Never suspend while holding a foreign C lock, and
 * never wait on the VM lock while holding one — tasks that run Lua under a
 * library mutex must copy the payload and dispatch instead.
 *
 * While parked, the calling task's TWDT subscription is removed (wdt_park
 * above) and the execution-timer accumulator is frozen (lua_exec_pause in
 * lua_rtos_main.c): blocked-in-C time is neither watchdog time nor
 * execution-timeout time.
 */
int LuaSuspendVM(lua_State *L) {
    int depth = L->vm_lock_depth;

    lua_exec_pause();
    wdt_park_hold();

    while (L->vm_lock_depth > 0)
        LuaUnlock(L);

    return depth;
}

void LuaResumeVM(lua_State *L, int depth) {
    while (L->vm_lock_depth < depth)
        LuaLock(L);

    wdt_park_resume();
    lua_exec_resume();
}

/* 1 if the global VM lock is currently owned by 'task'. Used by the
 * cooperative thread-stop: a task may be deleted only when it is parked,
 * i.e. not the owner of the VM lock. */
int LuaLockOwnedByTask(void *task) {
    return (vm_mutex != NULL) &&
           (xSemaphoreGetMutexHolder(vm_mutex) == (TaskHandle_t)task);
}

/* Release one hold of the VM lock without a state: only for VM shutdown,
 * where lua_close has already freed the locking task's lua_State. */
void LuaUnlockNoState(void) {
    xSemaphoreGiveRecursive(vm_mutex);
}

/* (Lua-RTOS) Strong version of the pthread layer's weak
 * _pthread_vm_recovery_hook: a task that died while owning the VM lock
 * would freeze the whole machine, so a stop/cancel releases the dead
 * owner's holds until the mutex is no longer held by it. See the
 * pthread-identity note in notes/design-flaws.md. */
void _pthread_vm_recovery_hook(TaskHandle_t task) {
    int released = 0;

    while (LuaLockOwnedByTask(task)) {
        LuaUnlockNoState();
        released++;
    }

    if (released > 0) {
        syslog(LOG_WARNING, "pthread: recovered %d VM-lock hold(s) from a dead task", released);
    }
}

/*
 * Timed raw take of the VM mutex for non-Lua contexts (the
 * malloc-failure GC hook): recursive-safe when the calling task is already
 * the holder (e.g. the http worker running a page), never touches any
 * lua_State's vm_lock_depth, and can never hang its caller — pair the
 * success with a LuaUnlockNoState() release.
 */
int LuaTryLockRaw(int ms) {
    return (vm_mutex != NULL) &&
           (xSemaphoreTakeRecursive(vm_mutex, pdMS_TO_TICKS(ms)) == pdTRUE);
}
#else
#define LuaLockInit(L)
#define LuaLock(L)
#define LuaUnlock(L)
#define LuaSuspendVM(L)   (0)
#define LuaResumeVM(L,d)  ((void)0)
#define LuaVMInactive()   ((void)0)
#endif

/*
 * (Lua-RTOS) See the repl-note in notes/design-flaws.md: the prompt is
 * appended with bounded strncat/strlcat (the old unconditional appends
 * could walk past the caller's buffer for a long cwd or a long _PROMPT).
 */
static void get_prompt (lua_State *L, int firstline, char *path, size_t siz) {
  path[0] = '\0';

  lua_getglobal(L, firstline ? "_PROMPT" : "_PROMPT2");
  char *p = (char *)lua_tostring(L, -1);

  if (p == NULL) {
      if (firstline) {
          if (getcwd(path, siz - (strlen(" ") + strlen(LUA_PROMPT) + 1))) {
              strlcat(path, " ", siz);
              strlcat(path, LUA_PROMPT, siz);
          }
      } else {
          strlcat(path, LUA_PROMPT2, siz);
      }
  } else {
      strlcpy(path, p, siz);
  }
}

static int luaos_pushline (lua_State *L, int firstline) {
  char buffer[LUA_MAXINPUT];
  char prmt[PATH_MAX + 21];

  char *b = buffer;
  size_t l;

  get_prompt(L, firstline, prmt, PATH_MAX + 21);

  int readstatus = lua_readline(L, b, prmt);

  if (readstatus == 0)
    return 0;  /* no input (prompt will be popped by caller) */

  if (status_get(STATUS_LUA_SHELL)) {
	  lua_shell(L, buffer);
  }

  lua_pop(L, 1);  /* remove prompt */
  l = strlen(b);
  if (l > 0 && b[l-1] == '\n')  /* line ends with newline? */
    b[--l] = '\0';  /* remove it */
  if (firstline && b[0] == '=')  /* for compatibility with 5.2, ... */
    lua_pushfstring(L, "return %s", b + 1);  /* change '=' to 'return' */
  else
    lua_pushlstring(L, b, l);

  lua_freeline(L, b);

  return 1;
}

// Execute system.lua and autorun.lua at boot time
static void luaos_boot_scripts(lua_State *L) {
    int  system, autorun;
    FILE *fp;
    int i;

    const char *system_order[2];
    const char *autorun_order[2];

    system_order[0] = "/system.lua";
    system_order[1] = NULL;

#ifdef RUN_LUA_TESTS
    chdir("/tests");
    autorun_order[0] = "/tests/test.lua";
#else
    autorun_order[0] = "/autorun.lua";
#endif

    autorun_order[1] = NULL;

    printf("\n");

    // Ecexute system script
    system = -1;
    for(i = 0; i < sizeof(system_order) / sizeof(*system_order); i++) {
        if (system_order[i]) {
            if ((fp = fopen(system_order[i], "r" ))) {
                fclose(fp);
                system = i;
                break;
            }
        }
    }

    if (system >=0) {
        printf("Executing %s ...\n", system_order[system]);
        dofile(L, system_order[system]);
    }

    // Ecexute autorun script
    autorun = -1;
    for(i = 0; i < sizeof(autorun_order) / sizeof(*autorun_order); i++) {
        if (autorun_order[i]) {
            if ((fp = fopen(autorun_order[i], "r" ))) {
                fclose(fp);
                autorun = i;
                break;
            }
        }
    }

    if (autorun >=0) {
        printf("Executing %s ...\n", autorun_order[autorun]);
        dofile(L, autorun_order[autorun]);
    }

    printf("\n");
}

// LuaOS version of pmain
//
// Changes from original source are:
//
// * LuaOS always starts in interactive mode, removed unnecessary code
// * Run system.lua before executing the interpreter (in same state)
// * Run autorun.lua before executing the interpreter (in same state)
static int luaos_pmain (lua_State *L) {
  status_set(STATUS_LUA_RUNNING, 0x00000000);

  /* Store state, register SIGINT handler, and install the combined yield /
   * interrupt hook.  The hook yields to the FreeRTOS scheduler every
   * LUA_YIELD_COUNT instructions (preventing TWDT starvation of idle tasks),
   * feeds the Lua task's own TWDT subscription, and raises "interrupted!"
   * when Ctrl-C sets g_sigint_received or "execution timeout" when a script
   * runs longer than CONFIG_LUA_RTOS_LUA_EXECUTION_TIMEOUT seconds. */
  g_L = L;
  _pthread_signal(SIGINT, lua_sigint_handler);
  lua_sethook(L, vm_hook, LUA_MASKCOUNT, LUA_YIELD_COUNT);

  /* Register the Lua interpreter task with the Task Watchdog Timer so that
   * a C-level hang (hook stops firing) is caught within the WDT timeout
   * even if the idle task on this CPU is also starved.  Ignore the return
   * value: on restart the task may already be subscribed. */
  esp_task_wdt_add(NULL);

#if LUA_USE_ROTABLE && CONFIG_LUA_RTOS_LUA_USE_ROTABLE_CACHE && !CONFIG_LUA_RTOS_LUA_USE_JIT_BYTECODE_OPTIMIZER
    rotable_cache_init();
#endif

  debug_free_mem_begin(luaL_openlibs);
  luaL_openlibs(L);  /* open standard libraries */
  debug_free_mem_end(luaL_openlibs, NULL);

  luaos_register_io_adds(L);  /* add io.receive, io.send, io.attributes */
  luaos_register_os_adds(L);  /* add os.ls, os.cd, os.df, os.format, etc. */
  luaos_open_modules(L);      /* materialise rotable modules as Lua globals */

  print_version();

  if (!status_get(STATUS_LUA_ABORT_BOOT_SCRIPTS)) {
	  luaos_boot_scripts(L);
  } else {
	  printf("Lua RTOS-boot-scripts-aborted-ESP32\r\n");
  }

  status_set(STATUS_LUA_INTERPRETER, 0x00000000);

  for(;;) {
      doREPL(L);  /* do read-eval-print loop */

      /* (Lua-RTOS) See the repl-note in notes/design-flaws.md: doREPL
       * returns only when the console gave EOF / a read error (the normal
       * path never returns). A broken or closed console used to spin the
       * prompt+read loop at full speed from here; back off so it is a
       * lazy retry, not a hot loop. */
      vTaskDelay(pdMS_TO_TICKS(200));
  }

  lua_pushboolean(L, 1);  /* signal no errors */
  return 1;
}

// LuaOS version of lua_main
//
// Changes from original source are:
//
// * Create a global reference to Lua state for further access outside Lua
// * Call to LuaOS version of pmain
extern void LuaStopAllThreadsAndClose(lua_State *L);  // lua/modules/sys/thread.c

int luaos_main (void) {
  int status, result;

  LuaLockInit(NULL);

  debug_free_mem_begin(luaL_newstate);
  lua_State *L = luaL_newstate();  /* create state */
  debug_free_mem_end(luaL_newstate, NULL);
  if (L == NULL) {
    l_message("lua", "cannot create state: not enough memory");
    return EXIT_FAILURE;
  }

  // (Lua-RTOS) Tether the interpreter's C-call counter to its
  // real task stack (CONFIG_LUA_RTOS_LUA_STACK_SIZE), at the plain
  // nested-C-call cost per level: this is the state that hosts the parser
  // and the REPL. At the default sizes the result caps at the compiled-in
  // 200 (40960 / 200 > 200), so the interpreter's behaviour is unchanged;
  // the call only documents the tether and protects a user who shrinks
  // the interpreter stack in Kconfig.
  lua_setcstackbytes(L, (size_t)CONFIG_LUA_RTOS_LUA_STACK_SIZE,
                     LUA_CSTACK_BYTES_PER_LEVEL);

  //WHITECAT BEGIN
  uxSetLuaState(L);
  //WHITECAT END

  lua_pushcfunction(L, &luaos_pmain);  /* to call 'pmain' in protected mode */
  status = lua_pcall(L, 0, 1, 0);  /* do the call */

  result = lua_toboolean(L, -1);  /* get result */
  report(L, status);

  // VM restart path: stop every Lua thread, then close the VM, both under
  // the VM lock (see LuaStopAllThreadsAndClose). The cached REPL state for
  // the SIGINT path is dropped first so it can never touch the dying VM.
  g_L = NULL;
  // From here until the next LuaLockInit the global Lua state is
  // dying: make the malloc-failure GC hook bail out instead of running
  // luaC_fullgc on a state that may already be freed.
  LuaVMInactive();
  LuaStopAllThreadsAndClose(L);

  return (result && status == LUA_OK) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* --------------------------------------------------------------------------
 * Linker pull for the cjson module registry.
 *
 * The Lua module registry works by collecting every .lua_libs1 fragment in
 * the final link (KEEP in the generated flash sections script) and iterating
 * them from the lua_libs1 anchor at startup (luaos_open_modules). A KEEP
 * cannot rescue an archive member that nothing pulls, and nothing else
 * references luaopen_cjson: the registration entry is data, not a code
 * reference, so lua_cjson.c.o would be skipped entirely and the cjson module
 * would silently vanish from the firmware. Take the address of luaopen_cjson
 * from this (always linked) translation unit to force the pull.
 * -------------------------------------------------------------------------- */
#if CONFIG_LUA_RTOS_LUA_USE_CJSON
extern int luaopen_cjson (lua_State *L);
/* Externally visible (not static): the optimizer would otherwise fold the
 * unused static pointer away, removing the reference that pulls in the
 * member. */
const void *const keep_luaopen_cjson __attribute__((used, unused)) =
    (const void *)luaopen_cjson;
#endif

/* --------------------------------------------------------------------------
 * Linker pull for the luasocket module registry.
 *
 * Same archive-member pull problem as cjson above: MODULE_REGISTER_RAM
 * (SOCKET, __socket, ...) in luasocket.c only contributes data to the
 * collected .lua_libs1 section, and nothing references
 * luaopen_socket_core, so the member would be skipped unless something
 * takes its address from an always-linked translation unit.
 * -------------------------------------------------------------------------- */
#if CONFIG_LUA_RTOS_LUA_USE_SOCKET
extern int luaopen_socket_core (lua_State *L);
const void *const keep_luaopen_socket_core __attribute__((used, unused)) =
    (const void *)luaopen_socket_core;
#endif

/* --------------------------------------------------------------------------
 * Linker pull for the mime module registry.
 *
 * Same archive-member pull problem as cjson/socket above: the
 * MODULE_REGISTER_RAM(MIME, mime, ...) entry in mime.c only contributes
 * data to the collected .lua_libs1 section and nothing references
 * luaopen_mime_core, so the member would be skipped without this reference.
 * -------------------------------------------------------------------------- */
#if CONFIG_LUA_RTOS_LUA_USE_MIME
extern int luaopen_mime_core (lua_State *L);
const void *const keep_luaopen_mime_core __attribute__((used, unused)) =
    (const void *)luaopen_mime_core;
#endif
