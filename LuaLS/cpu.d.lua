---@meta
---Lua RTOS - CPU module definition.
---Source: lua/modules/hw/cpu.c
---Target: ESP32-S3 (CONFIG_IDF_TARGET_ESP32S3).

---@class cpu_watchdog
---Task watchdog table, accessed as [cpu.watchdog](lua://cpu.watchdog).
cpu_watchdog = {}

---Adds the current task to the task watchdog.
function cpu_watchdog.add() end

---Resets (feeds) the task watchdog for the current task.
function cpu_watchdog.reset() end

---Removes the current task from the task watchdog.
function cpu_watchdog.remove() end

---@class cpu
---Reset reason constants (ESP32-S3 target).
---@field RESET_POWERON integer # Power-on reset
---@field RESET_DEEPSLEEP integer # Wake from deep sleep
---@field RESET_TG0WDT_SYS integer # Timer group 0 watchdog system reset
---@field RESET_TG1WDT_SYS integer # Timer group 1 watchdog system reset
---@field RESET_RTCWDT_SYS integer # RTC watchdog system reset
---@field RESET_RTCWDT_CPU integer # RTC watchdog CPU reset
---@field RESET_RTCWDT_BROWN_OUT integer # RTC watchdog brown-out reset
---@field RESET_RTCWDT_RTC integer # RTC watchdog RTC reset
---@field RESET_SW integer # Software reset of the whole system
---@field RESET_SW_CPU integer # Software reset of the CPU
---@field RESET_TG0WDT_CPU integer # Timer group 0 watchdog CPU reset
---@field RESET_TG1WDT_CPU integer # Timer group 1 watchdog CPU reset
---@field RESET_SUPER_WDT integer # Super watchdog reset
---@field RESET_EFUSE integer # eFuse reset
---Wakeup reason constants.
---@field WAKEUP_NONE integer # No wakeup (undefined)
---@field WAKEUP_EXT0 integer # EXT0 GPIO wakeup
---@field WAKEUP_EXT1 integer # EXT1 GPIO wakeup
---@field WAKEUP_TIMER integer # Timer wakeup
---@field WAKEUP_TOUCHPAD integer # Touchpad wakeup
---@field WAKEUP_ULP integer # ULP wakeup
---Watchpoint trigger constants.
---@field WATCHPOINT_LOAD integer # Break on load
---@field WATCHPOINT_STORE integer # Break on store
---@field WATCHPOINT_ACCESS integer # Break on load or store
---CPU speed constants (MHz).
---@field SPEED_DEFAULT integer # Default CPU speed (240 on this build)
---@field SPEED_FAST integer # 240 MHz
---@field SPEED_MEDIUM integer # 160 MHz
---@field SPEED_SLOW integer # 80 MHz

---Task watchdog table.
---@field watchdog cpu_watchdog
cpu = {}

---Returns the CPU model and revision, e.g. "ESP32-S3 rev A1".
---@return string
---@nodiscard
function cpu.model() end

---Returns the board information.
---@return string type # Board type (CONFIG_LUA_RTOS_BOARD_TYPE)
---@return string subtype # Board subtype (CONFIG_LUA_RTOS_BOARD_SUBTYPE)
---@return string # Always ""
---@nodiscard
function cpu.board() end

---Puts the CPU in light sleep for the given number of seconds.
---@param seconds integer Number of seconds to sleep
function cpu.sleep(seconds) end

---Returns the reason of the last reset, one of the `cpu.RESET_*` constants.
---@return integer
---@nodiscard
function cpu.resetreason() end

---Returns the reason of the last wakeup, one of the `cpu.WAKEUP_*` constants.
---@return integer
---@nodiscard
function cpu.wakeupreason() end

---Configures the wakeup source.
---Called with `type = cpu.WAKEUP_EXT0`: wakes on GPIO `gpio` reaching `level`.
---Called with `type = cpu.WAKEUP_EXT1`: wakes on the GPIOs in `mask`,
---with `wakeup_mode` 0 (all low) or 1 (any high).
---Called with `type = cpu.WAKEUP_TIMER`: wakes after `time_in_us` microseconds.
---Called with `type = cpu.WAKEUP_TOUCHPAD`: wakes on touch (FSM trigger mode).
---Called with `type = cpu.WAKEUP_ULP`: wakes from the ULP.
---@param type integer Wakeup source, one of the `cpu.WAKEUP_*` constants
---@param arg? integer Depends on type: GPIO number / GPIO mask / time in us
---@param arg2? integer Depends on type: level for EXT0 / wakeup mode for EXT1
function cpu.wakeupon(type, arg, arg2) end

---Puts the CPU in deep sleep.
function cpu.deepsleep() end

---When the wakeup reason is `cpu.WAKEUP_EXT1`, returns the lowest GPIO number
---in the EXT1 wakeup mask, or nothing if there is no wakeup GPIO.
---@return integer|nil pin
---@nodiscard
function cpu.wakeupext1pin() end

---Returns the EXT1 wakeup status bitmask.
---@return integer mask
---@nodiscard
function cpu.wakeupext1mask() end

---Sets a hardware watchpoint.
---@param addr integer Address to watch
---@param size? integer Watchpoint size in bytes, 1, 2, 4, 8, 16, 32 or 64. Default 4.
---@param flags? integer When to break, one of the `cpu.WATCHPOINT_*` constants. Default `cpu.WATCHPOINT_ACCESS`.
function cpu.watchpoint(addr, size, flags) end

---Returns the CPU die temperature in degrees Celsius. Only supported on the
---original ESP32; on other targets always returns 0.0.
---@return number degC
---@nodiscard
function cpu.temperature() end

---Get (no arg) or set (with arg) the CPU speed in MHz.
---Valid speeds are 80, 160 and 240. Returns the current speed in MHz.
---@param speed? integer 80 | 160 | 240
---@param dynamic? boolean If true, and power management is enabled, the minimum frequency is the XTAL frequency (light sleep enabled)
---@return integer mhz
---@nodiscard
function cpu.speed(speed, dynamic) end

---Not implemented, returns nothing.
---@param print_? boolean
function cpu.backtrace(print_) end
