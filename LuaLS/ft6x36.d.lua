---@meta
---Lua RTOS - FT6X36 capacitive touch panel controller module definition.
---Source: lua/modules/hw/ft6x36.c

---@class ft6x36_dev
---An FT6X36 device instance, returned by [ft6x36.setup](lua://ft6x36.setup).
ft6x36_dev = {}

---Reads the active touch points.  Returns the number of points followed by
---x, y, weight and area for each point (rotation-adjusted coordinates),
---e.g. `count, x1, y1, weight1, area1 [, x2, y2, weight2, area2]`.
---@return integer count # Number of active touch points (0, 1 or 2)
---@return integer x1 # X coordinate of point 1
---@return integer y1 # Y coordinate of point 1
---@return integer weight1 # Weight of point 1
---@return integer area1 # Area of point 1
---@return integer? x2 # X coordinate of point 2
---@return integer? y2 # Y coordinate of point 2
---@return integer? weight2 # Weight of point 2
---@return integer? area2 # Area of point 2
---@nodiscard
function ft6x36_dev:positions() end

---Returns the current decoded gesture code, one of the `ft6x36.GESTURE_*` constants.
---@return integer
---@nodiscard
function ft6x36_dev:gesture() end

---Get (no arg) or set (with arg) the rotation, one of the `ft6x36.*` orientation constants.
---@param r? integer `ft6x36.PORTRAIT | ft6x36.LANDSCAPE | ft6x36.PORTRAIT_INVERTED | ft6x36.LANDSCAPE_INVERTED`
---@return integer|nil r # current rotation (0..3) when called with no argument
---@nodiscard
function ft6x36_dev:rotation(r) end

---Get (no arg) or set (with arg) the touch detection threshold (TH_GROUP).
---@param v? integer
---@return integer|nil v # current value when called with no argument
---@nodiscard
function ft6x36_dev:threshold(v) end

---Get (no arg) or set (with arg) the time in seconds before entering monitor mode.
---@param v? integer
---@return integer|nil v # current value when called with no argument
---@nodiscard
function ft6x36_dev:monitortime(v) end

---Get (no arg) or set (with arg) the report rate in active mode, in ms.
---@param v? integer
---@return integer|nil v # current value when called with no argument
---@nodiscard
function ft6x36_dev:activeperiod(v) end

---Get (no arg) or set (with arg) the report rate in monitor mode, in ms.
---@param v? integer
---@return integer|nil v # current value when called with no argument
---@nodiscard
function ft6x36_dev:monitorperiod(v) end

---Get (no arg) or set (with arg) the interrupt mode, one of the
---`ft6x36.POLLING_MODE` / `ft6x36.TRIGGER_MODE` constants.
---@param v? integer
---@return integer|nil v # current value when called with no argument
---@nodiscard
function ft6x36_dev:intmode(v) end

---Get (no arg) or set (with arg) the power mode register.
---@param v? integer
---@return integer|nil v # current value when called with no argument
---@nodiscard
function ft6x36_dev:powermode(v) end

---Reads the library version (16-bit).
---@return integer
---@nodiscard
function ft6x36_dev:libversion() end

---Reads the firmware version (8-bit).
---@return integer
---@nodiscard
function ft6x36_dev:fwversion() end

---Reads the vendor ID.
---@return integer
---@nodiscard
function ft6x36_dev:vendorid() end

---Reads the panel ID.
---@return integer
---@nodiscard
function ft6x36_dev:panelid() end

---@class ft6x36
---Rotation constants.
---@field PORTRAIT integer # Portrait orientation
---@field LANDSCAPE integer # Landscape orientation
---@field PORTRAIT_INVERTED integer # Inverted portrait orientation
---@field LANDSCAPE_INVERTED integer # Inverted landscape orientation
---Gesture constants.
---@field GESTURE_NONE integer # No gesture
---@field GESTURE_MOVE_UP integer # Move up gesture
---@field GESTURE_MOVE_LEFT integer # Move left gesture
---@field GESTURE_MOVE_DOWN integer # Move down gesture
---@field GESTURE_MOVE_RIGHT integer # Move right gesture
---@field GESTURE_ZOOM_IN integer # Zoom in gesture
---@field GESTURE_ZOOM_OUT integer # Zoom out gesture
---Interrupt mode constants.
---@field POLLING_MODE integer # Polling mode
---@field TRIGGER_MODE integer # Trigger (interrupt) mode
ft6x36 = {}

---Initialises I2C1 (SDA = GPIO39, SCL = GPIO40) and verifies the device
---responds.  width and height default to 240 and are used for rotation
---coordinate remapping.
---@param width? integer Touch surface width. Default 240.
---@param height? integer Touch surface height. Default 240.
---@return ft6x36_dev
---@nodiscard
function ft6x36.setup(width, height) end
