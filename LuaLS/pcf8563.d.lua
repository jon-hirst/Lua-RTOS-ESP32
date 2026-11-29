---@meta
---Lua RTOS - PCF8563 real time clock (RTC) module definition.
---Source: lua/modules/hw/pcf8563.c

---@class pcf8563_rtc
---A PCF8563 RTC instance, returned by [pcf8563.setup](lua://pcf8563.setup).
pcf8563_rtc = {}

---Reads the date and time from the RTC.
---@return integer year # 1900..2099
---@return integer month # 1..12
---@return integer mday # 1..31
---@return integer hour # 0..23
---@return integer minute # 0..59
---@return integer second # 0..59
---@return integer weekday # 0 (Sunday) .. 6 (Saturday)
---@nodiscard
function pcf8563_rtc:getdatetime() end

---Sets the date and time in the RTC.
---@param year integer 1900..2099
---@param month integer 1..12
---@param mday integer 1..31
---@param hour integer 0..23
---@param minute integer 0..59
---@param second integer 0..59
---@param weekday integer 0 (Sunday) .. 6 (Saturday)
function pcf8563_rtc:setdatetime(year, month, mday, hour, minute, second, weekday) end

---Reads the alarm settings.
---A disabled field is returned as nil.
---@return integer|nil hour
---@return integer|nil minute
---@return integer|nil mday
---@return integer|nil weekday
---@nodiscard
function pcf8563_rtc:getalarm() end

---Sets the alarm.
---Pass nil for any field to disable that match condition.
---Pass all nil to disable the alarm entirely.
---Example, fire every day at 07:00: `rtc:setalarm(7, 0, nil, nil)`
---@param hour? integer 0..23
---@param minute? integer 0..59
---@param mday? integer 1..31
---@param weekday? integer 0 (Sunday) .. 6 (Saturday)
function pcf8563_rtc:setalarm(hour, minute, mday, weekday) end

---Returns true if the alarm flag (AF) is currently set.
---@param clear? boolean If true, clear the flag before returning. Default false.
---@return boolean
---@nodiscard
function pcf8563_rtc:alarmactive(clear) end

---Registers the function to call when the alarm interrupt fires, or
---deregisters it by passing nil.  The callback receives no arguments.
---Note: [pcf8563.setup](lua://pcf8563.setup)(true) must have been called for interrupts to work.
---@param callback function|nil
function pcf8563_rtc:onalarm(callback) end

---@class pcf8563
pcf8563 = {}

---Initialises the RTC.
---@param alarm_irq? boolean If true, enable the alarm interrupt on GPIO17. Default false.
---@return pcf8563_rtc
---@nodiscard
function pcf8563.setup(alarm_irq) end
