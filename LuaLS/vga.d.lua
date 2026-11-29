---@meta
---Lua RTOS - VGA display module definition (FabGL based).
---Source: lua/modules/hw/FabGL.c

---@class vga
---Colour constants (fabgl Color enum).
---@field Black integer # Black (0)
---@field Red integer # Red (1)
---@field Green integer # Green (2)
---@field Yellow integer # Yellow (3)
---@field Blue integer # Blue (4)
---@field Magenta integer # Magenta (5)
---@field Cyan integer # Cyan (6)
---@field White integer # White (7)
---@field BrightBlack integer # Bright black (8)
---@field BrightRed integer # Bright red (9)
---@field BrightGreen integer # Bright green (10)
---@field BrightYellow integer # Bright yellow (11)
---@field BrightBlue integer # Bright blue (12)
---@field BrightMagenta integer # Bright magenta (13)
---@field BrightCyan integer # Bright cyan (14)
---@field BrightWhite integer # Bright white (15)
---Font id constants for [vga.selectFont](lua://vga.selectFont).
---@field FONT_4x6 integer # 4x6 font (0)
---@field FONT_6x8 integer # 6x8 font (1)
---@field FONT_8x8 integer # 8x8 font (2)
---@field FONT_8x9 integer # 8x9 font (3)
---@field FONT_8x14 integer # 8x14 font (4)
---@field FONT_8x16 integer # 8x16 font (5)
vga = {}

---Starts the VGA output.  Either 5 GPIOs for 8-colour output (red, green,
---blue, horizontal sync, vertical sync) or 8 GPIOs for 64-colour output
---(R2 R1, G2 G1, B2 B1, horizontal sync, vertical sync).
---Must be called before any other [vga](lua://vga) function.
---@param red integer Red channel GPIO(s), or lower bit GPIO for 64-colour
---@param green integer Green channel GPIO(s), or lower bit GPIO for 64-colour
---@param blue integer Blue channel GPIO(s), or lower bit GPIO for 64-colour
---@param hsync integer Horizontal sync GPIO
---@param vsync integer Vertical sync GPIO
---@param red_hi? integer Upper red bit GPIO (64-colour form, 8 arguments total)
---@param green_hi? integer Upper green bit GPIO (64-colour form)
---@param blue_hi? integer Upper blue bit GPIO (64-colour form)
function vga.begin(red, green, blue, hsync, vsync, red_hi, green_hi, blue_hi) end

---Sets the display resolution using a FabGL modeline string, optionally
---setting the viewport size and double buffering.
---@param modeline string FabGL modeline, e.g. `"640x350@70"` or a full modeline string
---@param viewPortWidth? integer Viewport width in pixels. Default -1 (use modeline width).
---@param viewPortHeight? integer Viewport height in pixels. Default -1 (use modeline height).
---@param doubleBuffer? boolean Enable double buffering. Default false.
function vga.setResolution(modeline, viewPortWidth, viewPortHeight, doubleBuffer) end

---Stops VGA output.
function vga.done() end

---Returns the canvas width in pixels.
---@return integer width
---@nodiscard
function vga.width() end

---Returns the canvas height in pixels.
---@return integer height
---@nodiscard
function vga.height() end

---Sets the pen (outline) colour, either from an RGB triple or from a
---colour constant such as [vga.Red](lua://vga.Red).
---@param r_or_color integer Red component (0..255), or a colour constant
---@param g? integer Green component (0..255)
---@param b? integer Blue component (0..255)
function vga.setPenColor(r_or_color, g, b) end

---Sets the brush (fill) colour, either from an RGB triple or from a
---colour constant such as [vga.Blue](lua://vga.Blue).
---@param r_or_color integer Red component (0..255), or a colour constant
---@param g? integer Green component (0..255)
---@param b? integer Blue component (0..255)
function vga.setBrushColor(r_or_color, g, b) end

---Sets the pen width for lines and outlines.
---@param w integer Pen width in pixels
function vga.setPenWidth(w) end

---Sets the scrolling region used by [vga.scroll](lua://vga.scroll).
---@param x1 integer Left coordinate
---@param y1 integer Top coordinate
---@param x2 integer Right coordinate
---@param y2 integer Bottom coordinate
function vga.setScrollingRegion(x1, y1, x2, y2) end

---Clears the canvas with the brush colour.
function vga.clear() end

---Sets a pixel to the pen colour.
---@param x integer X coordinate
---@param y integer Y coordinate
function vga.setPixel(x, y) end

---Returns the colour of a pixel as the red, green, blue components.
---@param x integer X coordinate
---@param y integer Y coordinate
---@return integer r
---@return integer g
---@return integer b
---@nodiscard
function vga.getPixel(x, y) end

---Moves the drawing cursor, used by [vga.lineTo](lua://vga.lineTo).
---@param x integer X coordinate
---@param y integer Y coordinate
function vga.moveTo(x, y) end

---Draws a line from the cursor position (see [vga.moveTo](lua://vga.moveTo))
---to the given point and moves the cursor there.
---@param x integer X coordinate
---@param y integer Y coordinate
function vga.lineTo(x, y) end

---Draws a line between two points.
---@param x1 integer Start X coordinate
---@param y1 integer Start Y coordinate
---@param x2 integer End X coordinate
---@param y2 integer End Y coordinate
function vga.drawLine(x1, y1, x2, y2) end

---Draws a rectangle outline.
---@param x1 integer Left coordinate
---@param y1 integer Top coordinate
---@param x2 integer Right coordinate
---@param y2 integer Bottom coordinate
function vga.drawRect(x1, y1, x2, y2) end

---Draws a filled rectangle.
---@param x1 integer Left coordinate
---@param y1 integer Top coordinate
---@param x2 integer Right coordinate
---@param y2 integer Bottom coordinate
function vga.fillRect(x1, y1, x2, y2) end

---Draws an ellipse outline inscribed in the rectangle.
---@param x1 integer Left coordinate
---@param y1 integer Top coordinate
---@param x2 integer Right coordinate
---@param y2 integer Bottom coordinate
function vga.drawEllipse(x1, y1, x2, y2) end

---Draws a filled ellipse inscribed in the rectangle.
---@param x1 integer Left coordinate
---@param y1 integer Top coordinate
---@param x2 integer Right coordinate
---@param y2 integer Bottom coordinate
function vga.fillEllipse(x1, y1, x2, y2) end

---Selects the font used by [vga.drawText](lua://vga.drawText) and
---[vga.textWidth](lua://vga.textWidth).
---@param font_id integer Font constant, one of `vga.FONT_4x6` .. `vga.FONT_8x16`
function vga.selectFont(font_id) end

---Draws text at the given position using the selected font.
---@param x integer X coordinate
---@param y integer Y coordinate
---@param text string Text to draw
---@param wrap? boolean Wrap within the scrolling region. Default false.
function vga.drawText(x, y, text, wrap) end

---Returns the width in pixels of the given text with the selected font.
---@param text string Text to measure
---@return integer width
---@nodiscard
function vga.textWidth(text) end

---Scrolls the scrolling region up by the given pixel counts.
---@param dx integer Scroll amount in x
---@param dy integer Scroll amount in y
function vga.scroll(dx, dy) end

---Copies a rectangular region.
---@param x1 integer Source left coordinate
---@param y1 integer Source top coordinate
---@param x2 integer Source right coordinate
---@param y2 integer Source bottom coordinate
---@param xd integer Destination X coordinate
---@param yd integer Destination Y coordinate
function vga.copyRect(x1, y1, x2, y2, xd, yd) end

---Waits until the drawing queue is processed.  By default waits for the
---next vertical blanking interval; pass false to not wait for vsync.
---@param vsync? boolean Wait for vertical sync. Default true.
function vga.waitCompletion(vsync) end

---Swaps the front and back buffers when double buffering is enabled.
function vga.swapBuffers() end
