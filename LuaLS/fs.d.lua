---@meta
---Lua RTOS - file system module definition.
---Source: lua/modules/sys/fs.c

---Mounts a file system at a target path.
---@param target string Mount target path, e.g. the block device "/flash"
---@param fs string File system type, e.g. "FAT"
function fs.mount(target, fs) end

---Unmounts a previously mounted file system.
---@param target string Mount target path
function fs.umount(target) end

---Asks for confirmation on the console, then formats the file system that
---contains the given path, erasing all of its data.
---@param path string Path inside the file system to format, e.g. "/flash"
function fs.format(path) end

---Returns the free and total space, in bytes, of the file system that
---contains the given path.
---@param path? string Path inside the file system. Default "/".
---@return integer free
---@return integer total
---@nodiscard
function fs.usage(path) end

---@class fs
fs = {}
