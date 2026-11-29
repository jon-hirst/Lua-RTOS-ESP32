---@meta
---Lua RTOS - CRC module definition.
---Source: lua/modules/sys/crc.c

---Computes the little-endian CRC-8 of a string, seeding the calculation
---with the given initial value.
---@param s string Data to hash
---@param crc? integer Initial CRC value. Default 0xFF.
---@return integer crc
---@nodiscard
function crc.crc8(s, crc) end

---Computes the little-endian CRC-16 of a string, seeding the calculation
---with the given initial value.
---@param s string Data to hash
---@param crc? integer Initial CRC value. Default 0xFFFF.
---@return integer crc
---@nodiscard
function crc.crc16(s, crc) end

---Computes the little-endian CRC-32 of a string, seeding the calculation
---with the given initial value.
---@param s string Data to hash
---@param crc? integer Initial CRC value. Default 0xFFFFFFFF.
---@return integer crc
---@nodiscard
function crc.crc32(s, crc) end

---@class crc
crc = {}
