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
 * Lua RTOS mutex api implementation over FreeRTOS
 *
 */

#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/adds.h"

#include <stdio.h>

#include "mutex.h"
#include "panic.h"

/*
 * This module is the project's task-context mutex (see the rule block in
 * mutex.h). Everything here runs in task context; any call from an ISR
 * context is invalid use and panics, instead of silently protecting
 * nothing or half-working as the xSemaphoreTakeFromISR branch used to.
 */

/*
 * A misuse (invalid opts, or a wrapper call from ISR context) used to
 * protect nothing and report nothing, so every call site read as safe
 * while it was not. Panic: misuse must fail loudly.
 */
static void mtx_misused(const char *what) {
    if (xPortInIsrContext()) {
        // ISR-safe panic: no stack formatting, the message carries the site.
        panic((char *)what);
    }

    char buf[64];
    snprintf(buf, sizeof(buf), "mutex misuse: %s", what);
    panic(buf);  /* panic does not return */
}

int mtx_inited(struct mtx *mutex) {
    return (mutex->lock != 0);
}

void mtx_init(struct mtx *mutex, const char *name, const char *type, int opts) {
    (void)name;
    (void)type;

    mutex->opts = opts;

    if (mutex->opts == MTX_DEF) {
        mutex->lock = xSemaphoreCreateBinary();
    } else if (mutex->opts == MTX_RECURSE) {
        mutex->lock = xSemaphoreCreateRecursiveMutex();
    } else {
        /* (Lua-RTOS) a mutex created with an unknown opts value protected
         * nothing while every caller read it as working. */
        mtx_misused("mtx_init: invalid opts");
        return;
    }

    if (!mutex->lock) {
        return;  /* out of memory; keep lock == 0 == not inited */
    }

    if (mutex->opts == MTX_DEF) {
        xSemaphoreGive(mutex->lock);
    }
}

void mtx_lock(struct mtx *mutex) {
    if (xPortInIsrContext()) {
        mtx_misused("mtx_lock");
    }

    if (mutex->opts == MTX_DEF) {
        xSemaphoreTake(mutex->lock, portMAX_DELAY);
    } else {
        xSemaphoreTakeRecursive(mutex->lock, portMAX_DELAY);
    }
}

int mtx_trylock(struct mtx *mutex) {
    if (xPortInIsrContext()) {
        mtx_misused("mtx_trylock");
    }

    if (mutex->opts == MTX_DEF) {
        if (xSemaphoreTake(mutex->lock, 0) == pdTRUE) {
            return 1;
        }

        return 0;
    }

    if (xSemaphoreTakeRecursive(mutex->lock, 0) == pdTRUE) {
        return 1;
    }

    return 0;
}

void mtx_unlock(struct mtx *mutex) {
    if (xPortInIsrContext()) {
        mtx_misused("mtx_unlock");
    }

    if (mutex->opts == MTX_DEF) {
        xSemaphoreGive(mutex->lock);
    } else {
        xSemaphoreGiveRecursive(mutex->lock);
    }
}

void mtx_destroy(struct mtx *mutex) {
    if (xPortInIsrContext()) {
        mtx_misused("mtx_destroy");
    }

    if (!mutex->lock) {
        return;
    }

    vSemaphoreDelete(mutex->lock);
    mutex->lock = 0;
}
