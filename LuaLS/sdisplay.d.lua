---@meta
---Lua RTOS - 7-segment display module definition.
---Source: lua/modules/hw/sdisplay.c

---@class sdisplay_ins
---A segment display instance, returned by [sdisplay.attach](lua://sdisplay.attach).
sdisplay_ins = {}

---Writes a value or text on the display.
---@param value string Value to display, e.g. a number as string
function sdisplay_ins:write(value) end

---Clears the display.
function sdisplay_ins:clear() end

---Sets the display brightness.
---@param brightness integer Brightness level (chipset dependent)
function sdisplay_ins:setbrightness(brightness) end

---Alias of [sdisplay_ins.setbrightness](lua://sdisplay_ins.setbrightness).
---@param brightness integer Brightness level (chipset dependent)
function sdisplay_ins:setBrightness(brightness) end

---@class sdisplay
---Display chipset constants.
---@field TM1637 integer # TM1637 chipset (two-wire: CLK / DIO)
---@field HT16K3 integer # HT16K3 chipset (I2C)
sdisplay = {}

---Attaches a segment display.
---For TM1637 (chipset type SDisplayTwoWire): `attach(sdisplay.TM1637, clk, dio [, digits])`,
---digits default 4.
---For HT16K3 (chipset type SDisplayI2C): `attach(sdisplay.HT16K3 [, digits [, addr]])`,
---digits default 6, addr default 0.
---@param chipset integer Display chipset, one of the `sdisplay.*` constants
---@param arg1? integer TM1637: CLK GPIO.  HT16K3: number of digits.
---@param arg2? integer TM1637: DIO GPIO.  HT16K3: I2C address.
---@param arg3? integer TM1637: number of digits. Default 4.
---@return sdisplay_ins
---@nodiscard
function sdisplay.attach(chipset, arg1, arg2, arg3) end
