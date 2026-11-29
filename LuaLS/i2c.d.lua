---@meta
---Lua RTOS - I2C bus module definition.
---Source: lua/modules/hw/i2c.c

---@class i2c_trans
---An I2C transaction, returned by [i2c.attach](lua://i2c.attach).
i2c_trans = {}

---Detaches the device attached to the transaction, if any.
function i2c_trans:detach() end

---Starts a transaction: clears the read/write state and write buffer.
function i2c_trans:start() end

---Addresses the device at the given 7-bit address for this transaction.
---@param address integer 7-bit device address
---@param read boolean true to prepare a read transaction, false for write
function i2c_trans:address(address, read) end

---Reads one or more bytes from the addressed device.
---Without asstring, returns one integer per byte read.
---With asstring = true, returns the data as a string.
---@param size? integer Number of bytes to read, 1..128. Default 1.
---@param asstring? boolean If true, return the data as a string. Default false.
---@return integer|string
---@nodiscard
function i2c_trans:read(size, asstring) end

---Buffers data for writing to the addressed device. Data is flushed on
---[i2c_trans.stop](lua://i2c_trans.stop). Numbers are written as one byte each,
---strings byte by byte.
---@param value integer|string Byte or bytes to write
---@param ... integer|string Additional bytes / strings to write
function i2c_trans:write(value, ...) end

---Sets the bus speed (in Hz) used when the device is attached.
---@param speed integer Bus speed in Hz, e.g. 100000 or 400000
function i2c_trans:setspeed(speed) end

---Flushes any buffered write data, ending the transaction.
function i2c_trans:stop() end

---@class i2c_pininfo
---@field id integer # I2C unit id
---@field sda integer # SDA GPIO, or -1 if unused
---@field scl integer # SCL GPIO, or -1 if unused
i2c_pininfo = {}

---@class i2c
---Bus mode constants.
---@field MASTER integer # Master mode
---@field SLAVE integer # Slave mode
---Available I2C units.
---@field I2C0 integer # I2C unit 0
---@field I2C1 integer # I2C unit 1
i2c = {}

---Creates an I2C transaction.
---@param id integer I2C unit, one of the `i2c.I2C0` / `i2c.I2C1` constants
---@param mode integer `i2c.MASTER` or `i2c.SLAVE`
---@param speed? integer Bus speed in Hz, e.g. 100000
---@return i2c_trans
---@nodiscard
function i2c.attach(id, mode, speed) end

---Shows the current SDA / SCL GPIOs for each I2C unit on the console,
---or returns them as a table when `true` is passed.
---@param table? boolean If true, return the information as a table.
---@return i2c_pininfo[]
---@nodiscard
function i2c.pins(table) end

---Maps the SDA and SCL GPIOs for the given I2C unit.
---@param id integer I2C unit, e.g. `i2c.I2C0`
---@param sda integer GPIO for SDA
---@param scl integer GPIO for SCL
function i2c.setpins(id, sda, scl) end
