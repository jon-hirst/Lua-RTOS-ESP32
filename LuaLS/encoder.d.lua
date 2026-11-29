---@meta
---Lua RTOS - rotary encoder module definition.
---Source: lua/modules/hw/encoder.c

---@class encoder_enc
---A rotary encoder instance, returned by [encoder.attach](lua://encoder.attach).
encoder_enc = {}

---Detaches the encoder and destroys the callback, if any.
function encoder_enc:detach() end

---Reads the current counter value and button state.
---@return integer counter # Signed counter value
---@return integer button # Button state, 0 = pressed, 1 = released
---@nodiscard
function encoder_enc:read() end

---Sets the counter value.
---@param value integer New counter value
---@return integer value # The value written
---@nodiscard
function encoder_enc:write(value) end

---@class encoder
encoder = {}

---Attaches a rotary encoder.
---The optional callback is called from a task when the encoder changes:
---`callback(direction, counter, button)`, where direction is -1, 0 or 1,
---counter is the current counter value and button is 0 (pressed) or 1 (released).
---@param a integer GPIO where channel A is attached
---@param b integer GPIO where channel B is attached
---@param sw? integer|nil GPIO where the push button is attached, or nil if there is no push button
---@param callback? fun(direction: integer, counter: integer, button: integer) # Callback invoked on encoder events
---@return encoder_enc
---@nodiscard
function encoder.attach(a, b, sw, callback) end
