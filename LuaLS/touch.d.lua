---@meta
---Lua RTOS - capacitive touch pad module definition.
---Source: lua/modules/hw/touch.c

---@class touch
---Capacitive touch pad module.
touch = {}

---Initialises the touch pad peripheral.  All pads are configured and, by
---default, the hardware filter is enabled.  Must be called before
---[touch.read](lua://touch.read).
function touch.init() end

---Reads all touch pads, returning one raw value per pad.  The returned
---values are for pads 0, 1, ... in order; a pad under finger reads lower
---than an untouched pad.  Call [touch.init](lua://touch.init) first.
---@return integer ...
---@nodiscard
function touch.read() end

---Sets the wake-from-deep-sleep threshold for each touch pad, given in pad
---order.  Also marks the RTC slow memory as needed so the touch
---peripheral stays powered in deep sleep.
---@param ... integer One threshold per touch pad, starting at pad 0
function touch.wakethreshold(...) end
