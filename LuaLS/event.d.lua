---@meta
---Lua RTOS - event module definition.
---Source: lua/modules/sys/event.c

---@class event_ins
---An event instance, returned by [event.create](lua://event.create).
event_ins = {}


---Blocks the calling thread until the event is broadcast.  A broadcast
---unblocks all waiting threads.  Returns false when the event was disabled
---while waiting, true otherwise.
---@return boolean # false when the event is disabled
---@nodiscard
function event_ins:wait() end

---Unregisters the calling thread as a listener of the event, signalling
---any pending broadcast that the thread has terminated.  Call this before
---a thread exits so that `broadcast(true)` or `disable()` can return.
function event_ins:done() end

---Disables the event and unblocks all waiting threads (they observe false
---from wait).  Blocks until all of the waiting threads have finished.
function event_ins:disable() end

---Re-enables the event after a disable.
function event_ins:enable() end

---Returns true while `broadcast(true)` or `disable()` is still waiting for
---some threads to finish their wait.
---@return boolean pending
---@nodiscard
function event_ins:pending() end

---Broadcasts the event, unblocking all waiting threads.  With wait set to
---true, blocks until every waiting thread has been unblocked and finished
---its wait (threads should call [event_ins.done](lua://event_ins.done) when
---they exit).  Returns false when the event is disabled.
---@param wait? boolean Wait for all threads to finish. Default false.
---@return boolean # false when the event is disabled
---@nodiscard
function event_ins:broadcast(wait) end

---@class event
event = {}

---Creates a new event.
---@return event_ins
---@nodiscard
function event.create() end
