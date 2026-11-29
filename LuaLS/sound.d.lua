---@meta
---Lua RTOS - sound module definition (tone generator).
---Source: lua/modules/misc/lsound.c, sound/sound.c

---@class sound_device
---A sound (tone generator) device instance, returned by
---[sound.attach](lua://sound.attach).
sound_device = {}


---Sets the playback volume.
---@param volume number Volume, 0.0..1.0
function sound_device:setvolume(volume) end

---Detaches the tone generator and releases the device.
function sound_device:detach() end

---Sets the time signature and tempo used for note durations.
---@param upper integer Upper time signature number (e.g. 3 for 3/4)
---@param lower integer Lower time signature number (e.g. 4 for 3/4)
---@param tempo integer Tempo in beats per minute (e.g. 240). Default 120.
function sound_device:timesignature(upper, lower, tempo) end

---Plays a musical note with the given duration encoded in the note
---string.  The note string is the note letter (A..G), optionally followed
---by `#` or `b` for sharp / flat, then the duration as a fraction divisor
---("4" quarter, "8" eighth, ...), with an optional trailing "." for a
---dotted note (e.g. "B4" = B quarter, "F#4" = F sharp quarter,
---"E4." = E dotted quarter); use
---[sound_device.playsilence](lua://sound_device.playsilence) for rests.
---@param note string Note string, e.g. "B4"
---@param octave integer Octave to play the note in
function sound_device:playnote(note, octave) end

---Plays a tone at the given frequency (Hz) for the given duration (ms).
---@param frequency integer Frequency in Hz
---@param duration integer Duration in milliseconds
function sound_device:playtone(frequency, duration) end

---Plays silence for the given duration.  The duration is a fraction
---divisor string ("4" quarter, "8" eighth, ...) with an optional
---trailing "." for a dotted note.
---@param duration string Duration string, e.g. "4"
function sound_device:playsilence(duration) end
---Tone generator type constants.
---PWM is always available; DAC is present only on chips with a DAC.
---@field PWM integer # PWM-based tone generator
---@field DAC integer # DAC-based tone generator

---@class sound

sound = {}

---Attaches a tone generator on the given pin and returns the device.
---The default time signature is 4/4 at 120 beats per minute.
---@param generator integer Tone generator type, `sound.PWM` or `sound.DAC` (DAC only on chips with a DAC)
---@param pin integer GPIO pin
---@return sound_device
---@nodiscard
function sound.attach(generator, pin) end
