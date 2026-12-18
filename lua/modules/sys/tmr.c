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
 * Lua RTOS, Lua timer module
 *
 */

#include "sdkconfig.h"

#if CONFIG_LUA_RTOS_LUA_USE_TMR

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/adds.h"
#include "freertos/timers.h"
#include "freertos/queue.h"

#include "esp_attr.h"

#include "lua.h"
#include "lauxlib.h"
#include "modules.h"
#include "error.h"
#include "tmr.h"
#include "mutex.h"

#include <string.h>
#include <unistd.h>
#include <syslog.h>

#include <sys/delay.h>
#include <sys/twdt.h>

#include <drivers/timer.h>
#include <drivers/cpu.h>

typedef lua_callback_t *tmr_callback_t;

static tmr_callback_t callbacks[CPU_LAST_TIMER + 1];

/*
 * The registry mutex: guards callbacks[] and the sw-timer callback capture
 * against the tasks that read them (the timer driver's alarm task and the
 * FreeRTOS timer daemon).
 */
static struct mtx callbacks_mtx;

/*
 * Timer Lua dispatcher (F10): neither the timer driver's alarm task (the
 * single serialization point for all hardware timers) nor the FreeRTOS
 * timer daemon (all xTimer* command processing) may run Lua. Both paths
 * capture-and-hold the callback and enqueue; this dedicated task runs
 * every callback under the VM lock with the full Lua thread stack budget,
 * the same shape as the mqtt message dispatcher.
 */
#define TMR_DISPATCH_QUEUE_LEN 16

typedef struct {
    lua_callback_t *callback; // held for the dispatch
} tmr_disp_item;

static QueueHandle_t tmr_dispq = NULL;
static TaskHandle_t tmr_disp_task = NULL;

/* Standards streams for the callback's thread, set once */
static uint8_t stdio;

static void tmr_dispatcher_set_stdio(void) {
    if (!stdio) {
        __getreent()->_stdin  = _GLOBAL_REENT->_stdin;
        __getreent()->_stdout = _GLOBAL_REENT->_stdout;
        __getreent()->_stderr = _GLOBAL_REENT->_stderr;

        // Work-around newlib is not compiled with HAVE_BLKSIZE flag
        setvbuf(_GLOBAL_REENT->_stdin , NULL, _IONBF, 0);
        setvbuf(_GLOBAL_REENT->_stdout, NULL, _IONBF, 0);
        setvbuf(_GLOBAL_REENT->_stderr, NULL, _IONBF, 0);

        stdio = 1;
    }
}

static void tmr_dispatcher_task(void *pv) {
    tmr_disp_item *item;

    (void)pv;

    for (;;) {
        if (xQueueReceive(tmr_dispq, &item, portMAX_DELAY) != pdTRUE)
            continue;
        if (item == NULL)
            continue;

        tmr_dispatcher_set_stdio();

        // The whole entry — call — under the VM lock
        luaS_callback_lock(item->callback);
        luaS_callback_call(item->callback, 0);
        luaS_callback_unlock(item->callback);

        // The dispatch holds one interest in the callback: the source
        // object (timer userdata) may have been destroyed while queued
        luaS_callback_destroy(item->callback);
        free(item);
    }
}

/*
 * Enqueue the (already held) callback for the dispatcher, creating the
 * dispatcher lazily on the first fire so module load does not create a
 * task that may never be used. The first fire always happens from a task
 * (alarm task or timer daemon), never from an ISR: the hardware timer
 * path runs with deferred = 1. Returns 1 when enqueued (the dispatcher
 * releases the hold), 0 when dropped (the caller releases the hold).
 */
static int tmr_dispatch_capture(lua_callback_t *cb) {
    tmr_disp_item *item;

    if (!cb) {
        return 0;
    }

    if (tmr_disp_task == NULL) {
        if (tmr_dispq == NULL) {
            tmr_dispq = xQueueCreate(TMR_DISPATCH_QUEUE_LEN, sizeof(tmr_disp_item *));
            if (tmr_dispq == NULL) {
                return 0;
            }
        }

        if (xTaskCreatePinnedToCore(
                tmr_dispatcher_task, "tmr_disp",
                CONFIG_LUA_RTOS_LUA_THREAD_STACK_SIZE, NULL,
                CONFIG_LUA_RTOS_LUA_THREAD_PRIORITY, &tmr_disp_task,
                CONFIG_LUA_RTOS_LUA_THREAD_CPU) != pdPASS) {
            tmr_disp_task = NULL;
            // The queue stays: callbacks drop until the dispatcher is
            // created. Same policy as the mqtt dispatcher.
            return 0;
        }
    }

    item = (tmr_disp_item *)malloc(sizeof(tmr_disp_item));
    if (!item) {
        return 0;
    }
    item->callback = cb;

    // Never block the caller: the timer daemon must stay free to process
    // xTimer* commands, and the alarm task must stay free for the next
    // alarm. A full queue drops the callback (message lost).
    if (xQueueSend(tmr_dispq, &item, 0) != pdTRUE) {
        free(item);
        return 0;
    }

    return 1;
}

static void callback_hw_func(void *arg) {
    int unit = (int)arg;
    lua_callback_t *cb;

    // Capture and hold the callback under the registry mutex: the driver's
    // alarm task must not read callbacks[] while Lua mutates it
    mtx_lock(&callbacks_mtx);
    cb = callbacks[unit];
    if (cb) {
        luaS_callback_hold(cb);
    }
    mtx_unlock(&callbacks_mtx);

    if (!cb) {
        return;
    }

    if (!tmr_dispatch_capture(cb)) {
        // The hold is ours now; the dispatcher will never see it
        luaS_callback_destroy(cb);
        syslog(LOG_ERR, "tmr: dispatcher queue full or unavailable, callback dropped");
    }
}

static void callback_sw_func(TimerHandle_t xTimer) {
    tmr_userdata *tmr = (tmr_userdata *)pvTimerGetTimerID(xTimer);
    lua_callback_t *cb;

    (void)xTimer;

    mtx_lock(&callbacks_mtx);
    cb = tmr ? tmr->callback : NULL;
    if (cb) {
        luaS_callback_hold(cb);
    }
    mtx_unlock(&callbacks_mtx);

    if (!cb) {
        return;
    }

    if (!tmr_dispatch_capture(cb)) {
        luaS_callback_destroy(cb);
        syslog(LOG_ERR, "tmr: dispatcher queue full or unavailable, callback dropped");
    }
}

static int ltmr_delay( lua_State* L ) {
    unsigned int period = luaL_checkinteger( L, 1 );

    /* Use usleep (vTaskDelay sliced, TWDT-fed) so the scheduler can run and a
     * task subscribed to the TWDT is fed during delays longer than the
     * watchdog timeout (see idf-replacements/newlib/time.c).
     *
     * The VM lock is released for the whole delay so other Lua tasks
     * interleave (see sys/lua_adds.inc). */
    int vm_holds = LuaSuspendVM(L);
    usleep(period * 1000000UL);
    LuaResumeVM(L, vm_holds);

    return 0;
}

static int ltmr_delay_ms( lua_State* L ) {
    unsigned int period = luaL_checkinteger( L, 1 );

    /* Same rationale as ltmr_delay above. */
    int vm_holds = LuaSuspendVM(L);
    usleep(period * 1000UL);
    LuaResumeVM(L, vm_holds);

    return 0;
}

static int ltmr_delay_us( lua_State* L ) {
    unsigned int period = luaL_checkinteger( L, 1 );

    // Get current counter
    unsigned int start = xthal_get_ccount();

    // Compute how many cycles are needed for the period delay, and discount
    // cycles need by lua vm to invoke this function and cycles needed by lua vm
    // to return function
    int64_t cycles = ((int64_t)(CPU_HZ / 1000000L) * period) - 47;

    // A busy-wait cannot return control to the VM, so the vm_hook feed point
    // never fires while it runs. Feed the task watchdog here every half of
    // the TWDT timeout so a long tmr.delay() cannot trip the watchdog; tasks
    // not subscribed to the TWDT are unaffected (see sys/twdt.h).
    const int64_t wdt_slice_cycles = ((int64_t)(CPU_HZ / 1000000L) * ((int64_t)CONFIG_ESP_TASK_WDT_TIMEOUT_S * 1000000L / 2));

    int64_t elapsed = 0;
    int64_t wdt_elapsed = 0;
    unsigned int now = start;

    // The VM lock is released for the whole busy-wait: cycle precision
    // comes from the ccount deltas, not from holding the scheduler off.
    int vm_holds = LuaSuspendVM(L);
    while (cycles > 0) {
        start = now;
        now = xthal_get_ccount();
        int64_t delta = (now >= start)?(now - start):(now + 0xffffffff - start);
        cycles -= delta;
        elapsed += delta;
        wdt_elapsed += delta;

        if (wdt_elapsed >= wdt_slice_cycles) {
            if (esp_task_wdt_status(NULL) == ESP_OK) {
                esp_task_wdt_reset();
            }
            wdt_elapsed = 0;
        }
        (void)elapsed;
    }
    LuaResumeVM(L, vm_holds);

    return 0;
}

static int ltmr_sleep( lua_State* L ) {
    unsigned int period = luaL_checkinteger( L, 1 );

    /* See ltmr_delay. */
    int vm_holds = LuaSuspendVM(L);
    sleep(period);
    LuaResumeVM(L, vm_holds);

    return 0;
}

static int ltmr_sleep_ms( lua_State* L ) {
    unsigned int period = luaL_checkinteger( L, 1 );

    /* See ltmr_delay. */
    int vm_holds = LuaSuspendVM(L);
    usleep(period * 1000);
    LuaResumeVM(L, vm_holds);

    return 0;
}

static int ltmr_sleep_us( lua_State* L ) {
    unsigned int period = luaL_checkinteger( L, 1 );

    /* See ltmr_delay. */
    int vm_holds = LuaSuspendVM(L);
    usleep(period);
    LuaResumeVM(L, vm_holds);

    return 0;
}

static int ltmr_hw_attach( lua_State* L ) {
    driver_error_t *error;

    int id = luaL_checkinteger(L, 1);
    int32_t micros = (int)luaL_checknumber(L, 2);
    if (micros < 500) {
        return luaL_exception(L, TIMER_ERR_INVALID_PERIOD);
    }

    tmr_userdata *tmr = (tmr_userdata *)lua_newuserdata(L, sizeof(tmr_userdata));
    if (!tmr) {
        return luaL_exception(L, TIMER_ERR_NOT_ENOUGH_MEMORY);
    }

    tmr->type = TmrHW;
    tmr->unit = id;

    // Create the lua callback
    tmr->callback = luaS_callback_create(L, 3);
    if (tmr->callback == NULL) {
        return luaL_exception(L, TIMER_ERR_NOT_ENOUGH_MEMORY);
    }

    mtx_lock(&callbacks_mtx);
    callbacks[id] = tmr->callback;
    mtx_unlock(&callbacks_mtx);

    if ((error = tmr_setup(id, micros, callback_hw_func, 1))) {
        luaS_callback_destroy(tmr->callback);
        mtx_lock(&callbacks_mtx);
        callbacks[id] = NULL;
        mtx_unlock(&callbacks_mtx);
        tmr->callback = NULL;

        return luaL_driver_error(L, error);
    }

    luaL_getmetatable(L, "tmr.timer");
    lua_setmetatable(L, -2);

    return 1;
}

static int ltmr_sw_attach( lua_State* L ) {
    tmr_userdata *tmr = (tmr_userdata *)lua_newuserdata(L, sizeof(tmr_userdata));
    if (!tmr) {
        return luaL_exception(L, TIMER_ERR_NOT_ENOUGH_MEMORY);
    }

    int32_t millis = (int)luaL_checknumber(L, 1);
    if (millis < 1) {
        return luaL_exception(L, TIMER_ERR_INVALID_PERIOD);
    }

    tmr->type = TmrSW;

    // Create the lua callback
    tmr->callback = luaS_callback_create(L, 2);
    if (tmr->callback == NULL) {
        return luaL_exception(L, TIMER_ERR_NOT_ENOUGH_MEMORY);
    }

    tmr->h = xTimerCreate("tmr", millis / portTICK_PERIOD_MS, pdTRUE, (void *)tmr, callback_sw_func);
    if (!tmr->h) {
        return luaL_exception(L, TIMER_ERR_NOT_ENOUGH_MEMORY);
    }

    luaL_getmetatable(L, "tmr.timer");
    lua_setmetatable(L, -2);

    return 1;
}

static int ltmr_attach( lua_State* L ) {
    if ((lua_gettop(L) == 3)) {
        return ltmr_hw_attach(L);
    } else {
        return ltmr_sw_attach(L);
    }
}

static int ltmr_start( lua_State* L ) {
    driver_error_t *error;
    tmr_userdata *tmr = NULL;

    tmr = (tmr_userdata *)luaL_checkudata(L, 1, "tmr.timer");
    luaL_argcheck(L, tmr, 1, "tmr expected");

    if (tmr->type == TmrHW) {
        if ((error = tmr_start(tmr->unit))) {
            return luaL_driver_error(L, error);
        }
    } else if (tmr->type == TmrSW) {
        xTimerStart(tmr->h, 0);
    }

    return 0;
}

static int ltmr_stop( lua_State* L ) {
    driver_error_t *error;
    tmr_userdata *tmr = NULL;

    tmr = (tmr_userdata *)luaL_checkudata(L, 1, "tmr.timer");
    luaL_argcheck(L, tmr, 1, "tmr expected");

    if (tmr->type == TmrHW) {
        if ((error = tmr_stop(tmr->unit))) {
            return luaL_driver_error(L, error);
        }
    } else if (tmr->type == TmrSW) {
        xTimerStop(tmr->h, 0);
    }

    return 0;
}

static int ltmr_detach (lua_State *L) {
    tmr_userdata *tmr = NULL;
    tmr = (tmr_userdata *)luaL_checkudata(L, 1, "tmr.timer");

    if (tmr->type == TmrHW) {
        tmr_ll_unsetup(tmr->unit);

        // The alarm task could be capturing this callback right now: the
        // mutex orders the NULL with the capture. The callback itself is
        // destroyed below — a capture in flight held a reference
        mtx_lock(&callbacks_mtx);
        callbacks[tmr->unit] = NULL;
        mtx_unlock(&callbacks_mtx);
    } else if (tmr->type == TmrSW) {
        xTimerStop(tmr->h, portMAX_DELAY);
        xTimerDelete(tmr->h, portMAX_DELAY);
    }

    // Destroy callback
    if (tmr->callback) {
        luaS_callback_destroy(tmr->callback);
    }

    memset(tmr, 0, sizeof(tmr_userdata));

    return 0;
}

// Destructor
static int ltmr_gc (lua_State *L) {
    ltmr_detach(L);

    return 0;
}

static const LUA_REG_TYPE tmr_timer_map[] = {
    { LSTRKEY( "start"       ),     LFUNCVAL( ltmr_start    ) },
    { LSTRKEY( "stop"        ),     LFUNCVAL( ltmr_stop     ) },
    { LSTRKEY( "detach"      ),     LFUNCVAL( ltmr_detach   ) },
    { LSTRKEY( "__metatable" ),     LROVAL  ( tmr_timer_map ) },
    { LSTRKEY( "__index"     ),     LROVAL  ( tmr_timer_map ) },
    { LSTRKEY( "__gc"        ),     LFUNCVAL( ltmr_gc       ) },
    { LNILKEY, LNILVAL }
};

static const LUA_REG_TYPE tmr_map[] = {
    { LSTRKEY( "attach"      ),     LFUNCVAL( ltmr_attach   ) },
    { LSTRKEY( "delay"       ),     LFUNCVAL( ltmr_delay    ) },
    { LSTRKEY( "delayms"     ),     LFUNCVAL( ltmr_delay_ms ) },
    { LSTRKEY( "delayus"     ),     LFUNCVAL( ltmr_delay_us ) },
    { LSTRKEY( "sleep"       ),     LFUNCVAL( ltmr_sleep    ) },
    { LSTRKEY( "sleepms"     ),     LFUNCVAL( ltmr_sleep_ms ) },
    { LSTRKEY( "sleepus"     ),     LFUNCVAL( ltmr_sleep_us ) },
    TMR_TMR0
    TMR_TMR1
    TMR_TMR2
    TMR_TMR3
    { LNILKEY, LNILVAL }
};

LUALIB_API int luaopen_tmr( lua_State *L ) {
    memset(callbacks, 0, sizeof(callbacks));
    mtx_init(&callbacks_mtx, NULL, NULL, 0);

    luaL_newmetarotable(L,"tmr.timer", (void *)tmr_timer_map);
    return 0;
}

MODULE_REGISTER_ROM(TMR, tmr, tmr_map, luaopen_tmr, 1);

/*

function blink()
    if (led_on) then
        pio.pin.sethigh(pio.GPIO26)
        led_on = false
    else
        pio.pin.setlow(pio.GPIO26)
        led_on = true
    end
end

led_on = false
pio.pin.setdir(pio.OUTPUT, pio.GPIO26)

t0 = tmr.attach(tmr.TMR0, 50000, blink)
t0:start()
t0:stop()

---

function blink()
    if (led_on) then
        pio.pin.sethigh(pio.GPIO26)
        led_on = false
    else
        pio.pin.setlow(pio.GPIO26)
        led_on = true
    end
end

led_on = false
pio.pin.setdir(pio.OUTPUT, pio.GPIO26)

s0 = tmr.attach(50000, blink)
s0:start()
s0:stop()


 */
#endif
