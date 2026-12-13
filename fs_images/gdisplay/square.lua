--[[
  Draw a square in the centre of the LCD screen.

  The square is 20% of the width of the screen. It has a border
  2 pixels wide and its centre is filled, both in red.

  Usage:
    dofile("square.lua")        -- from SPIFFS / embedded FS
    dofile("/sd/square.lua")    -- from SD card
--]]

local BORDER = 2   -- border width in pixels

-- Initialise the display (only if not already initialised)
if gdisplay.gettype() < 0 then
  gdisplay.init(gdisplay.ST7789, gdisplay.PORTRAIT)
  gdisplay.on()
  gdisplay.clear(gdisplay.YELLOW)
  if gdisplay.gettype() < 0 then
    print("LCD not initialized")
    return
  end
end

local W, H = gdisplay.getscreensize()

-- Square side: 20% of the screen width
local size = (W * 20) // 100

-- Centre the square on the screen
local x = (W - size) // 2
local y = (H - size) // 2

-- Draw the border: four 2-pixel-wide blue edges
gdisplay.rect(x, y, size, BORDER, gdisplay.BLUE, gdisplay.BLUE)                     -- top
gdisplay.rect(x, y + size - BORDER, size, BORDER, gdisplay.BLUE, gdisplay.BLUE)     -- bottom
gdisplay.rect(x, y + BORDER, BORDER, size - 2 * BORDER, gdisplay.BLUE, gdisplay.BLUE)               -- left
gdisplay.rect(x + size - BORDER, y + BORDER, BORDER, size - 2 * BORDER, gdisplay.BLUE, gdisplay.BLUE) -- right

-- Fill the centre red
gdisplay.rect(x + BORDER, y + BORDER, size - 2 * BORDER, size - 2 * BORDER, gdisplay.RED, gdisplay.RED)

print(string.format("Square: %dx%d at (%d,%d), %d px border, screen %dx%d",
      size, size, x, y, BORDER, W, H))
