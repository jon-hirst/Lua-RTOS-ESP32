---@meta
---Lua RTOS - RTC (real time clock, fast memory retained during deep sleep) module definition.
---Source: lua/modules/hw/rtc.c

---@class rtc_mem
---RTC memory access, accessed as [rtc.mem](lua://rtc.mem).
rtc_mem = {}

---Pushes a value into RTC memory.  Only nil, numbers, integers and
---booleans are allowed.
---@param value nil|number|integer|boolean
function rtc_mem.push(value) end

---Pops a value from RTC memory.
---@return nil|number|integer|boolean
---@nodiscard
function rtc_mem.pop() end

---Returns the number of used bytes in RTC memory.
---@return integer
---@nodiscard
function rtc_mem.size() end

---Returns the number of free bytes in RTC memory.
---@return integer
---@nodiscard
function rtc_mem.free() end

---@class rtc
---RTC memory access.
---@field mem rtc_mem
rtc = {}
