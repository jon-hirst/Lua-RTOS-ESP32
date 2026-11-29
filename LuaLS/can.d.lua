---@meta
---Lua RTOS - CAN (TWAI) bus module definition.
---Source: lua/modules/hw/can.c

---@class can_stats
---CAN bus status info, returned when [can.stats](lua://can.stats) is called with true.
---@field state integer # TWAI controller state
---@field msgs_to_tx integer # Number of messages waiting for transmission
---@field msgs_to_rx integer # Number of messages waiting for reception
---@field tx_error_counter integer # Transmit error counter
---@field rx_error_counter integer # Receive error counter
---@field tx_failed_count integer # Failed transmissions count
---@field rx_missed_count integer # Missed received messages count
---@field arb_lost_count integer # Arbitration lost count
---@field bus_error_count integer # Bus error count
can_stats = {}

---@class can
---Message identifier types.
---@field STD integer # Standard (11 bit) identifier
---@field EXT integer # Extended (29 bit) identifier

---Available CAN units.
---@field CAN0 integer # CAN bus unit 0
can = {}

---Attaches the CAN bus at the given unit and speed.
---@param unit integer CAN unit. Use the `can.CAN0` constant.
---@param speed integer CAN bus speed in bps, e.g. 500000
---@param rx_size? integer Reception queue size. Default 200.
function can.attach(unit, speed, rx_size) end

---Sends a message over the CAN bus.
---@param unit integer CAN unit, e.g. `can.CAN0`
---@param msg_id integer Message identifier
---@param msg_id_type integer `can.STD` (standard, 11 bit) or `can.EXT` (extended, 29 bit)
---@param len integer Number of data bytes in the message (max 8)
---@param data string Packet data, up to 8 bytes
function can.send(unit, msg_id, msg_id_type, len, data) end

---Adds a filter that accepts messages with identifier in the range fromId..toId.
---@param unit integer CAN unit, e.g. `can.CAN0`
---@param fromId integer Minimum identifier accepted
---@param toId integer Maximum identifier accepted
function can.addfilter(unit, fromId, toId) end

---Removes a previously added filter.
---@param unit integer CAN unit, e.g. `can.CAN0`
---@param fromId integer Minimum identifier
---@param toId integer Maximum identifier
function can.removefilter(unit, fromId, toId) end

---Receives a message from the CAN bus, blocking until a message is available
---or the timeout (in ms) expires.
---@param unit integer CAN unit, e.g. `can.CAN0`
---@param timeout? integer Timeout in ms. Default: wait forever.
---@return integer msg_id # Message identifier
---@return integer msg_id_type # `can.STD` or `can.EXT`
---@return integer len # Number of data bytes (max 8)
---@return string data # Message data
---@nodiscard
function can.receive(unit, timeout) end

---Dumps all received messages to the console, until the process is interrupted (SIGINT).
---@param unit integer CAN unit, e.g. `can.CAN0`
function can.dump(unit) end

---Shows the CAN bus status.  Called with no argument the result is printed on
---the console; called with `true` it is returned as a table.
---@param table? boolean If true, return the status as a table instead of printing it.
---@return can_stats|nil
---@nodiscard
function can.stats(table) end
