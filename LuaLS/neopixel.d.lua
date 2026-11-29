---@meta
---Lua RTOS - NeoPixel (WS2812B) addressable LED module definition.
---Source: lua/modules/hw/neopixel.c

---@class neopixel_inst
---A NeoPixel strip instance, returned by [neopixel.attach](lua://neopixel.attach).
neopixel_inst = {}

---Sets the RGB colour of one pixel. Colors are only pushed to the strip
---when [neopixel_inst.update](lua://neopixel_inst.update) is called.
---@param pixel integer Pixel index, 0-based
---@param r integer Red component, 0..255
---@param g integer Green component, 0..255
---@param b integer Blue component, 0..255
function neopixel_inst:setPixel(pixel, r, g, b) end

---Pushes the programmed colors to the strip.
function neopixel_inst:update() end

---Sets the overall strip brightness.
---@param brightness integer Brightness, 0..255
function neopixel_inst:setBrightness(brightness) end

---@class neopixel
---LED type constants.
---@field WS2812B integer # WS2812B LED type
neopixel = {}

---Attaches a NeoPixel (WS2812B) strip.  Deprecated alias of
---[neopixel.attach](lua://neopixel.attach).
---@deprecated
---@param type integer LED type, `neopixel.WS2812B`
---@param gpio integer GPIO where the strip data line is attached
---@param pixels integer Number of pixels in the strip
---@return neopixel_inst
---@nodiscard
function neopixel.setup(type, gpio, pixels) end

---Attaches a NeoPixel (WS2812B) strip.
---@param type integer LED type, `neopixel.WS2812B`
---@param gpio integer GPIO where the strip data line is attached
---@param pixels integer Number of pixels in the strip
---@return neopixel_inst
---@nodiscard
function neopixel.attach(type, gpio, pixels) end
