---@meta
---Lua RTOS - timer module definition.
---Source: lua/modules/sys/tmr.c

---@class tmr_timer
---A timer instance, returned by [tmr.attach](lua://tmr.attach).
tmr_timer = {}


---Starts the timer.
function tmr_timer:start() end

---Stops the timer.  The callback is no longer invoked until the timer is
---started again.
function tmr_timer:stop() end

---Detaches the timer, destroying its callback and releasing the hardware
---timer or the FreeRTOS software timer.  Also called when the instance is
---garbage collected.
function tmr_timer:detach() end

---@class tmr
---Hardware timer unit constants for the hardware-timer form of
---[tmr.attach](lua://tmr.attach).
---@field TMR0 integer # Timer unit 0
---@field TMR1 integer # Timer unit 1
---@field TMR2 integer # Timer unit 2
---@field TMR3 integer # Timer unit 3
tmr = {}

---Attaches a timer to a callback.  With three arguments a hardware timer
---is used: `attach(tmr.TMR0, period_us, callback)`, period >= 500 us.
---With two arguments a software (FreeRTOS) timer is used:
---`attach(period_ms, callback)`.
---@param arg1 integer|fun() Hardware timer id, e.g. `tmr.TMR0`, for a hardware timer; period in milliseconds for a software timer
---@param arg2 integer|fun() Period in microseconds for a hardware timer (>= 500); callback function for a software timer
---@param callback? fun() Callback function (hardware timer form)
---@return tmr_timer
---@nodiscard
function tmr.attach(arg1, arg2, callback) end

---Delays the calling task for the given number of seconds, yielding to the
---scheduler.
---@param period integer Seconds to delay
function tmr.delay(period) end

---Delays the calling task for the given number of milliseconds, yielding
---to the scheduler.
---@param period integer Milliseconds to delay
function tmr.delayms(period) end

---Delays by busy-waiting for the given number of microseconds.
---@param period integer Microseconds to delay
function tmr.delayus(period) end

---Suspends the calling task for the given number of seconds.
---@param period integer Seconds to sleep
function tmr.sleep(period) end

---Suspends the calling task for the given number of milliseconds.
---@param period integer Milliseconds to sleep
function tmr.sleepms(period) end

---Suspends the calling task for the given number of microseconds.
---@param period integer Microseconds to sleep
function tmr.sleepus(period) end
