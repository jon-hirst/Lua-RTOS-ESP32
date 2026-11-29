---@meta
---Lua RTOS - BMA423 accelerometer module definition.
---Source: lua/modules/hw/bma423.c

---@class bma423_dev
---A BMA423 device instance, returned by [bma423.setup](lua://bma423.setup).
bma423_dev = {}

---Uploads the binary features configuration into the BMA423 ASIC memory and
---enables the features engine.  Must be called before step counting or other
---feature-detection functions.
---@param path string Filesystem path of the features configuration, e.g. "/spiffs/bma423conf.bin"
function bma423_dev:loadconfig(path) end

---Enables one or more named features.  Supported name: "step-count" (pedometer).
---[bma423_dev.loadconfig](lua://bma423_dev.loadconfig) must be called first.
---@param name string Feature name, e.g. "step-count"
---@param ... string Additional feature names
function bma423_dev:enablefeatures(name, ...) end

---Reads the acceleration along each axis.
---@return number x Acceleration in g along the x axis
---@return number y Acceleration in g along the y axis
---@return number z Acceleration in g along the z axis
---@nodiscard
function bma423_dev:xyz() end

---Reads the die temperature in degrees Celsius, or nil if the sensor
---reports an invalid reading.
---@return integer|nil degC
---@nodiscard
function bma423_dev:temperature() end

---Reads the cumulative step count since the last reset.
---@return integer steps
---@nodiscard
function bma423_dev:steps() end

---Get (no arg) or set (with arg) the measurement range, 2, 4, 8 or 16 (g).
---@param r? integer 2 | 4 | 8 | 16
---@return integer|nil r # current range when called with no argument
---@nodiscard
function bma423_dev:range(r) end

---Attaches a rising-edge interrupt on GPIO14 (BMA423 INT1).
---The callback is called from a task when the interrupt fires.
---@param callback fun(status0: integer, status1: integer) # raw INT_STATUS_0 / INT_STATUS_1 register bytes
function bma423_dev:enableinterrupt(callback) end

---Detaches the GPIO14 ISR and stops the deferred callback task.
function bma423_dev:disableinterrupt() end

---Reads both interrupt status registers.  Clears latched interrupts.
---@return integer status0 # raw INT_STATUS_0 register byte
---@return integer status1 # raw INT_STATUS_1 register byte
---@nodiscard
function bma423_dev:intstatus() end

---@class bma423
---Measurement range constants.
---@field RANGE_2G integer # 2 g measurement range
---@field RANGE_4G integer # 4 g measurement range
---@field RANGE_8G integer # 8 g measurement range
---@field RANGE_16G integer # 16 g measurement range
---Interrupt status bit masks (INT_STATUS_0).
---@field INT_STEP integer # Step counter interrupt
---@field INT_ACTIVITY integer # Activity interrupt
---@field INT_TILT integer # Tilt interrupt
---@field INT_ANY_NONE integer # Any-motion (no motion) interrupt
bma423 = {}

---Initialises I2C0 (SDA = GPIO10, SCL = GPIO11), soft-resets the BMA423,
---verifies the chip ID and configures 100 Hz / 2 g / performance mode.
---@return bma423_dev
---@nodiscard
function bma423.setup() end
