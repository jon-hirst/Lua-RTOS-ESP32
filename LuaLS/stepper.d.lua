---@meta
---Lua RTOS - stepper motor module definition.
---Source: lua/modules/hw/stepper.c

---@class stepper_inst
---A stepper instance, returned by [stepper.attach](lua://stepper.attach).
stepper_inst = {}

---Programs a move and adds the stepper to the move queue.  The move starts
---when [stepper.start](lua://stepper.start) (or startasync) is called.
---@param units number Number of units to move (can be negative for reverse)
---@param speed? number Speed in units / min. Default: the max speed passed to attach.
---@param accel? number Acceleration in units / s^2. Default: the max acceleration passed to attach.
---@param jerk? number Jerk in units / s^3. Default: the max jerk passed to attach.
function stepper_inst:move(units, speed, accel, jerk) end

---Returns the distance moved since [stepper_inst.setposition](lua://stepper_inst.setposition).
---@return number units
---@nodiscard
function stepper_inst:getdistance() end

---Sets the current position of the stepper.
---@param units number New position in units
function stepper_inst:setposition(units) end

---Returns the current position of the stepper.
---@return number units
---@nodiscard
function stepper_inst:getposition() end

---Returns true if the stepper is still moving.
---@return boolean
---@nodiscard
function stepper_inst:isrunning() end

---@class stepper
stepper = {}

---Attaches a stepper motor to a pair of pins.
---@param dir_pin integer GPIO where the direction signal is connected
---@param step_pin integer GPIO where the step signal is connected
---@param stpu? number Steps per unit (200 steps per revolution by default)
---@param min_spd? number Min speed in units / min (60 rpm by default)
---@param max_spd? number Max speed in units / min (1000 rpm by default)
---@param max_acc? number Max acceleration in units / s^2 (2 by default)
---@param max_jerk? number Max jerk in units / s^3 (20 by default)
---@return stepper_inst
---@nodiscard
function stepper.attach(dir_pin, step_pin, stpu, min_spd, max_spd, max_acc, max_jerk) end

---Starts the move of one or more steppers, blocking until completion.
---Each argument is a stepper instance, or a table of stepper instances.
---@param ... any Steppers to start
function stepper.start(...) end

---Starts the move of one or more steppers without blocking.
---Each argument is a stepper instance, or a table of stepper instances.
---@param ... any Steppers to start
function stepper.startasync(...) end

---Stops one or more steppers.  Without arguments (or all nil), stops all
---of the steppers.
---@param ... any Steppers to stop
function stepper.stop(...) end

---Stops one or more steppers without blocking.  Without arguments (or all
---nil), stops all of the steppers.
---@param ... any Steppers to stop
function stepper.stopasync(...) end
