---@meta
---Lua RTOS - AXP2101 power management IC (PMIC) module definition.
---Source: lua/modules/hw/axp2101.c

---@class axp2101_pmu
---An AXP2101 PMU instance, returned by [axp2101.setup](lua://axp2101.setup).
axp2101_pmu = {}

---Reads the chip ID. Expected value is 0x4A.
---@return integer id
---@nodiscard
function axp2101_pmu:chipid() end

---Powers off all rails (only VRTC survives).
function axp2101_pmu:shutdown() end

---Soft-resets the PMIC.
function axp2101_pmu:reset() end

---Returns true if VBUS is present and good.
---@return boolean
---@nodiscard
function axp2101_pmu:vbus_good() end

---Returns true if a battery is connected.
---@return boolean
---@nodiscard
function axp2101_pmu:bat_connected() end

---Returns true if the battery is currently charging.
---@return boolean
---@nodiscard
function axp2101_pmu:charging() end

---Returns true if the battery is currently discharging.
---@return boolean
---@nodiscard
function axp2101_pmu:discharging() end

---Returns the charger FSM status, one of the `axp2101.CHG_*` constants.
---@return integer
---@nodiscard
function axp2101_pmu:chg_status() end

---Returns the raw power-on source register (register 0x20).
---@return integer
---@nodiscard
function axp2101_pmu:poweron_src() end

---Returns the raw power-off source register (register 0x21).
---@return integer
---@nodiscard
function axp2101_pmu:poweroff_src() end

---Returns the battery voltage in mV (0 if the battery is disconnected).
---@return integer mV
---@nodiscard
function axp2101_pmu:bat_voltage() end

---Returns the battery charge in percent (-1 if the battery is disconnected).
---@return integer percent
---@nodiscard
function axp2101_pmu:bat_percent() end

---Returns the VBUS voltage in mV.
---@return integer mV
---@nodiscard
function axp2101_pmu:vbus_voltage() end

---Returns the system voltage in mV.
---@return integer mV
---@nodiscard
function axp2101_pmu:sys_voltage() end

---Returns the PMIC die temperature in degrees Celsius.
---@return number degC
---@nodiscard
function axp2101_pmu:temperature() end

---Enables one or more ADC channels.
---@param channels integer OR of `axp2101.ADC_*` constants
function axp2101_pmu:adc_enable(channels) end

---Disables one or more ADC channels.
---@param channels integer OR of `axp2101.ADC_*` constants
function axp2101_pmu:adc_disable(channels) end

---Controls the fuel gauge.
---@param write_rom boolean If true, write the fuel gauge ROM (call only rarely)
---@param enable boolean Enable (true) or disable (false) the fuel gauge
function axp2101_pmu:fuel_gauge(write_rom, enable) end

---Enables or disables battery detection.
---@param enable boolean
function axp2101_pmu:bat_detect(enable) end

---Enables or disables charging of the button (coin cell) battery.
---@param enable boolean
function axp2101_pmu:btn_bat_chg(enable) end

---Get (no arg) or set (with arg) the charge target current.
---@param cur? integer One of the `axp2101.CUR_*` constants
---@return integer|nil cur # current value when called with no argument
---@nodiscard
function axp2101_pmu:chg_current(cur) end

---Get (no arg) or set (with arg) the charge termination current, 0..8.
---@param opt? integer 0..8
---@return integer|nil opt # current value when called with no argument
---@nodiscard
function axp2101_pmu:chg_term_current(opt) end

---Get (no arg) or set (with arg) the charge target voltage.
---@param opt? integer One of the `axp2101.VOL_*` constants
---@return integer|nil opt # current value when called with no argument
---@nodiscard
function axp2101_pmu:chg_voltage(opt) end

---Get (no arg) or set (with arg) the VBUS voltage limit (register value).
---@param opt? integer Register value for the VBUS voltage limit
---@return integer|nil opt # current value when called with no argument
---@nodiscard
function axp2101_pmu:vbus_vlimit(opt) end

---Get (no arg) or set (with arg) the VBUS current limit (register value).
---@param opt? integer Register value for the VBUS current limit
---@return integer|nil opt # current value when called with no argument
---@nodiscard
function axp2101_pmu:vbus_climit(opt) end

---Get (no arg) or set (with arg) the system power-down voltage, 2600..3300 mV in 100 mV steps.
---@param mv? integer 2600..3300
---@return integer|nil mv # current value when called with no argument
---@nodiscard
function axp2101_pmu:sys_pdvoltage(mv) end

---Get or set the low battery warning thresholds.
---When setting, pass warn_pct (5..20) and shutdown_pct (0..15).
---@param warn_pct? integer 5..20, low battery warning threshold in percent
---@param shutdown_pct? integer 0..15, shutdown threshold in percent
---@return integer warn_pct # warning threshold, only returned when called with no arguments
---@return integer shutdown_pct # shutdown threshold, only returned when called with no arguments
---@nodiscard
function axp2101_pmu:low_bat_warn(warn_pct, shutdown_pct) end

---Get (no arg) or set (with arg) the charging LED mode.
---@param mode? integer One of the `axp2101.LED_*` constants
---@return integer|nil mode # current mode when called with no argument
---@nodiscard
function axp2101_pmu:chg_led(mode) end

---Get (no arg) or set (with arg) the power key press-on time.
---@param opt? integer One of the `axp2101.POWERON_*` constants
---@return integer|nil opt # current value when called with no argument
---@nodiscard
function axp2101_pmu:pkey_on_time(opt) end

---Get (no arg) or set (with arg) the power key press-off time.
---@param opt? integer One of the `axp2101.POWEROFF_*` constants
---@return integer|nil opt # current value when called with no argument
---@nodiscard
function axp2101_pmu:pkey_off_time(opt) end

---Enables or disables the PMU sleep mode.
---@param enable boolean
function axp2101_pmu:sleep(enable) end

---Enables or disables the PMU wakeup.
---@param enable boolean
function axp2101_pmu:wakeup(enable) end

---Enables the given IRQs.
---@param mask integer OR of `axp2101.IRQ_*` constants
function axp2101_pmu:irq_enable(mask) end

---Disables the given IRQs.
---@param mask integer OR of `axp2101.IRQ_*` constants
function axp2101_pmu:irq_disable(mask) end

---Returns the latched IRQ status, a 24-bit integer (OR of `axp2101.IRQ_*` bits).
---@return integer
---@nodiscard
function axp2101_pmu:irq_status() end

---Clears all latched interrupt status flags.
function axp2101_pmu:irq_clear() end

---@class axp2101
---AXP2101 module table. Also contains IRQ mask constants
---(`axp2101.IRQ_*`), as described in the fields below.
---Charger FSM status constants.
---@field CHG_TRI integer # Trickle charge state
---@field CHG_PRE integer # Pre-charge state
---@field CHG_CC integer # Constant current charge state
---@field CHG_CV integer # Constant voltage charge state
---@field CHG_DONE integer # Charge done state
---@field CHG_STOP integer # Charge stopped state
---Charge current constants.
---@field CUR_100MA integer # 100 mA charge current
---@field CUR_125MA integer # 125 mA charge current
---@field CUR_150MA integer # 150 mA charge current
---@field CUR_175MA integer # 175 mA charge current
---@field CUR_200MA integer # 200 mA charge current
---@field CUR_300MA integer # 300 mA charge current
---@field CUR_400MA integer # 400 mA charge current
---@field CUR_500MA integer # 500 mA charge current
---@field CUR_600MA integer # 600 mA charge current
---@field CUR_700MA integer # 700 mA charge current
---@field CUR_800MA integer # 800 mA charge current
---@field CUR_900MA integer # 900 mA charge current
---@field CUR_1000MA integer # 1000 mA charge current
---Charge target voltage constants.
---@field VOL_4V integer # 4.000 V charge target voltage
---@field VOL_4V1 integer # 4.100 V charge target voltage
---@field VOL_4V2 integer # 4.200 V charge target voltage
---@field VOL_4V35 integer # 4.350 V charge target voltage
---@field VOL_4V4 integer # 4.400 V charge target voltage
---Charging LED mode constants.
---@field LED_OFF integer # LED off
---@field LED_BLINK1 integer # LED blinks at 1 Hz
---@field LED_BLINK4 integer # LED blinks at 4 Hz
---@field LED_ON integer # LED on
---@field LED_CHG integer # LED controlled by_charge status
---Power key press-on time constants.
---@field POWERON_128MS integer # 128 ms
---@field POWERON_512MS integer # 512 ms
---@field POWERON_1S integer # 1 s
---@field POWERON_2S integer # 2 s
---Power key press-off time constants.
---@field POWEROFF_4S integer # 4 s
---@field POWEROFF_6S integer # 6 s
---@field POWEROFF_8S integer # 8 s
---@field POWEROFF_10S integer # 10 s
---ADC channel enable bits.
---@field ADC_BAT integer # Battery voltage ADC channel
---@field ADC_TS integer # TS pin ADC channel
---@field ADC_VBUS integer # VBUS voltage ADC channel
---@field ADC_SYS integer # System voltage ADC channel
---@field ADC_TEMP integer # Die temperature ADC channel
---IRQ mask constants (key subset).
---@field IRQ_BAT_UTEMP integer # Battery under temperature
---@field IRQ_BAT_OTEMP integer # Battery over temperature
---@field IRQ_VBUS_IN integer # VBUS inserted
---@field IRQ_VBUS_OUT integer # VBUS removed
---@field IRQ_BAT_IN integer # Battery inserted
---@field IRQ_BAT_OUT integer # Battery removed
---@field IRQ_PKEY_POS integer # Power key pressed
---@field IRQ_PKEY_NEG integer # Power key released
---@field IRQ_PKEY_LONG integer # Power key long press
---@field IRQ_PKEY_SHORT integer # Power key short press
---@field IRQ_CHG_DONE integer # Battery charge done
---@field IRQ_CHG_START integer # Battery charge started
---@field IRQ_BAT_OVP integer # Battery over voltage
---@field IRQ_WDT integer # Watchdog expire
---@field IRQ_ALL integer # AllIRQs
axp2101 = {}

---Initialises I2C0, verifies the chip ID and optionally enables ADC channels.
---@param adc_channels? integer OR of `axp2101.ADC_*` constants. Default 0 (no channels enabled).
---@return axp2101_pmu
---@nodiscard
function axp2101.setup(adc_channels) end

-- Rail get/set, enable and isenabled methods for the DC1..DC5 buck regulators.
-- Each rail provides:
--   <rail>_enable(enable: boolean)
--   <rail>_isenabled(): boolean
--   <rail>_voltage(mv?: integer): integer|nil   -- get (no arg) or set (mV)
---@param enable boolean
function axp2101_pmu:dc1_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:dc1_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:dc1_isenabled() end
---@param enable boolean
function axp2101_pmu:dc2_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:dc2_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:dc2_isenabled() end
---@param enable boolean
function axp2101_pmu:dc3_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:dc3_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:dc3_isenabled() end
---@param enable boolean
function axp2101_pmu:dc4_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:dc4_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:dc4_isenabled() end
---@param enable boolean
function axp2101_pmu:dc5_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:dc5_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:dc5_isenabled() end

-- Same pattern for the ALDO1..ALDO4 regulated LDOs.
---@param enable boolean
function axp2101_pmu:aldo1_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:aldo1_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:aldo1_isenabled() end
---@param enable boolean
function axp2101_pmu:aldo2_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:aldo2_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:aldo2_isenabled() end
---@param enable boolean
function axp2101_pmu:aldo3_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:aldo3_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:aldo3_isenabled() end
---@param enable boolean
function axp2101_pmu:aldo4_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:aldo4_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:aldo4_isenabled() end

-- Same pattern for the BLDO1..BLDO2 regulated LDOs.
---@param enable boolean
function axp2101_pmu:bldo1_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:bldo1_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:bldo1_isenabled() end
---@param enable boolean
function axp2101_pmu:bldo2_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:bldo2_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:bldo2_isenabled() end

-- Same pattern for CPUSLDO.
---@param enable boolean
function axp2101_pmu:cpusldo_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:cpusldo_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:cpusldo_isenabled() end

-- Same pattern for DLDO1..DLDO2.
---@param enable boolean
function axp2101_pmu:dldo1_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:dldo1_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:dldo1_isenabled() end
---@param enable boolean
function axp2101_pmu:dldo2_enable(enable) end
---@return integer|nil mv # current voltage in mV when called with no argument
---@nodiscard
function axp2101_pmu:dldo2_voltage(mv) end
---@return boolean
---@nodiscard
function axp2101_pmu:dldo2_isenabled() end
