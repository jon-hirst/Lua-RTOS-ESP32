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

#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/adds.h"

#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "isr_work.h"

/*
 * The dispatcher task blocks on the queue and runs each item through the
 * driver's run() in task context. The pending counter counts queued +
 * in-flight items and is what flush() waits on.
 */
static void isr_work_task(void *arg) {
    isr_work_t *work = (isr_work_t *)arg;

    uint8_t *item = (uint8_t *)malloc(work->item_size);
    assert(item != NULL);  /* a dispatcher without a work buffer is useless */

    for (;;) {
        if (xQueueReceive(work->queue, item, portMAX_DELAY) != pdPASS) {
            continue;
        }

        work->run(item);

        __atomic_sub_fetch(&work->pending, 1, __ATOMIC_SEQ_CST);
    }
}

int isr_work_create(isr_work_t *work, const char *name, void (*run)(void *),
                    size_t item_size, int queue_len, int stack_size,
                    int priority, int core) {
    if (work->queue != NULL) {
        return 0;  // already created
    }

    work->run = run;
    work->name = name;
    work->item_size = item_size;
    work->pending = 0;
    work->dropped = 0;

    work->queue = xQueueCreate(queue_len, item_size);
    if (!work->queue) {
        return -1;
    }

    if (xTaskCreatePinnedToCore(isr_work_task, (char *)name, stack_size,
                                (void *)work, priority, &work->task,
                                core) != pdPASS) {
        vQueueDelete(work->queue);
        work->queue = NULL;
        return -1;
    }

    return 1;
}

int isr_work_post(isr_work_t *work, const void *item) {
    BaseType_t queued;

    __atomic_add_fetch(&work->pending, 1, __ATOMIC_SEQ_CST);

    if (xPortInIsrContext()) {
        BaseType_t higher_prio_woken = pdFALSE;
        queued = xQueueSendFromISR(work->queue, item, &higher_prio_woken);
        portEND_SWITCHING_ISR(higher_prio_woken);
    } else {
        queued = xQueueSend(work->queue, item, 0);
    }

    if (queued != pdTRUE) {
        __atomic_sub_fetch(&work->pending, 1, __ATOMIC_SEQ_CST);
        __atomic_add_fetch(&work->dropped, 1, __ATOMIC_SEQ_CST);
        return 0;
    }

    return 1;
}

int isr_work_flush(isr_work_t *work) {
    // Task context: drop every queued (undelivered) item, then wait for the
    // in-flight callback to finish, so afterwards no item the caller is
    // about to free can still be reached. The counters make the in-flight
    // window exact: every post counts one, the dispatcher's completion
    // uncounts one, and each dropped-by-reset item has its count removed.
    uint32_t rounds = 0;
    for (;;) {
        unsigned waiting = (unsigned)uxQueueMessagesWaiting(work->queue);
        if (waiting > 0) {
            xQueueReset(work->queue);
            __atomic_sub_fetch(&work->pending, waiting, __ATOMIC_SEQ_CST);
        }

        if (__atomic_load_n(&work->pending, __ATOMIC_SEQ_CST) <= 0) {
            return 1;
        }

        // Pending items remain only as a callback already handed to run().
        // Wait for the dispatcher's completion decrement.
        vTaskDelay(1);

        rounds++;
        if (rounds > 1000) {
            return 0;  // dispatcher stuck: caller must not free
        }
    }
}

int isr_work_destroy(isr_work_t *work) {
    if (work->queue == NULL) {
        return 0;
    }

    // Policy: the dispatcher task and the its queue live for the driver's
    // lifetime (the dispatcher policy established for the middleware
    // dispatcher tasks, see notes/design-flaws.md): this teardown only drains,
    // so afterwards run() is never called again for a driver that stopped
    // posting. A driver that frees the whole isr_work_t leaves one parked,
    // idle task plus its queue behind (small, bounded, and never again
    // scheduled: the queue handle dies with the freed struct).
    return isr_work_flush(work);
}
