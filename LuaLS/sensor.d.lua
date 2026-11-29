---@meta
---Lua RTOS - generic sensor framework definition.
---Source: lua/modules/hw/sensor.c

---@class sensor_ins
---A sensor instance, returned by [sensor.attach](lua://sensor.attach).
sensor_ins = {}

---Detaches the sensor, destroying all callbacks and releasing resources.
function sensor_ins:detach() end

---Sets a sensor property.
---@param property string Property id
---@param value integer|number
function sensor_ins:set(property, value) end

---Gets a sensor property value.
---@param property string Property id
---@return integer|number|string|nil
---@nodiscard
function sensor_ins:get(property) end

---Reads the value of a data id from the sensor, acquiring the data if needed.
---With "all", returns the value of all data ids of the sensor (one value
---per available id, in sensor definition order).
---@param id string Data id, or "all"
---@return integer|number|nil ...
---@nodiscard
function sensor_ins:read(id) end

---Acquires data from the sensor, so subsequent reads use the cached values.
function sensor_ins:acquire() end

---Registers a data-changed callback.  The callback is called from a task
---with a table keyed by the data ids of the sensor; ids whose value did not
---change since the last callback map to nil.
---@param callback fun(data: { [string]: number|string|nil })
function sensor_ins:callback(callback) end

---@class sensor_provider_data
---@field id string # Data id
---@field type string # "int", "float" or "double"
sensor_provider_data = {}

---@class sensor_provider
---Information about a sensor provided by [sensor.list](lua://sensor.list).
---@field id string # Sensor id
---@field callback boolean # Sensor supports auto-acquire / on-off callbacks
---@field interface string # Comma-separated interface types, e.g. "GPIO"
---@field interface_name string # Comma-separated interface parameter names
---@field provides sensor_provider_data[] # Data provided by the sensor
---@field properties sensor_provider_data[] # Settable properties of the sensor
sensor_provider = {}

---@class sensor_owprobe
---Information about a discovered 1-Wire device, returned when
---[sensor.enumerate](lua://sensor.enumerate) is called with true.
---@field id string # Sensor id
---@field device integer # Device index, 1-based
---@field addressh integer # High 32 bits of the device ROM address
---@field addressl integer # Low 32 bits of the device ROM address
---@field model string # Device model string
sensor_owprobe = {}

---@class sensor
---Interface type constants.
---@field OWire integer # 1-Wire interface
sensor = {}

---Attaches a sensor.  The extra setup arguments depend on the sensor
---interfaces, in the order listed by [sensor.list](lua://sensor.list):
---ADC: unit, channel.  GPIO: gpio.  I2C: id, devid.
---1-Wire: gpio, owsensor.  UART: id [, speed [, data_bits [, parity [, stop_bits]]]].
---@param id string Sensor id, e.g. "DHT11"
---@param ... integer Setup arguments for each sensor interface
---@return sensor_ins
---@nodiscard
function sensor.attach(id, ...) end

---Lists the sensors compiled in.  Without an argument (or false) prints the
---list on the console; with true, returns the list as a table.
---@param table? boolean If true, return the list as a table.
---@return sensor_provider[]
---@nodiscard
function sensor.list(table) end

---Enumerates devices attached to a bus.  Currently only 1-Wire is supported.
---Without the table argument prints the devices on the console;
---with true, returns the devices as a table.
---@param e_type integer Interface type, `sensor.OWire`
---@param pin integer GPIO of the 1-Wire bus
---@param table? boolean If true, return the devices as a table.
---@return sensor_owprobe[]
---@nodiscard
function sensor.enumerate(e_type, pin, table) end
