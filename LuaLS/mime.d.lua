---@meta
---Lua RTOS - mime module definition.
---Source: lua/modules/luasocket/mime.c (C core, loaded by
---fs/lib/lua/mime/core.lua as `require("__mime")`).
---
---Usage: `local mime = require("mime")`, which wraps this core with
---fs/lib/lua/mime.lua (adding the `encode` / `decode` / `wrap` filter
---choosers and `normalize`, `pump` etc.).  The C functions below are the
---low-level incremental filter steps; they return the converted chunk and
---"current marker", so they can be chained.

---Applies the incremental dot (SMTP transparent) conversion.  Each call
---processes one chunk; the marker tells if the last character was CRLF.
---@param marker? string Current marker from the previous call, or nil
---@param chunk? string Text chunk
---@return string converted
---@return string marker
---@nodiscard
function mime.dot(marker, chunk) end

---Applies the incremental base64 conversion.  Chunked in multiples of 3
---input bytes for best results.
---@param chunk? string Text chunk
---@return string encoded
---@nodiscard
function mime.b64(chunk) end

---Applies the incremental base64 decoding.
---@param chunk? string Base64 chunk
---@return string decoded
---@nodiscard
function mime.unb64(chunk) end

---Applies the incremental end-of-line conversion, normalising to CRLF by
---default or to the given marker string.
---@param marker? string Current marker from the previous call, or nil
---@param chunk? string Text chunk
---@param eol? string End-of-line convention. Default "\r\n".
---@return string converted
---@return string marker
---@nodiscard
function mime.eol(marker, chunk, eol) end

---Applies the incremental quoted-printable conversion.
---@param chunk? string Text chunk
---@param marker? string Current marker from the previous call, or nil
---@return string encoded
---@return string marker
---@nodiscard
function mime.qp(chunk, marker) end

---Applies the incremental quoted-printable decoding.
---@param marker? string Current marker from the previous call, or nil
---@param chunk? string Quoted-printable chunk
---@return string decoded
---@return string marker
---@nodiscard
function mime.unqp(marker, chunk) end

---Applies the incremental quoted-printable with wrapping conversion.
---@param chunk? string Text chunk
---@param marker? string Current marker from the previous call, or nil
---@param limit? integer Maximum line length. Default 76.
---@return string encoded
---@return string marker
---@nodiscard
function mime.qpwrp(chunk, marker, limit) end

---Applies the incremental line wrapping conversion, breaking lines at
---whitespace before the column limit.
---@param chunk? string Text chunk
---@param marker? string Current marker from the previous call, or nil
---@param limit? integer Maximum line length. Default 76.
---@param wrap? string Wrapped end-of-line convention. Default "\r\n".
---@return string wrapped
---@return string marker
---@nodiscard
function mime.wrp(chunk, marker, limit, wrap) end

---@class mime
---The MIME core module (LuaSocket).  `require("mime")` adds the
---high-level `mime.encode`, `mime.decode` and `mime.wrap` filter
---factories.
---@field _VERSION string # LuaSocket version
mime = {}
