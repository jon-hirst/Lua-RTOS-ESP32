---@meta
---Lua RTOS - cjson module definition (lua-cjson).
---Source: lua/modules/lua-cjson/lua_cjson.c

---@class cjson_inst
---A cjson module instance with its own configuration, returned by
---[cjson.new](lua://cjson.new) or [cjson.safe.new](lua://cjson.safe.new).
cjson_inst = {}


---Encodes a Lua value to a JSON string.  Tables become arrays when all
---positive integer keys are 1..n consecutive, objects otherwise.
---@param value any Lua value to encode
---@return string json
---@nodiscard
function cjson_inst.encode(value) end

---Decodes a JSON string to a Lua value.  JSON `null` decodes to
---[cjson.null](lua://cjson.null), `true` / `false` to booleans.
---@param json string JSON text to decode
---@return any
---@nodiscard
function cjson_inst.decode(json) end

---Configures sparse array handling when encoding.  Each option is get/set:
---calling with a value sets it (returning the previous value).
---@param convert? boolean Convert very sparse arrays to objects. Default false.
---@param ratio? integer Sparse ratio (array-size / max-index gap) triggering conversion, 0..INT_MAX. Default 2.
---@param safe? integer Ratio before an error is raised instead of converting, 0..INT_MAX. Default 10.
---@return boolean convert
---@return integer ratio
---@return integer safe
---@nodiscard
function cjson_inst.encode_sparse_array(convert, ratio, safe) end

---Sets or gets the maximum nesting depth allowed when encoding.
---@param depth? integer New maximum depth (1..INT_MAX). Default 1000.
---@return integer # Previous depth when setting, current depth when getting
---@nodiscard
function cjson_inst.encode_max_depth(depth) end

---Sets or gets the maximum nesting depth allowed when decoding.
---@param depth? integer New maximum depth (1..INT_MAX). Default 1000.
---@return integer # Previous depth when setting, current depth when getting
---@nodiscard
function cjson_inst.decode_max_depth(depth) end

---Sets or gets the number precision when encoding numbers
---(1..14 significant digits).
---@param precision? integer New precision. Default 14.
---@return integer # Previous precision when setting, current precision when getting
---@nodiscard
function cjson_inst.encode_number_precision(precision) end

---Sets or gets whether the encode buffer is kept between calls.
---@param keep? boolean Keep the buffer. Default false.
---@return boolean # Previous setting when setting, current setting when getting
---@nodiscard
function cjson_inst.encode_keep_buffer(keep) end

---Sets or gets whether invalid numbers (NaN, Inf) are allowed when
---encoding.
---@param on? boolean Allow invalid numbers. Default true.
---@return boolean # Previous setting when setting, current setting when getting
---@nodiscard
function cjson_inst.encode_invalid_numbers(on) end

---Sets or gets whether invalid numbers (NaN, Inf) are accepted when
---decoding.
---@param on? boolean Accept invalid numbers. Default true.
---@return boolean # Previous setting when setting, current setting when getting
---@nodiscard
function cjson_inst.decode_invalid_numbers(on) end

---Creates a new cjson module instance with its own configuration.
---@return cjson_inst
---@nodiscard
function cjson_inst.new() end

---@class cjson
---The cjson module.  `cjson.safe` provides the same API but with
---`decode` / `encode` returning nil plus an error message instead of
---raising an error.
---@field null any # Unique value used to represent JSON null
---@field _NAME string # Module name ("cjson")
---@field _VERSION string # Module version
---@field safe cjson_inst # Safe variant: encode / decode return nil, error instead of raising
cjson = {}

---Encodes a Lua value to a JSON string.
---@param value any Lua value to encode
---@return string json
---@nodiscard
function cjson.encode(value) end

---Decodes a JSON string to a Lua value.
---@param json string JSON text to decode
---@return any
---@nodiscard
function cjson.decode(json) end

---Configures sparse array handling when encoding; returns the three
---previous values.
---@param convert? boolean Convert very sparse arrays to objects. Default false.
---@param ratio? integer Sparse ratio triggering conversion. Default 2.
---@param safe? integer Ratio before an error is raised. Default 10.
---@return boolean convert
---@return integer ratio
---@return integer safe
---@nodiscard
function cjson.encode_sparse_array(convert, ratio, safe) end

---Sets or gets the maximum nesting depth allowed when encoding.
---@param depth? integer New maximum depth. Default 1000.
---@return integer # Previous depth when setting, current depth when getting
---@nodiscard
function cjson.encode_max_depth(depth) end

---Sets or gets the maximum nesting depth allowed when decoding.
---@param depth? integer New maximum depth. Default 1000.
---@return integer # Previous depth when setting, current depth when getting
---@nodiscard
function cjson.decode_max_depth(depth) end

---Sets or gets the number precision when encoding numbers.
---@param precision? integer New precision. Default 14.
---@return integer # Previous precision when setting, current precision when getting
---@nodiscard
function cjson.encode_number_precision(precision) end

---Sets or gets whether the encode buffer is kept between calls.
---@param keep? boolean Keep the buffer. Default false.
---@return boolean # Previous setting when setting, current setting when getting
---@nodiscard
function cjson.encode_keep_buffer(keep) end

---Sets or gets whether invalid numbers (NaN, Inf) are allowed when
---encoding.
---@param on? boolean Allow invalid numbers. Default true.
---@return boolean # Previous setting when setting, current setting when getting
---@nodiscard
function cjson.encode_invalid_numbers(on) end

---Sets or gets whether invalid numbers (NaN, Inf) are accepted when
---decoding.
---@param on? boolean Accept invalid numbers. Default true.
---@return boolean # Previous setting when setting, current setting when getting
---@nodiscard
function cjson.decode_invalid_numbers(on) end

---Creates a new cjson module instance with its own configuration.
---@return cjson_inst
---@nodiscard
function cjson.new() end
