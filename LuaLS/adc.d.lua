---@meta
---Lua RTOS - ADC (analog to digital converter) module definition.
---Source: lua/modules/hw/adc.c

---@class adc_chan
---A configured ADC channel, returned by [adc.attach](lua://adc.attach).
adc_chan = {}

local adc_chan = {}

---Reads the current value of the channel.
---@return integer raw   Raw value read, in the range of the configured resolution (e.g. 0-4095 for 12 bits)
---@nodiscard
function adc_chan:read() end

---@class adc
---The following fields are ADC channel constants, present on the `adc` table.
---Each maps to its numeric channel index.
---@field ADC_CH0 integer # Channel 0
---@field ADC_CH1 integer # Channel 1
---@field ADC_CH2 integer # Channel 2
---@field ADC_CH3 integer # Channel 3
---@field ADC_CH4 integer # Channel 4
---@field ADC_CH5 integer # Channel 5
---@field ADC_CH6 integer # Channel 6
---@field ADC_CH7 integer # Channel 7
adc = {}

---Setup an ADC channel for the given ADC unit and attach a GPIO to it.
---Returns a channel object that can be used to read values from the ADC.
---@param unit integer ADC unit. Use the `adc.ADC1` constant.
---@param channel integer ADC channel. Use one of the `adc.ADC_CH[0-7]` constants.
---@param res? integer Resolution in bits. Default 0 (max resolution of the ADC, usually 12 bits).
---@param vref? integer Internal voltage reference in mV. Default 0 (use calibrated v_ref).
---@param max? integer Max value expected in mV. Default 0 (max value of the ADC).
---@return adc_chan
---@nodiscard
function adc.attach(unit, channel, res, vref, max) end

---Calibrate an ADC unit. Currently not implemented, always returns 0.
---@param id1 integer Unit to route the internal reference voltage to
---@param ch1 integer Channel of id1 used to route the internal reference voltage (must be GPIO 25, 26 or 27)
---@param id2 integer Unit to calibrate
---@param ch2 integer Channel of id2 to calibrate
---@return integer
---@nodiscard
function adc.calibrate(id1, ch1, id2, ch2) end

---@class adc
---The following fields are ADC unit constants.
---Available ADC unit (only on this target).
---@field ADC1 integer # ADC1 unit
---The MAPPED fields are external ADC units (if compiled in).
---@field MCP3008? integer # MCP3008 external ADC unit (SPI, 10 bits)
---@field MCP3208? integer # MCP3208 external ADC unit (SPI, 12 bits)
---@field ADS1115? integer # ADS1115 external ADC unit (I2C, 16 bits)
---@field ADS1015? integer # ADS1015 external ADC unit (I2C, 12 bits)
