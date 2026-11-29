---@meta
---Lua RTOS - graphic display module definition.
---Source: lua/modules/hw/gdisplay.c
---
---Unless stated otherwise, every function that takes a point accepts either
---the pair `(x, y)` as two numbers or a single `{x, y}` table, and every
---function that takes a color accepts either a packed color integer or a
---`{r, g, b}` table.

---@class gdisplay
---QR code segment mode constants (for table-of-segments encoding).
---@field MODE_NUMERIC integer # Numeric mode (0-9)
---@field MODE_ALPHANUM integer # Alphanumeric mode
---@field MODE_BYTE integer # 8-bit byte mode
---@field MODE_ECI integer # ECI (extended character interpretation) mode

---QR code error correction level constants.
---@field ECC_LOW integer # ~7% error correction
---@field ECC_MEDIUM integer # ~15% error correction
---@field ECC_QUARTILE integer # ~25% error correction
---@field ECC_HIGH integer # ~30% error correction

---Display chipsets.
---@field ST7735 integer
---@field ST7735B integer
---@field ST7735G integer
---@field ST7735_18 integer
---@field ST7735B_18 integer
---@field ST7735G_18 integer
---@field ST7735G_144 integer
---@field ST7735_096 integer
---@field ST7789 integer
---@field ILI9341 integer
---@field PCD8544 integer
---@field SSD1306_128_32 integer
---@field SSD1306_128_64 integer
---@field SSD1306_96_16 integer

---Builtin fonts.
---@field FONT_DEFAULT integer
---@field FONT_DEJAVU18 integer
---@field FONT_DEJAVU24 integer
---@field FONT_UBUNTU16 integer
---@field FONT_COMIC24 integer
---@field FONT_TOONEY32 integer
---@field FONT_MINYA24 integer
---@field FONT_7SEG integer
---@field FONT_LCD integer

---Basic colors.
---@field BLACK integer
---@field NAVY integer
---@field DARKGREEN integer
---@field DARKCYAN integer
---@field MAROON integer
---@field PURPLE integer
---@field OLIVE integer
---@field LIGHTGREY integer
---@field DARKGREY integer
---@field BLUE integer
---@field GREEN integer
---@field CYAN integer
---@field RED integer
---@field MAGENTA integer
---@field YELLOW integer
---@field WHITE integer
---@field ORANGE integer
---@field GREENYELLOW integer
---@field PINK integer

---Text alignment / coordinate special values.
---@field CENTER integer # Centre alignment
---@field RIGHT integer # Right alignment
---@field BOTTOM integer # Bottom alignment
---@field LASTX integer # Last used X coordinate
---@field LASTY integer # Last used Y coordinate

---Orientation constants.
---@field PORTRAIT integer # Portrait orientation
---@field PORTRAIT_FLIP integer # Portrait orientation flipped
---@field LANDSCAPE integer # Landscape orientation
---@field LANDSCAPE_FLIP integer # Landscape orientation flipped
gdisplay = {}

---Initialises the graphic display for the given chipset.
---@param chipset integer Display chipset, one of the `gdisplay.ST*` / `gdisplay.ILI9341` / `gdisplay.PCD8544` / `gdisplay.SSD1306_*` constants
---@param orient? integer Display orientation. Default `gdisplay.LANDSCAPE`.
---@param buffered? boolean If true, use a framebuffer. Default false.
---@param address? integer For SSD1306 chipsets: I2C address.
function gdisplay.init(chipset, orient, buffered, address) end

---Alias of [gdisplay.init](lua://gdisplay.init).
---@param chipset integer Display chipset
---@param orient? integer Display orientation
---@param buffered? boolean Use a framebuffer
---@param address? integer I2C address (SSD1306)
function gdisplay.attach(chipset, orient, buffered, address) end

---Sets the default font.
---@param font integer|string Builtin font, one of the `gdisplay.FONT_*` constants, or the path of a user font file (string)
function gdisplay.setfont(font) end

---Locks the display for exclusive access from the current task.
function gdisplay.lock() end

---Unlocks the display.
function gdisplay.unlock() end

---Converts an RGB colour into a packed display color value.
---@param r integer Red component, 0..255
---@param g integer Green component, 0..255
---@param b integer Blue component, 0..255
---@return integer color
---@nodiscard
function gdisplay.rgb(r, g, b) end

---Clears the screen and resets the default colors.
---@param color? integer|integer[] Background color. Default `gdisplay.BLACK`.
function gdisplay.clear(color) end

---Sets the foreground color.
---@param color integer|integer[]
function gdisplay.setforeground(color) end

---Sets the background color.
---@param color integer|integer[]
function gdisplay.setbackground(color) end

---Sets the stroke color.
---@param color integer|integer[]
function gdisplay.setstroke(color) end

---Sets both the foreground and the stroke color.
---@param color integer|integer[]
function gdisplay.setcolor(color) end

---Turns the display on.
function gdisplay.on() end

---Turns the display off.
function gdisplay.off() end

---Returns the screen size.
---@return integer width
---@return integer height
---@nodiscard
function gdisplay.getscreensize() end

---Returns the current font cell size.
---@return integer width
---@return integer height
---@nodiscard
function gdisplay.getfontsize() end

---Returns the current font height.
---@return integer
---@nodiscard
function gdisplay.getfontheight() end

---Returns the current font width.
---@return integer
---@nodiscard
function gdisplay.getfontwidtht() end

---Returns the display type.
---@return integer
---@nodiscard
function gdisplay.gettype() end

---Sets the rotation of the contents.
---@param rotation integer Rotation
function gdisplay.setrot(rotation) end

---Sets the display orientation.
---@param orientation integer One of the `gdisplay.PORTRAIT` / `gdisplay.LANDSCAPE` (and flip) constants
function gdisplay.setorient(orientation) end

---Sets color transparency.
---@param transp boolean
function gdisplay.settransp(transp) end

---Sets or unsets text wrapping.
---@param wrap boolean
function gdisplay.setwrap(wrap) end

---Forces fixed-size output in text printing.
---@param fixed boolean
function gdisplay.setfixed(fixed) end

---Sets the angle offset used by [gdisplay.linebyangle](lua://gdisplay.linebyangle).
---@param angle number
function gdisplay.setangleoffset(angle) end

---Returns the current angle offset.
---@return number
---@nodiscard
function gdisplay.getangleoffset() end

---Sets the clip window.
---@param x0 integer Left X
---@param y0 integer Top Y
---@param x1 integer Right X
---@param y1 integer Bottom Y
function gdisplay.setclipwin(x0, y0, x1, y1) end

---Resets the clip window to the full screen.
function gdisplay.resetclipwin() end

---Returns the current clip window.
---@return integer x0
---@return integer y0
---@return integer x1
---@return integer y1
---@nodiscard
function gdisplay.getclipwin() end

---Inverts the display colors.
---@param invert boolean
function gdisplay.invert(invert) end

---Writes a pixel.
---@param x integer X coordinate
---@param y integer Y coordinate
---@param color? integer|integer[] Pixel color. Default: current stroke color.
function gdisplay.putpixel(x, y, color) end

---Alias of [gdisplay.putpixel](lua://gdisplay.putpixel).
---@param x integer
---@param y integer
---@param color? integer|integer[]
function gdisplay.setpixel(x, y, color) end

---Reads the color of a pixel.
---@param x integer X coordinate
---@param y integer Y coordinate
---@return integer color
---@nodiscard
function gdisplay.getpixel(x, y) end

---Not implemented; returns nil.
---@return nil
---@nodiscard
function gdisplay.getline() end

---Draws a line.
---@param x0 integer Start X
---@param y0 integer Start Y
---@param x1 integer End X
---@param y1 integer End Y
---@param color? integer|integer[] Line color. Default: current stroke color.
function gdisplay.line(x0, y0, x1, y1, color) end

---Draws a line by angle.
---@param x0 integer Start X
---@param y0 integer Start Y
---@param length number Line length
---@param angle number Angle in degrees
---@param color? integer|integer[] Line color. Default: current stroke color.
---@param start? number Where the line starts, as a distance from the start point. Default 0.
function gdisplay.linebyangle(x0, y0, length, angle, color, start) end

---Draws a rectangle.  With a fill color given, draws a filled rectangle.
---@param x integer Start X
---@param y integer Start Y
---@param w number Width
---@param h number Height
---@param stroke? integer|integer[] Border color. Default: current stroke color.
---@param fill? integer|integer[] If given, the rectangle is filled with this color.
function gdisplay.rect(x, y, w, h, stroke, fill) end

---Draws a rounded rectangle.  With a fill color given, draws a filled rounded rectangle.
---@param x integer Start X
---@param y integer Start Y
---@param w number Width
---@param h number Height
---@param r number Corner radius
---@param stroke? integer|integer[] Border color. Default: current stroke color.
---@param fill? integer|integer[] If given, the rectangle is filled with this color.
function gdisplay.roundrect(x, y, w, h, r, stroke, fill) end

---Draws a circle.  With a fill color given, draws a filled circle.
---@param x integer Centre X
---@param y integer Centre Y
---@param r number Radius
---@param stroke? integer|integer[] Border color. Default: current stroke color.
---@param fill? integer|integer[] If given, the circle is filled with this color.
function gdisplay.circle(x, y, r, stroke, fill) end

---Draws an ellipse.  With a fill color given, draws a filled ellipse.
---@param x integer Centre X
---@param y integer Centre Y
---@param rx integer X radius
---@param ry integer Y radius
---@param stroke? integer|integer[] Border color. Default: current stroke color.
---@param fill? integer|integer[] If given, the ellipse is filled with this color.
---@param opt? integer Quarter-draw options mask (default 15, all quarters)
function gdisplay.ellipse(x, y, rx, ry, stroke, fill, opt) end

---Draws an arc.  With a fill color given, draws a filled arc.
---@param x integer Centre X
---@param y integer Centre Y
---@param r integer Radius
---@param th integer Stroke thickness
---@param start number Start angle in degrees
---@param end_ number End angle in degrees
---@param stroke? integer|integer[] Border color. Default: current stroke color.
---@param fill? integer|integer[] If given, the arc is filled with this color.
function gdisplay.arc(x, y, r, th, start, end_, stroke, fill) end

---Draws a polygon.  With a fill color given, draws a filled polygon.
---@param x integer Centre X
---@param y integer Centre Y
---@param sides integer Number of sides
---@param r integer Radius
---@param rot number Rotation in degrees
---@param stroke? integer|integer[] Border color. Default: current stroke color.
---@param fill? integer|integer[] If given, the polygon is filled with this color.
function gdisplay.poly(x, y, sides, r, rot, stroke, fill) end

---Draws a star.  With a fill color given, draws a filled star.
---@param x integer Centre X
---@param y integer Centre Y
---@param r number Outer radius
---@param factor number Inner radius factor
---@param stroke? integer|integer[] Border color. Default: current stroke color.
---@param fill? integer|integer[] If given, the star is filled with this color.
function gdisplay.star(x, y, r, factor, stroke, fill) end

---Draws a triangle.  With a fill color given, draws a filled triangle.
---@param x0 integer X of the first vertex
---@param y0 integer Y of the first vertex
---@param x1 integer X of the second vertex
---@param y1 integer Y of the second vertex
---@param x2 integer X of the third vertex
---@param y2 integer Y of the third vertex
---@param stroke? integer|integer[] Border color. Default: current stroke color.
---@param fill? integer|integer[] If given, the triangle is filled with this color.
function gdisplay.triangle(x0, y0, x1, y1, x2, y2, stroke, fill) end

---Writes text, an integer or a formatted float on the display.
---A float value is given as a `{number, decimals}` table.
---@param x integer X coordinate
---@param y integer Y coordinate
---@param text string|integer|number[] Text to write: a string, an integer, or a `{float, decimals}` table
---@param foreground? integer|integer[] Foreground color. Default: current foreground color.
---@param background? integer|integer[] Background color. Default: current background color.
function gdisplay.write(x, y, text, foreground, background) end

---Writes a string and returns the position and size of the rendered string,
---or nil if the string does not fit.
---@param x integer X coordinate
---@param y integer Y coordinate
---@param text string Text to write
---@return integer px
---@return integer py
---@return integer pw
---@return integer ph
---@nodiscard
function gdisplay.stringpos(x, y, text) end

---Draws an image (BMP or JPG) from a file.
---@param x integer X coordinate
---@param y integer Y coordinate
---@param fname string File path of the image
---@param max_scale? integer For JPG images: maximum scale factor. Default 0 (use native scale).
function gdisplay.image(x, y, fname, max_scale) end

---Draws a QR code.
---@param x integer X coordinate of the top-left corner
---@param y integer Y coordinate of the top-left corner
---@param text string|number[] Text to encode, or a table of `{mode = gdisplay.MODE_*, text = "..."}` segments
---@param ecc? integer Error correction level, one of the `gdisplay.ECC_*` constants. Default `gdisplay.ECC_LOW`.
---@param multi? integer Scale of the QR code (>1 enlarges). Default 1.
---@param foreground? integer|integer[] Foreground color. Default: current foreground color.
---@param background? integer|integer[] Background color. Default: current background color.
function gdisplay.qrcode(x, y, text, ecc, multi, foreground, background) end

---Converts an HSB color into a packed display color value.
---@param hue number Hue, degrees
---@param sat number Saturation, 0..1
---@param bri number Brightness, 0..1
---@return integer color
---@nodiscard
function gdisplay.hsb2rgb(hue, sat, bri) end

---Not implemented, does nothing.
function gdisplay.setbrightness() end

---Reads the touch panel, touch-adjusted coordinates.
---@return integer z # Pressure / presence
---@return integer x # X coordinate
---@return integer y # Y coordinate
---@nodiscard
function gdisplay.gettouch() end

---Reads the touch panel, raw coordinates.
---@return integer z # Pressure / presence
---@return integer x # Raw X coordinate
---@return integer y # Raw Y coordinate
---@nodiscard
function gdisplay.getrawtouch() end

---Sets the touch panel calibration adjust.
---@param x integer Calibration adjust for X
---@param y integer Calibration adjust for Y
function gdisplay.setcal(x, y) end
