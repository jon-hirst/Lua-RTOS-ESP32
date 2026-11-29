---@meta
---Lua RTOS - DRV2605 haptic (vibration) driver module definition.
---Source: lua/modules/hw/drv2605.c

---@class drv2605_dev
---A DRV2605 device instance, returned by [drv2605.setup](lua://drv2605.setup).
drv2605_dev = {}

---Starts the waveform sequence (writes 1 to the GO register).
function drv2605_dev:play() end

---Stops the motor (writes 0 to the GO register).
function drv2605_dev:stop() end

---Get (no arg) or set (with arg) the operating mode.
---@param mode? integer One of the `drv2605.MODE_*` constants
---@return integer|nil mode # current mode when called with no argument
---@nodiscard
function drv2605_dev:mode(mode) end

---Get (no arg) or set (with arg) the waveform library.
---@param lib? integer One of the `drv2605.LIBRARY_*` constants
---@return integer|nil lib # current library when called with no argument
---@nodiscard
function drv2605_dev:library(lib) end

---Loads an effect into a waveform sequence slot.
---@param slot integer Sequence slot, 0..7
---@param effect_id integer Effect ID, 0..123 (0 terminates the sequence at this slot)
function drv2605_dev:setwaveform(slot, effect_id) end

---Inserts a timed pause into a waveform sequence slot.
---@param slot integer Sequence slot, 0..7
---@param duration_cs integer Pause length in centiseconds, 1..127 (0.01..1.27 s)
function drv2605_dev:setpause(slot, duration_cs) end

---Reads the raw byte from a waveform sequence slot.
---If bit 7 is clear it is an effect ID; if set it is a pause entry.
---@param slot integer Sequence slot, 0..7
---@return integer
---@nodiscard
function drv2605_dev:getslot(slot) end

---Get (no arg) or set (with arg) the real-time playback (RTP) value.
---The motor runs continuously at this amplitude while in `drv2605.MODE_REALTIME`.
---@param val? integer -127..127
---@return integer|nil val # current RTP value when called with no argument
---@nodiscard
function drv2605_dev:rtpvalue(val) end

---Reads the raw STATUS register.
---@return integer # bits[7:5] are the device ID
---@nodiscard
function drv2605_dev:status() end

---@class drv2605
---Operating mode constants.
---@field MODE_INTTRIG integer # Internal trigger mode
---@field MODE_EXTTRIGEDGE integer # External trigger (edge) mode
---@field MODE_EXTTRIGLVL integer # External trigger (level) mode
---@field MODE_PWMANALOG integer # PWM/analog input mode
---@field MODE_AUDIOVIBE integer # Audio-to-vibration mode
---@field MODE_REALTIME integer # Real-time playback mode
---@field MODE_DIAGNOS integer # Diagnostics mode
---@field MODE_AUTOCAL integer # Auto-calibration mode
---Waveform library constants.
---@field LIBRARY_EMPTY integer # Empty library
---@field LIBRARY_TS2200A integer # TS2200A library (ERM)
---@field LIBRARY_TS2200B integer # TS2200B library
---@field LIBRARY_TS2200C integer # TS2200C library
---@field LIBRARY_TS2200D integer # TS2200D library
---@field LIBRARY_TS2200E integer # TS2200E library
---@field LIBRARY_LRA integer # LRA library
drv2605 = {}

---Initialises I2C0 (SDA = GPIO10, SCL = GPIO11), verifies the device ID and
---configures ERM open-loop mode with internal trigger and the TS2200A
---waveform library.
---@return drv2605_dev
---@nodiscard
function drv2605.setup() end
