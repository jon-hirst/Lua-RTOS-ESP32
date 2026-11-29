---@meta
---Lua RTOS - RCSwitch (433 MHz remote control protocol) module definition.
---Source: lua/modules/hw/rcswitch.c, rc-switch/rc-switch.c

---@class rcswitch
---Listen mode constants.
---@field BACKGROUND integer # Background (callback) listen mode
rcswitch = {}

---Sends a code over a 433 MHz transmitter.
---@param code unsigned_long # The code value to send
---@param pin? integer GPIO where the transmitter is attached. Default 12.
---@param pulse? integer Pulse length in microseconds. Default 330.
---@param protocol? integer Protocol number. Default 1.
---@param bitlength? integer Code bit length. Default 24.
function rcswitch.send(code, pin, pulse, protocol, bitlength) end

---Blockingly listens for a code on the given pin for up to the given
---number of milliseconds, returning the received values, or nothing if no
---code was received before the timeout.
---
---With `millis = 0` and a callback function, starts a background listener
---thread that calls `callback(value, bitlength, protocol, delay)` for each
---received code.
---@param pin? integer GPIO where the receiver is attached. Default 14.
---@param millis? integer Max listen time in ms. Default 500.
---@return integer value # Received code value
---@return integer bitlength # Received code bit length
---@return integer protocol # Received protocol
---@return integer delay # Received pulse delay
---@nodiscard
function rcswitch.receive(pin, millis) end

---Overload of receive: starts a background listener with callback.
---@param pin integer GPIO where the receiver is attached
---@param millis integer Pass 0 to start the background listener
---@param callback fun(value: integer, bitlength: integer, protocol: integer, delay: integer) # Called for each received code
function rcswitch.receive(pin, millis, callback) end

---Destroys the listener and releases the RCSwitch resources.
function rcswitch.stop() end
