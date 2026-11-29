---@meta
---Lua RTOS - non-volatile storage (NVS) module definition.
---Source: lua/modules/sys/nvs.c

---Writes a value to the NVS.  The value can be an integer, a number, a
---boolean, a string or nil.  The change is committed before returning.
---@param namespace string NVS namespace
---@param key string Key to write
---@param value integer|number|boolean|string|nil Value to write
function nvs.write(namespace, key, value) end

---Reads a value from the NVS, returning it with its original Lua type
---(integer, number, boolean, string or nil).
---@param namespace string NVS namespace
---@param key string Key to read
---@param default? any Value returned when the namespace or key does not exist
---@return any
---@nodiscard
function nvs.read(namespace, key, default) end

---Returns true when the given key exists in the NVS namespace and can be
---read back.
---@param namespace string NVS namespace
---@param key string Key to check
---@return boolean
---@nodiscard
function nvs.exists(namespace, key) end

---Removes a key from the NVS.  Returns true when the key was erased.
---@param namespace string NVS namespace
---@param key string Key to remove
---@return boolean # false when the key could not be erased
---@nodiscard
function nvs.rm(namespace, key) end

---@class nvs
nvs = {}
