---@meta
---Lua RTOS - PIO (programmable I/O / GPIO) module definition.
---Source: lua/modules/hw/pio.c
---
---Pins and ports are identified by the `pio.GPIO[0-79]` constants.  Multiple
---pins or ports can be passed to most functions; the operation is applied to
---all of them.

---@class pio_pin
---Pin operations, accessed as [pio.pin](lua://pio.pin).
---Interrupt type constants.
---@field IntrPosEdge integer # Positive edge interrupt
---@field IntrNegEdge integer # Negative edge interrupt
---@field IntrAnyEdge integer # Any edge interrupt
---@field IntrLowLevel integer # Low level interrupt
---@field IntrHighLevel integer # High level interrupt
pio_pin = {}

---Sets the direction of one or more pins.
---@param op integer `pio.INPUT` or `pio.OUTPUT`
---@param ... integer Pins, e.g. `pio.GPIO26`
function pio_pin.setdir(op, ...) end

---Sets one or more pins as outputs.
---@param ... integer Pins
function pio_pin.output(...) end

---Sets one or more pins as inputs.
---@param ... integer Pins
function pio_pin.input(...) end

---Sets the pull configuration of one or more pins.
---@param pull integer `pio.PULLUP` | `pio.PULLDOWN` | `pio.NOPULL`
---@param ... integer Pins
function pio_pin.setpull(pull, ...) end

---Sets the value of one or more pins.
---@param val integer 0 or 1
---@param ... integer Pins
function pio_pin.setval(val, ...) end

---Sets one or more pins high.
---@param ... integer Pins
function pio_pin.sethigh(...) end

---Sets one or more pins low.
---@param ... integer Pins
function pio_pin.setlow(...) end

---Inverts the value of one or more pins.
---@param ... integer Pins
function pio_pin.inv(...) end

---Reads the value of one or more pins.
---@param ... integer Pins
---@return integer ... # One 0/1 value per pin, in the same order
---@nodiscard
function pio_pin.getval(...) end

---Returns the pin number (inside its port) of one or more pins.
---@param ... integer Pins
---@return integer ... # One pin number per pin, in the same order
---@nodiscard
function pio_pin.num(...) end

---Attaches an interrupt to a pin.  The callback is called from a task with
---one argument, the value that triggered the interrupt (1 = rising / high,
---0 = falling / low).
---@param pin integer Pin, e.g. `pio.GPIO26`
---@param callback fun(data: integer) # Callback invoked on the interrupt
---@param type? integer Interrupt type, one of the `pio.pin.Intr*` constants. Default `pio.pin.IntrPosEdge`.
---@param stack? integer Stack size of the interrupt task. Default CONFIG_LUA_RTOS_LUA_THREAD_STACK_SIZE.
---@param priority? integer Priority of the interrupt task. Default CONFIG_LUA_RTOS_LUA_THREAD_PRIORITY.
function pio_pin.interrupt(pin, callback, type, stack, priority) end

---@class pio_port
---Port operations, accessed as [pio.port](lua://pio.port).
pio_port = {}

---Sets the direction of one or more ports.
---@param op integer `pio.INPUT` or `pio.OUTPUT`
---@param ... integer Ports
function pio_port.setdir(op, ...) end

---Sets one or more ports as outputs.
---@param ... integer Ports
function pio_port.output(...) end

---Sets one or more ports as inputs.
---@param ... integer Ports
function pio_port.input(...) end

---Sets the pull configuration of one or more ports.
---@param pull integer `pio.PULLUP` | `pio.PULLDOWN` | `pio.NOPULL`
---@param ... integer Ports
function pio_port.setpull(pull, ...) end

---Sets the value bitmap of one or more ports.
---@param val integer Bitmap of the pin values in the port
---@param ... integer Ports
function pio_port.setval(val, ...) end

---Sets all pins of one or more ports high.
---@param ... integer Ports
function pio_port.sethigh(...) end

---Sets all pins of one or more ports low.
---@param ... integer Ports
function pio_port.setlow(...) end

---Reads the pin value bitmap of one or more ports.
---@param ... integer Ports
---@return integer ... # One bitmap per port, in the same order
---@nodiscard
function pio_port.getval(...) end

---@class pio
---Direction constants.
---@field INPUT integer # Input direction
---@field OUTPUT integer # Output direction
---Pull constants.
---@field PULLUP integer # Enable pull-up
---@field PULLDOWN integer # Enable pull-down
---@field NOPULL integer # No pull
---GPIO pin constants: `pio.GPIO[0-79]` map to the GPIO numbers of the
---target (pio.GPIO0 = pin 0 ... pio.GPIO79 = pin 79).

---Pin operations.
---@field pin pio_pin
---Port operations.
---@field port pio_port
pio = {}

---Decodes a pin code into its port and pin inside the port.
---@param code integer Pin code, e.g. `pio.GPIO26`
---@return integer port
---@return integer pin
---@nodiscard
function pio.decode(code) end
