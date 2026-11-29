---@meta
---Lua RTOS - ULP coprocessor module definition.
---Source: lua/modules/hw/ulp.c

---@class ulp_var
---A handle to an address in the ULP shared memory, returned by
---[ulp.assign](lua://ulp.assign).
ulp_var = {}


---Returns the address of the variable, or sets it when an argument is given.
---@param addr? integer New ULP memory address
---@return integer|nil addr Current address when called with no argument
---@nodiscard
function ulp_var:address(addr) end

---Reads the 16-bit value at the variable address, or writes a 16-bit value
---there when an argument is given.
---@param value? integer Value to write (masked to 16 bits)
---@return integer|nil value Current value when called with no argument
---@nodiscard
function ulp_var:value(value) end

---@class ulp
ulp = {}

---Loads a ULP binary file into the ULP shared memory.  The maximum size is
---CONFIG_ULP_COPROC_RESERVE_MEM bytes.
---@param binary string Path to the ULP binary file
---@param load_addr? integer Load address offset. Default 0.
function ulp.load(binary, load_addr) end

---Sets the ULP wakeup timers.  Each timer controls a wakeup period in
---microseconds; set a timer to 0 to leave it unused.
---@param tmr1us? integer Wakeup period for timer 1, in us. Default 0.
---@param tmr2us? integer Wakeup period for timer 2, in us. Default 0.
---@param tmr3us? integer Wakeup period for timer 3, in us. Default 0.
---@param tmr4us? integer Wakeup period for timer 4, in us. Default 0.
function ulp.settimer(tmr1us, tmr2us, tmr3us, tmr4us) end

---Starts the ULP coprocessor at the given entry point.  Also marks the RTC
---slow memory as needed, since ULP variables live there.
---@param entry_point? integer Entry point address into ULP memory. Default 0.
function ulp.run(entry_point) end

---Stops the ULP coprocessor by disabling its sleep timer.
function ulp.stop() end

---Enables the ADC for use by the ULP coprocessor by setting up ADC1 on the
---given channel.
---@param channel integer ADC channel to enable, one of the `adc.CH*` constants
---@param res? integer Resolution. Default 0.
---@param pvref? integer Positive voltage reference. Default 0.
---@param nvref? integer Negative voltage reference. Default 0.
function ulp.enableadc(channel, res, pvref, nvref) end

---Reads the 16-bit value at a ULP memory address, or writes a 16-bit value
---there when an argument is given.
---@param addr integer Address in ULP memory
---@param value? integer Value to write (masked to 16 bits)
---@return integer|nil value Current value when called with no argument
---@nodiscard
function ulp.valueat(addr, value) end

---Returns a handle to an address in the ULP shared memory, usable with
---[ulp_var.value](lua://ulp_var.value) and [ulp_var.address](lua://ulp_var.address).
---@param addr integer Address in ULP memory
---@return ulp_var
---@nodiscard
function ulp.assign(addr) end
