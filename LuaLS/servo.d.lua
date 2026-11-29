---@meta
---Lua RTOS - servo motor module definition.
---Source: lua/modules/hw/servo.c

---@class servo_ins
---A servo instance, returned by [servo.attach](lua://servo.attach).
servo_ins = {}

---Detaches the servo and releases resources.
function servo_ins:detach() end

---Moves the servo to the given position.
---@param value number Position in degrees, 0..180
function servo_ins:write(value) end

---@class servo
servo = {}

---Attaches a servo to a pin.
---@param pin integer GPIO where the servo is connected
---@return servo_ins
---@nodiscard
function servo.attach(pin) end
