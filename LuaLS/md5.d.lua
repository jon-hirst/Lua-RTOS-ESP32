---@meta
---Lua RTOS - MD5 hash module definition.
---Source: lua/modules/sys/md5.c

---Computes the MD5 digest of a string, returned as a 32-character lowercase
---hex string.
---@param s string Data to hash
---@return string digest # Lowercase hex string
---@nodiscard
function md5.string(s) end

---Computes the MD5 digest of a file, returned as a 32-character lowercase
---hex string.
---@param path string Path to the file to hash
---@return string digest # Lowercase hex string
---@nodiscard
function md5.file(path) end

---@class md5
md5 = {}
