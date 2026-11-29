---@meta
---Lua RTOS - pack module definition.
---Source: lua/modules/sys/lpack.c

---Packs one or more values into a hex-coded string, recording each
---argument's type (integer, number, boolean, string or nil) in a header.
---@param ... integer|number|boolean|string|nil Values to pack
---@return string packed
---@nodiscard
function pack.pack(...) end

---Unpacks a string produced by [pack.pack](lua://pack.pack), returning the
---original values with their original types.
---@param packed string String produced by pack.pack
---@param first? boolean Return only the first value (plus the remaining
---packed string). Default false.
---@return any ...
---@nodiscard
function pack.unpack(packed, first) end

---@class pack
pack = {}
