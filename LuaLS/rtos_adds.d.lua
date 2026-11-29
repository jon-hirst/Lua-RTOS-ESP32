---@meta
---Lua RTOS - extensions to the standard io and os modules.
---Source: lua/modules/sys/liolib_adds.c (io), lua/modules/sys/loslib_adds.c (os)

---Receives a file over the console using the chunked transfer protocol
---(the sender waits for `C\n` before each chunk).  Writes the file to the
---given path.
---@param path string Path to write the received file to
---@return boolean # true on success
---@nodiscard
function io.receive(path) end

---Sends a file over the console using the chunked transfer protocol, so a
---peer can store it with [io.receive](lua://io.receive).
---@param path string Path of the file to send
---@nodiscard
function io.send(path) end

---Returns the attributes of a path: `"type"` ("file" or "directory") and
---`"size"` in bytes, or nil when the path does not exist.
---@param path string Path to inspect
---@return { type: string, size: integer }|nil
---@nodiscard
function io.attributes(path) end

---Redirects the Lua stdout to a file (appending), or, without an argument,
---restores stdout to the console.
---@param path? string File to append stdout to
function os.stdout(path) end

---Returns true when the Lua shell (a shell that can escape the interpreter
---with a `!` prefix) is enabled, or sets it when a boolean is passed.
---@param enable? boolean Enable or disable the shell
---@return boolean|nil # Current state when called with no argument
---@nodiscard
function os.shell(enable) end

---Edits a file with the built-in console editor, creating it when missing.
---If the file was created and the edit is aborted, it is removed.
---@param path string Path to edit
function os.edit(path) end

---Puts the CPU into its configured sleep mode for the given seconds.
---@param secs integer Seconds to sleep
function os.sleep(secs) end

---Returns the reason for the last reset.
---@return integer
---@nodiscard
function os.reset_reason() end

---Sets the log level mask, or returns the current mask when called with no
---argument.  Each argument is a syslog level 0..7, or 0xff for debug and up.
---@param level? integer Syslog level, 0..7, or 0xff
---@return integer|nil mask Current mask when called with no argument
---@nodiscard
function os.loglevel(level) end

---Prints the contents of a file.
---@param path string Path of the file to print
function os.cat(path) end

---Prints the contents of a file, pausing at the end of each console page
---(any key for next page, q to exit).
---@param path string Path of the file to print
function os.more(path) end

---Prints the system log messages, paginated like
---[os.more](lua://os.more).
function os.dmesg() end

---Changes the current directory.  Default "/".
---@param path? string Directory to change to. Default "/".
function os.cd(path) end

---Returns the current directory.
---@return string path
---@nodiscard
function os.pwd() end

---Creates a directory.  Default: the current directory.
---@param path? string Directory to create. Default: current directory.
function os.mkdir(path) end

---Lists a directory, with an optional wildcard pattern like `"ls foo*"`.
---@param path? string Directory, or pattern. Default: current directory.
function os.ls(path) end

---Clears the console.
function os.clear() end

---Returns the OS name, version, build time and build commit.
---@return string # "Lua RTOS"
---@return string version
---@return integer build_time
---@return string build_commit
---@nodiscard
function os.version() end

---Returns a string describing the CPU model and revision,
---e.g. "ESP32-S3 rev A0".
---@return string cpu
---@nodiscard
function os.cpu() end

---Returns the board type and subtype.
---@return string type
---@return string subtype
---@return string
---@nodiscard
function os.board() end

---Enables or disables logging to the console, or returns the current
---state when called with no argument.
---@param enable? boolean Log to the console
---@return boolean|nil # Current state when called with no argument
---@nodiscard
function os.logcons(enable) end

---Writes a message to the system log.
---@param message string Message to log
---@param level? integer Syslog level. Default LOG_ERR.
function os.syslog(message, level) end

---Sets the remote syslog host, or returns it when called with no argument.
---@param host? string Remote syslog host, e.g. "udp://host:514"
---@return string|nil # Current host when called with no argument
---@nodiscard
function os.setrsyslog(host) end

---Runs a full garbage collection, then returns the free heap when "mem"
---is passed, otherwise prints free / minimum-ever free heap.
---@param stat? string Pass "mem" to get the free heap.
---@return integer|nil # Free heap when called with "mem"
---@nodiscard
function os.stats(stat) end

---Returns true when the Lua interpreter is running.
---@return boolean
---@nodiscard
function os.lua_running() end

---Returns true when the interpreter (rather than the shell) started.
---@return boolean
---@nodiscard
function os.lua_interpreter() end

---Enables or disables the command history, or returns the current state
---when called with no argument.  Disabling also clears the history.
---@param enable? boolean Enable or disable the history
---@return boolean|nil # Current state when called with no argument
---@nodiscard
function os.history(enable) end

---Copies a file.  Returns true on success.
---@param src string Source path
---@param dst string Destination path
---@return boolean
---@nodiscard
function os.cp(src, dst) end

---Runs the given Lua code, or reads it from the console using the chunked
---transfer protocol when no code is given.
---@param code? string Lua code to run
function os.run(code) end

---Returns the number of boots since the last factory reset.
---@return integer count
---@nodiscard
function os.bootcount() end

---Returns the flash unique id as a 16-character hex string, or nil when
---not available.
---@return string|nil
---@nodiscard
function os.flash_unique_id() end

---Returns true when the given path exists.
---@param path string Path to check
---@return boolean
---@nodiscard
function os.exists(path) end

---Erases the OTA data partition and restarts the device, restoring the
---factory firmware.
function os.factory_reset() end

---Prints the partition table, marking the boot and running partitions.
function os.partitions() end

---Interactively changes the system password, prompting on the console.
function os.passwd() end

---Shows the uptime on the console, or returns it as a table with the
---fields `current` ("HH:MM"), `days`, `hours`, `mins` and `secs` when
---`true` is passed.
---@param table? boolean If true, return the information as a table.
---@nodiscard
function os.uptime(table) end

---Returns the current execution timeout in seconds (0 = disabled), or sets
---it and returns the previous value.
---@param secs? integer Execution timeout in seconds, >= 0
---@return integer # Previous timeout
---@nodiscard
function os.timeout(secs) end

---Sets the system time.  Either pass hour, minute, second, month (1..12),
---day of month, year (e.g. 2020), and optionally the DST flag; or a
---single table in the [os.date](lua://os.date) `!*t` format.
---@param hour integer Hour (0..23)
---@param min integer Minute (0..59)
---@param sec integer Second (0..59)
---@param month integer Month (1..12)
---@param day integer Day of month
---@param year integer Year (full, e.g. 2020)
---@param isdst? integer Daylight saving flag. Default 0.
---@return integer # Epoch seconds set
---@nodiscard
function os.settime(hour, min, sec, month, day, year, isdst) end

---Asks for confirmation on the console, then formats the file system that
---contains the given path, erasing all of its data.
---@param path string Path inside the file system to format, e.g. "/flash"
function os.format(path) end

---Returns the free and total space, in bytes, of the file system that
---contains the given path.
---@param path? string Path inside the file system. Default "/".
---@return integer free
---@return integer total
---@nodiscard
function os.df(path) end

---Prints the hardware locks currently held, by driver and owner.
function os.locks() end
