---@meta
---Lua RTOS - thread module definition.
---Source: lua/modules/sys/thread.c

---@class thread_mutex
---A mutex, returned by [thread.createmutex](lua://thread.createmutex).
thread_mutex = {}


---Locks the mutex, blocking until it is available.
function thread_mutex:lock() end

---Unlocks the mutex.
function thread_mutex:unlock() end

---Tries to lock the mutex without blocking.
---@return boolean # false when the mutex is held by another thread
---@nodiscard
function thread_mutex:trylock() end

---@class thread
---Mutex type constants for [thread.createmutex](lua://thread.createmutex).
---@field Lock integer # Normal mutex
---@field RecursiveLock integer # Recursive mutex
thread = {}

---Starts a new thread running the given function, and returns its thread id.
---@param fn fun() Function to run in the new thread
---@param stack? integer Stack size in bytes. Default `CONFIG_LUA_RTOS_LUA_THREAD_STACK_SIZE`.
---@param priority? integer Thread priority. Default `CONFIG_LUA_RTOS_LUA_THREAD_PRIORITY`.
---@param affinity? integer CPU affinity, 0 or 1. Default `CONFIG_LUA_RTOS_LUA_THREAD_CPU`.
---@param name? string Thread name. Default "lua_thread".
---@return integer thread_id
---@nodiscard
function thread.start(fn, stack, priority, affinity, name) end

---Creates a new thread in suspended state; use
---[thread.resume](lua://thread.resume) to start it.
---@param fn fun() Function to run in the new thread
---@param stack? integer Stack size in bytes. Default `CONFIG_LUA_RTOS_LUA_THREAD_STACK_SIZE`.
---@param priority? integer Thread priority. Default `CONFIG_LUA_RTOS_LUA_THREAD_PRIORITY`.
---@param affinity? integer CPU affinity, 0 or 1. Default `CONFIG_LUA_RTOS_LUA_THREAD_CPU`.
---@param name? string Thread name. Default "lua_thread".
---@return integer thread_id
---@nodiscard
function thread.create(fn, stack, priority, affinity, name) end

---Returns the id of the calling thread.
---@return integer thread_id
---@nodiscard
function thread.self() end

---Creates a mutex, recursive by default.
---@param type? integer `thread.Lock` or `thread.RecursiveLock`.
---Default `thread.RecursiveLock`.
---@return thread_mutex
---@nodiscard
function thread.createmutex(type) end

---Suspends all threads, or the thread with the given id.
---@param thid? integer Thread id. Default: all threads.
function thread.suspend(thid) end

---Resumes all threads, or the thread with the given id.
---@param thid? integer Thread id. Default: all threads.
function thread.resume(thid) end

---Stops all threads, or the thread with the given id.
---@param thid? integer Thread id. Default: all threads.
function thread.stop(thid) end

---Returns the status of a thread: "running" or "suspended".
---@param thid integer Thread id
---@return string|nil # nil when the thread does not exist
---@nodiscard
function thread.status(thid) end

---Shows the thread list on the console, or returns it as a table when
---`true` is passed.  With monitor set to true, live-refreshes the console
---list every 0.5 s until q is pressed (not compatible with table mode).
---@param table? boolean If true, return the list as a table.
---@param monitor? boolean If true, live-monitor the threads on console.
---@param all? boolean If true, include non-Lua threads.
---@nodiscard
function thread.list(table, monitor, all) end

---Suspends the calling thread for the given number of seconds.
---@param seconds integer Seconds to sleep
function thread.sleep(seconds) end

---Suspends the calling thread for the given number of milliseconds.
---@param milliseconds integer Milliseconds to sleep
function thread.sleepms(milliseconds) end

---Suspends the calling thread for the given number of microseconds.
---@param useconds integer Microseconds to sleep
function thread.sleepus(useconds) end

---Alias of [thread.sleepus](lua://thread.sleepus).
---@param useconds integer Microseconds to sleep
function thread.usleep(useconds) end
