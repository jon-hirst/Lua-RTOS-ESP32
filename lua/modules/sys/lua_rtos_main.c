/*
 * lua_rtos_main.c — Lua RTOS main entry point, lock functions, and REPL.
 *
 * In Lua 5.3 (patched), these were compiled as part of lua.c via the
 * luaconf_custom.h hook mechanism (#ifdef lua_c ... #include "lua_adds.inc").
 * In Lua 5.5 (stock), that hook is gone, so we compile lua_adds.inc here as
 * a standalone translation unit, providing the static helpers it needs.
 */

#include "sdkconfig.h"
#include "luartos.h"
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
#include "modules.h"
#include "luaconf_custom.h"   /* LUA_MAXINPUT, lua_readline, lua_freeline, etc. */
#include "linenoise.h"
#include "shell.h"
#include "cache.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <signal.h>
#include <sys/status.h>
#include <sys/debug.h>
#include <syslog.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_task_wdt.h"

/* _pthread_signal registers a signal handler for the calling thread */
extern sig_t _pthread_signal(int s, sig_t h);

/* Lua state used by the REPL — stored so the SIGINT handler can reach it */
static lua_State *g_L = NULL;

/* Set to 1 by the SIGINT handler; cleared by vm_hook when it raises the error */
static volatile sig_atomic_t g_sigint_received = 0;

/* Execution timeout — bytecode time only.
 *
 * The vm_hook fires every LUA_YIELD_COUNT VM instructions and adds the time
 * the VM spent in bytecode since the previous fire (or since the last
 * un-pause) to a per-command accumulator. lua_exec_pause()/lua_exec_resume()
 * freeze the accumulator while the task is parked in a blocking primitive —
 * they are called from LuaSuspendVM/LuaResumeVM (see lua_adds.inc), which
 * every blocking primitive already brackets, so a legitimate tmr.delay(60)
 * or a long network read no longer counts toward the timeout.
 *
 * Reset before each docall/dofile so the timeout is per-command, REPL VM
 * only (L == g_L): a long-running background thread does not count toward
 * the REPL's timeout. */
static int64_t g_exec_elapsed_us = 0;   /* bytecode time of this command */
static int64_t g_exec_last_us = 0;      /* timer tick at the last un-paused point */
static int g_exec_pause_depth = 0;      /* LuaSuspendVM nesting, 0 = running */

/* Runtime execution timeout in seconds.  0 = disabled.
 * Initialised from Kconfig; may be changed at runtime via os.timeout(). */
int g_exec_timeout_s = CONFIG_LUA_RTOS_LUA_EXECUTION_TIMEOUT;

static void lua_reset_exec_timer (void) {
    g_exec_elapsed_us = 0;
    g_exec_last_us = esp_timer_get_time();
    g_exec_pause_depth = 0;
}

/* Freeze the accumulator (called from LuaSuspendVM, with VM nesting) */
static void __attribute__((unused)) lua_exec_pause (void) {
    if (g_exec_pause_depth == 0) {
        g_exec_elapsed_us += esp_timer_get_time() - g_exec_last_us;
    }
    g_exec_pause_depth++;
}

/* Unfreeze the accumulator (called from LuaResumeVM, unwinding the nesting) */
static void __attribute__((unused)) lua_exec_resume (void) {
    if (g_exec_pause_depth > 0) {
        g_exec_pause_depth--;
        if (g_exec_pause_depth == 0) {
            g_exec_last_us = esp_timer_get_time();
        }
    }
}

/*
 * vm_hook — installed as a Lua count hook (fires every LUA_YIELD_COUNT
 * VM instructions).  It serves three purposes:
 *
 *   1. SIGINT / Ctrl-C: raises "interrupted!" — only when it fires on the
 *      REPL state (L == g_L), so an inherited hook in a background Lua
 *      thread cannot consume the signal (SIGINT is not aimed at it).
 *   2. TWDT: feeds the calling task's subscription while it is subscribed —
 *      LuaSuspendVM/LuaResumeVM remove and restore the subscription around
 *      every blocking primitive, so the subscription exists exactly while
 *      bytecode executes and a hooked task can never be fed (or starve) in C.
 *   3. Execution timeout: adds the bytecode time since the previous fire to
 *      the accumulator (frozen while parked in C by LuaSuspendVM) and raises
 *      "execution timeout" when it exceeds g_exec_timeout_s seconds.
 *
 * Overhead: at LUA_YIELD_COUNT = 50000 instructions the hook fires roughly
 * every 25–100 ms (depending on instruction mix).
 */
#define LUA_YIELD_COUNT  50000

/* Release the VM lock for one tick every this many hook fires */
#define LUA_IDLE_RELEASE_EVERY  10

static uint32_t g_hook_fires = 0;

static void vm_hook (lua_State *L, lua_Debug *ar) {
    (void)ar;
    /* 1. SIGINT / Ctrl-C: only the VM the interrupt is aimed at consumes it.
     *
     * The hook is inherited by every lua_newthread (lstate.c), so the first
     * background Lua thread to fire would eat the flag and silently cancel
     * the REPL's interrupt. The flag is raised for the REPL state and must
     * survive until a hook of that state fires — even if the REPL task is
     * parked in a blocking C call at Ctrl-C time. */
    if (g_sigint_received && (L == g_L)) {
        g_sigint_received = 0;
        luaL_error(L, "interrupted!");
    }

    /* 2. Execution timeout: bytecode time of the REPL command only. The
     *    accumulator is frozen while the task is parked in a blocking
     *    primitive (lua_exec_pause/LuaSuspendVM), so the gap to the
     *    previous fire cannot count C time; a background Lua thread — its
     *    hook fires with L != g_L — never counts toward this timeout. */
    if (L == g_L) {
        if (g_exec_pause_depth == 0) {
            int64_t now_us = esp_timer_get_time();
            g_exec_elapsed_us += now_us - g_exec_last_us;
            g_exec_last_us = now_us;
        }

        if ((g_exec_timeout_s > 0) &&
            ((g_exec_elapsed_us / 1000000LL) >= (int64_t)g_exec_timeout_s)) {
            luaL_error(L, "execution timeout");
        }
    }

    /* 3. TWDT: feed only while this task actually holds a subscription.
     *    LuaSuspendVM/LuaResumeVM remove and restore the subscription
     *    around every blocking primitive, so the subscription — and its
     *    feed point — exist exactly while bytecode executes; esp_task_wdt_
     *    reset() fails benignly for tasks that were never subscribed. */
    if (esp_task_wdt_status(NULL) == ESP_OK) {
        esp_task_wdt_reset();
    }

    /* 4. Forced yield, split from the 1-tick delay.
     *
     * taskYIELD() at every fire gives an equal-priority task a slot and
     * blocks nothing. Every LUA_IDLE_RELEASE_EVERY fires, the VM lock is
     * released for one tick so idle tasks (and their TWDT subscriptions)
     * and lower-priority tasks run: a release interval an order of
     * magnitude inside the 5 s TWDT window, at a count-hook boundary — a
     * GC-consistent point. The old code held the VM lock across a full
     * vTaskDelay(1) at EVERY fire. */
    g_hook_fires++;
    if ((g_hook_fires % LUA_IDLE_RELEASE_EVERY) == 0) {
#if CONFIG_LUA_RTOS_LUA_USE_LOCKS && !CONFIG_LUA_RTOS_LUA_USE_JIT_BYTECODE_OPTIMIZER
        int vm_holds = LuaSuspendVM(L);
        vTaskDelay(1);
        LuaResumeVM(L, vm_holds);
#else
        /* No VM lock in this build: nothing to release, just delay */
        vTaskDelay(1);
#endif
    } else {
        taskYIELD();
    }
}

/* Signal handler: set the flag; vm_hook will raise the error on next fire */
static void lua_sigint_handler (int sig) {
    (void)sig;
    g_sigint_received = 1;
}

/* --------------------------------------------------------------------------
 * Static helpers expected by lua_adds.inc (were static in lua.c)
 * -------------------------------------------------------------------------- */

static const char *progname = "lua";

static void l_message (const char *pname, const char *msg) {
    if (pname) lua_writestringerror("%s: ", pname);
    lua_writestringerror("%s\n", msg);
}

static int report (lua_State *L, int status) {
    if (status != LUA_OK) {
        const char *msg = lua_tostring(L, -1);
        if (msg == NULL) msg = "(error message not a string)";
        l_message(progname, msg);
        lua_pop(L, 1);
    }
    return status;
}

static void print_version (void) {
    lua_writestring(LUA_COPYRIGHT, strlen(LUA_COPYRIGHT));
    lua_writeline();
}

static int msghandler (lua_State *L) {
    const char *msg = lua_tostring(L, 1);
    if (msg == NULL) {
        if (luaL_callmeta(L, 1, "__tostring") &&
            lua_type(L, -1) == LUA_TSTRING)
            return 1;
        msg = lua_pushfstring(L, "(error object is a %s value)",
                              luaL_typename(L, 1));
    }
    luaL_traceback(L, L, msg, 1);
    return 1;
}

static int docall (lua_State *L, int narg, int nres) {
    int base = lua_gettop(L) - narg;
    lua_pushcfunction(L, msghandler);
    lua_insert(L, base);
    int status = lua_pcall(L, narg, nres, base);
    lua_remove(L, base);
    return status;
}

static int dochunk (lua_State *L, int status) {
    if (status == LUA_OK) status = docall(L, 0, 0);
    return report(L, status);
}

/* Forward-declared static in lua_adds.inc line 58 — defined here */
static int dofile (lua_State *L, const char *name) {
    lua_reset_exec_timer();
    return dochunk(L, luaL_loadfile(L, name));
}

/* --------------------------------------------------------------------------
 * doREPL — forward declaration so luaos_pmain (inside lua_adds.inc) can
 * call it.  When LUA_USE_ROTABLE is set, luaconf_custom.h declares it as
 * non-static: void doREPL(lua_State *L).
 * -------------------------------------------------------------------------- */
void doREPL (lua_State *L);

/* --------------------------------------------------------------------------
 * Pull in Lua-RTOS additions: LuaLock/Unlock, luaos_main, luaos_pmain, …
 * -------------------------------------------------------------------------- */
#include "lua_adds.inc"

/* --------------------------------------------------------------------------
 * luaos_open_modules — iterate the .lua_libs1 linker section, call each
 * luaopen_xxx() to register metatables, then materialise the corresponding
 * rotable as a regular Lua table and install it as a global.
 *
 * The stock Lua 5.5 VM has no rotable integration, so without this step
 * every Lua RTOS module global (thread, tmr, uart, …) would be nil.
 * -------------------------------------------------------------------------- */
void luaos_open_modules (lua_State *L) {
    /* lua_libs1 is the start of the .lua_libs1 linker section; it is a
     * null-name-terminated array of luaL_Reg_adv structs. */
    extern luaL_Reg_adv lua_libs1[];
    luaL_Reg_adv *lib;

    for (lib = lua_libs1; lib->name != NULL; lib++) {
        /* Call luaopen_xxx to register metatables and other setup.
         * Use pcall so one bad module doesn't kill startup. */
        lua_pushcfunction(L, lib->func);
        if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
            lua_writestringerror("luaos_open_modules: open failed: %s\n",
                                 lua_tostring(L, -1));
            lua_pop(L, 1);
        }

        /* Register the opener in package.preload so the stock require()
         * can load the module. RAM-registered modules (cjson, socket, ...)
         * contribute no lua_rotable[] entry, so their luaopen_ result was
         * discarded above and require() failed with "module 'X' not
         * found". ROM-registered modules additionally get the materialised
         * global below. */
        lua_getglobal(L, LUA_LOADLIBNAME);
        if (lua_istable(L, -1)) {
            lua_getfield(L, -1, "preload");
            if (lua_istable(L, -1)) {
                lua_pushcfunction(L, lib->func);
                lua_setfield(L, -2, lib->name);
            }
            lua_pop(L, 1);      /* preload table */
        }
        lua_pop(L, 1);          /* package table */

        /* Find the matching rotable in lua_rotable[] and push it as a
         * regular Lua table so it is accessible as _G[lib->name]. */
        const TValue *tv = luaR_findglobal(lib->name);
        if (tv != NULL && ttisrotable(tv)) {
            luaR_push_as_table(L, (const luaR_entry *)rvalue(tv));
            lua_setglobal(L, lib->name);
        }
    }
}

/* --------------------------------------------------------------------------
 * doREPL — defined after lua_adds.inc so we can call luaos_pushline()
 * which is a static function defined in that include.
 * -------------------------------------------------------------------------- */

/* Returns 1 if the syntax error in status indicates an incomplete chunk */
static int repl_incomplete (lua_State *L, int status) {
    if (status == LUA_ERRSYNTAX) {
        size_t lmsg;
        const char *msg = lua_tolstring(L, -1, &lmsg);
        if (lmsg >= 5 && strcmp(msg + lmsg - 5, "<eof>") == 0) {
            lua_pop(L, 1);
            return 1;
        }
    }
    return 0;
}

void doREPL (lua_State *L) {
    int status;

    while (1) {
        /* Unsubscribe from TWDT while blocking for user input — the task is
         * intentionally idle here, not hung.  Resubscribe before executing. */
        esp_task_wdt_delete(NULL);
        if (!luaos_pushline(L, 1)) break;
        esp_task_wdt_add(NULL);
        /* Stack: [line] at index 1.
         *
         * First try "return <line>;" so bare expressions are evaluated and
         * their results printed (standard Lua REPL behaviour). */
        const char *line = lua_tostring(L, 1);
        lua_pushfstring(L, "return %s;", line);         /* Stack: [line, retline] */
        status = luaL_loadbuffer(L, lua_tostring(L, 2),
                                  lua_rawlen(L, 2), "=stdin");
        if (status == LUA_OK) {
            lua_remove(L, 2);                           /* Stack: [line, chunk] */
        } else {
            lua_pop(L, 2);                              /* pop error + retline */
            /* Stack: [line] — try as a statement, with multiline support. */
            size_t len;
            line = lua_tolstring(L, 1, &len);
            status = luaL_loadbuffer(L, line, len, "=stdin");

            while (repl_incomplete(L, status)) {
                /* Unsubscribe from TWDT while waiting for more input at the
                 * secondary prompt — the task is intentionally idle here. */
                esp_task_wdt_delete(NULL);
                if (!luaos_pushline(L, 0)) {
                    esp_task_wdt_add(NULL);
                    break;
                }
                esp_task_wdt_add(NULL);

                lua_pushliteral(L, "\n");
                lua_insert(L, -2);
                lua_concat(L, 3);                       /* join prev+"\n"+new */
                line = lua_tolstring(L, 1, &len);
                status = luaL_loadbuffer(L, line, len, "=stdin");
            }
        }

        lua_remove(L, 1);   /* remove line string; chunk (or error) at top */

        if (status == LUA_OK) {
            lua_reset_exec_timer();
            status = docall(L, 0, LUA_MULTRET);
        }

        if (status == LUA_OK && lua_gettop(L) > 0) {
            luaL_checkstack(L, LUA_MINSTACK, "too many results to print");
            lua_getglobal(L, "print");
            lua_insert(L, 1);
            if (lua_pcall(L, lua_gettop(L) - 1, 0, 0) != LUA_OK)
                lua_writestringerror("error calling 'print': %s\n",
                                     lua_tostring(L, -1));
        } else if (status != LUA_OK) {
            report(L, status);
        }

        lua_settop(L, 0);
    }

    lua_settop(L, 0);
    lua_writeline();
}
