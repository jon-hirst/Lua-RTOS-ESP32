---@meta
---Lua RTOS - I2S (inter-IC sound) module definition.
---Source: lua/modules/hw/i2s.c

---@class i2s_dev
---An I2S device instance, returned by [i2s.attach](lua://i2s.attach).
i2s_dev = {}

---Disables and releases the I2S channel.
function i2s_dev:detach() end

---Transmits a Lua string as raw I2S sample data (mono, one sample per frame).
---@param buf string Raw PCM bytes to send
---@return integer # Number of bytes actually written
---@nodiscard
function i2s_dev:write(buf) end

---@class i2s
---Direction / format constants.
---@field TX integer # Transmit mode
---@field RX integer # Receive mode
---@field MONO integer # Mono slot format
i2s = {}

---Attaches an I2S channel in standard (Philips) mode, mono.
---@param sck integer GPIO for bit clock (BCLK)
---@param ws integer GPIO for word select (LRCLK)
---@param sd integer GPIO for serial data (DOUT for TX, DIN for RX)
---@param mode integer `i2s.TX` or `i2s.RX`
---@param bits integer Sample width, 8, 16, 24 or 32
---@param format integer Slot format, `i2s.MONO`
---@param rate integer Sample rate in Hz
---@param buflen integer DMA buffer size in bytes per descriptor
---@return i2s_dev
---@nodiscard
function i2s.attach(sck, ws, sd, mode, bits, format, rate, buflen) end
