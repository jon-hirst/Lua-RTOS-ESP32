---@meta
---Lua RTOS - UART bus module definition.
---Source: lua/modules/hw/uart.c

---@class uart
---UART bus module.
---Available UART units.
---@field UART0 integer # UART unit 0 (usually the console)
---@field UART1 integer # UART unit 1
---@field UART2 integer # UART unit 2
---Parity constants.
---@field PARNONE integer # No parity (0)
---@field PAREVEN integer # Even parity (1)
---@field PARODD integer # Odd parity (2)
---Stop bits constants.
---@field STOPHALF integer # 1.5 stop bits (0)
---@field STOP1 integer # 1 stop bit (1)
---@field STOP2 integer # 2 stop bits (2)
---@field CONSOLE integer # The console UART unit
uart = {}

---Sets up a UART.  Alias kept for compatibility; prefer
---[uart.attach](lua://uart.attach).
---@deprecated
---@param id integer UART unit, e.g. `uart.UART1`
---@param bauds integer Speed in bauds, e.g. 115200
---@param databits integer Number of data bits (5..8)
---@param parity integer One of `uart.PARNONE`, `uart.PAREVEN`, `uart.PARODD`
---@param stop_bits integer One of `uart.STOPHALF`, `uart.STOP1`, `uart.STOP2`
---@param buffer? integer Buffer size. Default 1024.
---@param flags? integer OR of write (1) / read (2). Default: write | read (3).
---@return integer|nil # Real bauds configured
---@nodiscard
function uart.setup(id, bauds, databits, parity, stop_bits, buffer, flags) end

---Sets up a UART.
---@param id integer UART unit, e.g. `uart.UART1`
---@param bauds integer Speed in bauds, e.g. 115200
---@param databits integer Number of data bits (5..8)
---@param parity integer One of `uart.PARNONE`, `uart.PAREVEN`, `uart.PARODD`
---@param stop_bits integer One of `uart.STOPHALF`, `uart.STOP1`, `uart.STOP2`
---@param buffer? integer Buffer size. Default 1024.
---@param flags? integer OR of write (1) / read (2). Default: write | read (3).
---@return integer|nil # Real bauds configured
---@nodiscard
function uart.attach(id, bauds, databits, parity, stop_bits, buffer, flags) end

---Shows the current RX / TX GPIOs for each UART on the console, or returns
---them as a table when `true` is passed.
---@param table? boolean If true, return the information as a table.
---@nodiscard
function uart.pins(table) end

---Maps the RX and TX GPIOs for the given UART.
---@param id integer UART unit, e.g. `uart.UART1`
---@param rx integer GPIO for RX
---@param tx integer GPIO for TX
function uart.setpins(id, rx, tx) end

---Writes data to the UART.  Numbers are written as one byte each, strings
---byte by byte.
---@param id integer UART unit
---@param value integer|string Byte to write (0..255), or string
---@param ... integer|string Additional bytes / strings to write
function uart.write(id, value, ...) end

---Reads from the UART.
---`"*l"` reads a line (until \\n), `"*el"` reads a line including the trailing \\n,
---and `"*c"` reads a single byte.
---With the default timeout, blocks until the read completes.
---@param id integer UART unit
---@param format string One of `"*l"`, `"*el"`, `"*c"`
---@param timeout? integer Timeout in milliseconds. Default: infinite.
---@return string|integer|nil # Line / byte read, or nil on timeout
---@nodiscard
function uart.read(id, format, timeout) end

---Discards any pending data in the UART buffer.
---@param id integer UART unit
function uart.consume(id) end

---Locks the UART, making it private to the calling task.
---@param id integer UART unit
function uart.lock(id) end

---Unlocks the UART.
---@param id integer UART unit
function uart.unlock(id) end
