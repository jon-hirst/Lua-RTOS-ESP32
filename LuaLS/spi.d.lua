---@meta
---Lua RTOS - SPI bus module definition.
---Source: lua/modules/hw/spi.c

---@class spi_ins
---An SPI device instance, returned by [spi.attach](lua://spi.attach).
spi_ins = {}

---Detaches the SPI device and releases resources.
function spi_ins:detach() end

---Selects the device (asserts CS) and prepares the write buffer.
function spi_ins:select() end

---Flushes any pending write data and deselects the device (deasserts CS).
function spi_ins:deselect() end

---Buffers data for writing to the device.  Numbers are written as one byte
---each, strings byte by byte.  Data is flushed on deselect or on a read.
---@param value integer|string Byte or bytes to write
---@param ... integer|string Additional bytes / strings to write
function spi_ins:write(value, ...) end

---Writes the given data to the device, reading the same number of bytes
---back, returned as a table of integers (1-based).
---@param value integer|string Byte or bytes to write
---@param ... integer|string Additional bytes / strings to write
---@return integer[] # Received bytes
---@nodiscard
function spi_ins:readwrite(value, ...) end

---@class spi_pinsinfo
---@field id integer # SPI unit id
---@field miso integer # MISO GPIO, or -1 if unused
---@field mosi integer # MOSI GPIO, or -1 if unused
---@field clk integer # CLK GPIO, or -1 if unused
spi_pinsinfo = {}

---@class spi
---Available SPI units.
---@field SPI0 integer # SPI unit 0
---@field SPI1 integer # SPI unit 1
---@field SPI2 integer # SPI unit 2
---@field SPI3 integer # SPI unit 3
---Bus role constants.
---@field MASTER integer # Master role (1)
---@field SLAVE integer # Slave role (0)
---Bus capability flags.
---@field WRITE integer # Device supports writes
---@field READ integer # Device supports reads
spi = {}

---Attaches an SPI device to a bus.
---@param id integer SPI unit, e.g. `spi.SPI2`
---@param is_master integer `spi.MASTER` (1) or `spi.SLAVE` (0)
---@param cs integer Chip select GPIO
---@param clock integer SPI clock in Hz
---@param data_bits integer Number of data bits
---@param spi_mode integer SPI mode (0..3)
---@param flags? integer OR of `spi.WRITE` / `spi.READ`. Default: WRITE | READ.
---@return spi_ins
---@nodiscard
function spi.attach(id, is_master, cs, clock, data_bits, spi_mode, flags) end

---Shows the current MISO / MOSI / CLK GPIOs for each SPI unit on the
---console, or returns them as a table when `true` is passed.
---@param table? boolean If true, return the information as a table.
---@return spi_pinsinfo[]
---@nodiscard
function spi.pins(table) end

---Maps the MISO, MOSI and CLK GPIOs for the given SPI unit.
---@param id integer SPI unit, e.g. `spi.SPI2`
---@param miso integer GPIO for MISO
---@param mosi integer GPIO for MOSI
---@param clk integer GPIO for CLK
function spi.setpins(id, miso, mosi, clk) end
