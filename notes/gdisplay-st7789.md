# How `gdisplay` interacts with the ST7789 driver

## Layer stack

The Lua display stack is four layers, with two glue points between the gdisplay core and the ST7789 driver: the `gdisplay_caps_t` struct and the `gdisplay_ll_*` SPI helpers.

1. **Lua bindings** — `lua/modules/hw/gdisplay.c`: parses Lua args (chipset, orientation, points, colors) and calls the generic API in `gdisplay/gdisplay.c`. It knows nothing about chipsets.
2. **Generic display core** — `gdisplay/gdisplay.c`: drawing primitives, fonts, clip windows, coordinate transformations, and the optional full-size frame buffer (`buffer`). It knows chipsets only through a static table (`gdisplay/gdisplay.c:82-95`) that maps a chipset ID to one init function, e.g. `{CHIPSET_ST7789, st7789_init}`.
3. **Low-level hardware layer** — `sys/drivers/dgdisplay.c`: implements the `gdisplay_ll_*` functions (`gdisplay_ll_command`, `gdisplay_ll_data`, `gdisplay_ll_data32`, `gdisplay_ll_command_list`, `gdisplay_ll_update`, buffer management). All SPI/DC-pin transfers funnel through here.
4. **Chipset driver** — `sys/drivers/st7789.c`: chipset-specific registers and timing. It never talks to SPI directly; it uses the `gdisplay_ll_*` functions from layer 3.

## Point 1: `gdisplay_caps_t` (driver → core, function pointers + capabilities)

At init, `gdisplay_init(chipset, ...)` looks up the table and calls `st7789_init` (`gdisplay/gdisplay.c:267`). The driver then *publishes itself* by filling in the shared `caps` struct (`sys/drivers/st7789.c:133-150`):

- `caps->addr_window = st7789_addr_window` — sets CASET/RASET window
- `caps->on / off / invert / orientation` — control callbacks
- `caps->bytes_per_pixel = 2`, `phys_width/height` = 240×240, `interface = GDisplaySPIInterface`

Everything upstream reads geometry and behavior from `caps` via `gdisplay_ll_get_caps()` — there are no direct calls from the core into st7789.c other than the one registered `init`.

## Point 2: `gdisplay_ll_*` (core → driver's transport)

Conversely, st7789.c never touches the SPI peripheral itself. `st7789_init` does:

1. `spi_setup(...)` through the common SPI driver (`sys/drivers/st7789.c:153-157`)
2. `st7789_reset()` — hardware SWRESET + reset GPIO
3. `gdisplay_ll_command_list(ST7789_init_cmds)` — `sys/drivers/dgdisplay.c:112` walks the encoded command table (`SWRESET → SLPOUT → COLMOD 16-bit → MADCTL → CASET/RASET default windows → INVON → gamma/porch/power → NORON → DISPON → RAMWR`), each command going out as `gdisplay_ll_command` (DC=0, one SPI byte) + `gdisplay_ll_data` (DC=1, N bytes)
4. `st7789_set_orientation()` — writes MADCTL and fixes up `caps->width/height/xstart/ystart`
5. `gdisplay_ll_allocate_buffer(ST7789_BUFFER)` — allocates the 2880-pixel transfer buffer, then `st7789_clear()`

## Runtime data path (e.g. `gdisplay.write({CENTER, CENTER}, "22:31")`)

```
Lua gdisplay.write            (lua/modules/hw/gdisplay.c:947)
  → gdisplay_print            (gdisplay/fonts/font.c)  — CENTER/LASTX resolution, glyph rasterization
    → gdisplay_set_pixel      (gdisplay/gdisplay.c)
      → gdisplay_ll_set_pixel (sys/drivers/dgdisplay.c:278)
          - swaps color to big-endian RGB565 and writes into `buff`
          - maintains a bounding box (buff_x0..y1) as pixels are written
          - when the write pattern breaks stride or the buffer fills
            (ST7789_BUFFER = 2880 px), calls gdisplay_ll_update
      → gdisplay_ll_update    (sys/drivers/dgdisplay.c:175)
          - caps.addr_window(...)      → st7789_addr_window: CASET/RASET + RAMWR,
                                         adding caps->xstart/ystart offsets (st7789.c:204-235)
          - spi_ll_bulk_write16(...)   → pushes the buffer over SPI
```

The small transfer buffer exists to batch scattered pixel writes into long SPI transfers; the flush policy is written in the header comment (`sys/drivers/st7789.h`: flush every 2880 pixels).

## Buffered mode

(Enabled by the 3rd arg to `gdisplay.attach`/`init`, and mandatory for monochrome PCD8544.) A full-screen framebuffer is allocated in `gdisplay/gdisplay.c:272-291`; drawing goes into it, and `gdisplay_update()` (`gdisplay/gdisplay.c:136`) later pushes just the dirty bounding box through the same `gdisplay_ll_update` path.

## Colors

The whole core works in packed 18-bit RGB; `st7789_color` (`sys/drivers/st7789.c:300-314`) is the conversion point to RGB565 before bytes go on the wire.

## Note

The ST7789's own LCD controller (ESP-IDF's `esp_lcd`) appears under `build/esp-idf/esp_lcd`, but this codebase doesn't use it — the driver in `sys/drivers/st7789.c` bit-bangs the protocol through the project's own `spi_ll_*` layer instead.
