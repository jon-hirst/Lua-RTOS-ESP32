---@meta
---Lua RTOS - PWM (pulse width modulation) module definition.
---Source: lua/modules/hw/pwm.c

---@class pwm_inst
---A PWM channel instance, returned by [pwm.attach](lua://pwm.attach).
pwm_inst = {}

---Stops the PWM signal and releases the channel.
function pwm_inst:detach() end

---Changes the PWM frequency.
---@param freq integer Frequency in Hz
function pwm_inst:setfreq(freq) end

---Changes the PWM duty cycle.
---@param duty number Duty cycle, 0..100 (%)
function pwm_inst:setduty(duty) end

---Starts the PWM signal.
function pwm_inst:start() end

---Stops the PWM signal.
function pwm_inst:stop() end

---@class pwm
---Available PWM units.
---@field PWM0 integer # PWM unit 0
---@field PWM1 integer # PWM unit 1
---Available PWM channels.
---@field PWM_CH0 integer # PWM channel 0
---@field PWM_CH1 integer # PWM channel 1
---@field PWM_CH2 integer # PWM channel 2
---@field PWM_CH3 integer # PWM channel 3
---@field PWM_CH4 integer # PWM channel 4
---@field PWM_CH5 integer # PWM channel 5
---@field PWM_CH6 integer # PWM channel 6
---@field PWM_CH7 integer # PWM channel 7
---@field PWM_CH8 integer # PWM channel 8
---@field PWM_CH9 integer # PWM channel 9
---@field PWM_CH10 integer # PWM channel 10
---@field PWM_CH11 integer # PWM channel 11
---@field PWM_CH12 integer # PWM channel 12
---@field PWM_CH13 integer # PWM channel 13
---@field PWM_CH14 integer # PWM channel 14
---@field PWM_CH15 integer # PWM channel 15
pwm = {}

---Attaches a PWM channel to a pin and starts the PWM signal.
---@param pin integer GPIO where the PWM signal is output
---@param freq integer Frequency in Hz
---@param duty number Duty cycle, 0..100 (%)
---@return pwm_inst
---@nodiscard
function pwm.attach(pin, freq, duty) end
