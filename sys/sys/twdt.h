/*
 * Lua RTOS, task watchdog hold helpers
 *
 * The Lua main task (lua_main) is subscribed to the Task Watchdog Timer for
 * the duration of each REPL docall. Its only feed point is vm_hook, a Lua
 * count hook that fires every 50,000 VM instructions. While that task is
 * blocked in C (driver waits, filesystem, network) the hook cannot fire, so
 * a blocking call that takes longer than the TWDT timeout
 * (CONFIG_ESP_TASK_WDT_TIMEOUT_S) panics the system.
 *
 * Wrap any C-level blocking call that may legitimately exceed the TWDT
 * timeout with twdt_hold()/twdt_resume():
 *
 *     bool subscribed = twdt_hold();
 *     ... blocking call ...
 *     twdt_resume(subscribed);
 *
 * Both helpers only act on the current task if it is actually subscribed to
 * the TWDT (esp_task_wdt_status(ESP_OK)): for tasks that were never
 * subscribed (Lua thread tasks, driver-internal tasks) they are no-ops, so
 * a call from such a task can never create an unfed TWDT subscription.
 *
 * Kconfig: CONFIG_ESP_TASK_WDT
 */

#ifndef _TWDT_H_
#define _TWDT_H_

#include <stdbool.h>
#include "esp_task_wdt.h"

static inline bool twdt_hold(void) {
    bool subscribed = (esp_task_wdt_status(NULL) == ESP_OK);

    if (subscribed) {
        esp_task_wdt_delete(NULL);
    }

    return subscribed;
}

static inline void twdt_resume(bool subscribed) {
    if (subscribed) {
        esp_task_wdt_add(NULL);
    }
}

#endif /* _TWDT_H_ */
