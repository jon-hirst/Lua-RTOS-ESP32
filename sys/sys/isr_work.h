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
 * Lua RTOS, one ISR->task dispatch primitive with owned argument lifetimes
 */

#ifndef _ISR_WORK_H
#define _ISR_WORK_H

#include "sdkconfig.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/*
 * RULE (Lua-RTOS): every ISR->task hand-off of driver work goes through one
 * instance of this primitive, one per deferred-work stream.
 *
 *   - The item is a fixed-size value copied into the queue; the queue owns
 *     it. An ISR post copies at most item_size bytes from caller memory.
 *   - A pointer inside the item points to memory that outlives delivery:
 *     either the producer holds it until after the item is consumed, or the
 *     teardown flushes the instance BEFORE freeing anything an item points
 *     to (isr_work_flush). A dispatcher callback never runs after its
 *     referenced memory is freed.
 *   - The dispatcher task is created lazily on the first post and lives for
 *     the driver's lifetime (the dispatcher policy established for the
 *     middleware dispatcher tasks, see notes/design-flaws.md): teardown
 *     flushes and deletes the queue, never hard-kills the task, so no
 *     callback is left running on freed memory.
 *   - An item dropped on a full queue is a policy the producer states
 *     (fire-and-forget producers accept the drop; it increments the
 *     dropped counter and is visible to debugging).
 */

typedef struct isr_work {
    QueueHandle_t queue;
    TaskHandle_t task;
    void (*run)(void *item);  // dispatches one item, in task context
    const char *name;
    volatile int pending;     // items queued or in flight (0 == drained)
    volatile int dropped;     // items dropped on a full queue
    size_t item_size;
} isr_work_t;

/*
 * Create or reuse the instance. Returns 1 when created now, 0 when it was
 * already created, -1 on failure (out of memory).
 */
int isr_work_create(isr_work_t *work, const char *name, void (*run)(void *),
                    size_t item_size, int queue_len, int stack_size,
                    int priority, int core);

/*
 * Post ONE item, from task or ISR context: the item is copied into the
 * instance's queue. Returns 1 when posted, 0 when dropped (queue full).
 */
int isr_work_post(isr_work_t *work, const void *item);

/*
 * Task context: drop every queued (not yet delivered) item and return only
 * when no callback is running. Call it before freeing anything an item
 * points to.
 */
int isr_work_flush(isr_work_t *work);

/*
 * Task context: flush. The dispatcher task and the queue live for the
 * driver's lifetime (no hard kill, consistent with the dispatcher policy
 * established for the middleware dispatcher tasks, see
 * notes/design-flaws.md); after this returns, run() is never called again —
 * after this returns, run() is never called again — the driver just
 * must stop posting. Returns 1 when drained, 0 if the dispatcher
 * appears stuck (the caller must then NOT free item-referenced memory).
 */
int isr_work_destroy(isr_work_t *work);

#endif    /* _ISR_WORK_H */
