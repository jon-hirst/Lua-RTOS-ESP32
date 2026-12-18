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

#ifndef _MUTEX_H
#define _MUTEX_H

#include "sdkconfig.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

/*
 * RULE (Lua-RTOS): this wrapper is the project's task-context mutex, and
 * nothing else. Per function:
 *
 *   - mtx_inited: task or setup context, lock != 0 means created.
 *   - mtx_init:   opts is MTX_DEF (binary, blocking, initial-given) or
 *                 MTX_RECURSE (recursive); anything else panics — a mutex
 *                 configured wrong protects nothing, so fail loudly.
 *   - mtx_lock / mtx_trylock / mtx_unlock: task context ONLY. A call from
 *                 ISR context panics: xSemaphoreTakeFromISR on a held
 *                 semaphore silently protects nothing, so an ISR branch
 *                 can never be a real fix.
 *   - mtx_destroy: task context only; deletes the semaphore.
 *
 * Mutexes never serialize ISR access. ISR-safe producers use
 * portENTER_CRITICAL_ISR (as gpio_debouncing does) and hand off through
 * ISR→task queues (the Flaw 10/13 dispatcher machinery); a driver that
 * needs exclusion between a task and its own ISR uses a critical section,
 * not a wrapper mutex.
 */

struct mtx {
    SemaphoreHandle_t lock;
    int opts;
};

#define MTX_DEF 0
#define MTX_RECURSE 1

int mtx_inited(struct mtx *mutex);
void mtx_init(struct mtx *mutex, const char *name, const char *type, int opts);
void mtx_lock(struct mtx *mutex);
int  mtx_trylock(struct    mtx *mutex);
void mtx_unlock(struct mtx *mutex);
void mtx_destroy(struct    mtx *mutex);

#endif    /* _MUTEX_H */
