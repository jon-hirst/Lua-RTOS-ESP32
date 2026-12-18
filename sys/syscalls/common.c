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
 * Lua RTOS, syscalls common functions
 *
 */

#include "freertos/adds.h"
#include "freertos/task.h"

#include "esp_attr.h"

#include "lgc.h"

#include "luaconf_custom.h"

/*
 * Every allocation made while a full GC runs passes through the
 * __wrap__malloc_r/_calloc_r/_realloc_r hooks, so the GC must never be
 * entered from inside itself. Atomic test-and-set keeps concurrent
 * OOMing tasks out as well.
 */
static int gc_in_progress = 0;

/* Bounded wait for the VM mutex (see below): a task that holds a foreign
 * lock the VM owner needs escapes at timeout, and its allocation is simply
 * left failing — the same outcome as any failed rescue attempt. */
#define GC_HOOK_LOCK_WAIT_MS 20

int __garbage_collector() {
    if (xPortInIsrContext()) {
        // We are in an interrupt, and we can't
        // execute the garbage collector
        return -1;
    }

    if (!LuaVMActive()) {
        // No VM running, or inside its shutdown/restart dead zone: there is
        // no live Lua state to collect for. The cached global state may be
        // already freed, so we must not even reach for it.
        return -1;
    }

    // (Lua-RTOS) See the syscall-shim note in notes/design-flaws.md: the
    // rescue is for Lua-world callers only. A foreign task (IDF internals,
    // lwIP, openssl — no Lua-RTOS TCB thread id) that runs out of memory
    // keeps plain-allocator semantics; it must not grab the VM lock and
    // run a full collection under a timing-sensitive non-Lua task.
    if (!uxGetThreadId()) {
        return -1;
    }

    // Never run the GC from inside the GC
    if (__atomic_test_and_set(&gc_in_progress, __ATOMIC_ACQUIRE)) {
        return -1;
    }

    // Get the thread's Lua state
    lua_State *L = pvGetLuaState();
    if (!L) {
        gc_in_progress = 0;
        return -1;
    }

    // Serialise with the VM: raw recursive take with a bounded wait, never
    // touching L->vm_lock_depth (a depth change from the wrong task corrupts
    // the LuaSuspendVM accounting for a state other threads believe they
    // hold). Recursive so it is an immediate take when the OOMing task is
    // the VM owner itself (e.g. an http worker running a page).
    if (!LuaTryLockRaw(GC_HOOK_LOCK_WAIT_MS)) {
        gc_in_progress = 0;
        return -1;
    }

    // The VM may have closed between the LuaVMActive() check above and the
    // take: the shutdown path clears the flag while still holding the
    // mutex, then releases it after the Lua state is gone — so a GC task
    // parked on the take has to re-check here. With the lock held this
    // re-check is race-free.
    if (!LuaVMActive()) {
        LuaUnlockNoState();
        gc_in_progress = 0;
        return -1;
    }

    // Execute the garbage collector 2 times, and wait 1 msec to give the
    // idle task time to free memory. Emergency semantics (lmem.c tryagain's
    // luaC_fullgc(L, 1)).
    luaC_fullgc(L, 1);
    vTaskDelay(1 / portTICK_PERIOD_MS);

    luaC_fullgc(L, 1);
    vTaskDelay(1 / portTICK_PERIOD_MS);

    LuaUnlockNoState();

    __atomic_clear(&gc_in_progress, __ATOMIC_RELEASE);

    return 0;
}
