---@meta
---Lua RTOS - luasocket module definition.
---Source: lua/modules/luasocket/luasocket.c (C core, loaded by
---fs/lib/lua/socket/core.lua as `require("__socket")`), tcp.c, udp.c,
---select.c, inet.c, timeout.c.
---
---Usage: `local socket = require("socket")`, which wraps this core with
---fs/lib/lua/socket.lua (adding connect4/6, bind, dns helpers).
---
---The C core is standard LuaSocket.  Functions that raise errors return
---`nil, "error message"` instead.

---@class tcp_ins
---A TCP socket instance, returned by [socket.tcp](lua://socket.tcp),
---socket.tcp4, socket.tcp6 or [socket.connect](lua://socket.connect).
tcp_ins = {}

---Connects (client) or binds for connecting from a local address.
---@param address string Remote address of the kind "host" or "host:port"
---@param port integer|string Remote port, required unless in address
---@param laddress? string Local address of the kind "host" or "host:port"
---@param lport? integer|string Local port
---@return boolean|nil # nil on error
---@return string|nil err
function tcp_ins:connect(address, port, laddress, lport) end

---Equivalent to [tcp_ins.connect](lua://tcp_ins.connect) for a connected
---socket.
---@param address string Remote address of the kind "host" or "host:port"
---@param port integer|string Remote port
---@return boolean|nil
---@return string|nil
function tcp_ins:setpeername(address, port) end

---Binds the socket to a local address (server sockets).
---@param address string Local address of the kind "host" or "host:port"
---@param port integer|string Local port
---@return boolean|nil # nil on error
---@return string|nil err
function tcp_ins:bind(address, port) end

---Equivalent to [tcp_ins.bind](lua://tcp_ins.bind).
---@param address string Local address
---@param port integer|string Local port
---@return boolean|nil
---@return string|nil
function tcp_ins:setsockname(address, port) end

---Marks the socket as a server socket accepting up to backlog connections.
---@param backlog integer|nil Maximum number of pending connections. Default 32.
---@return boolean|nil # nil on error
---@return string|nil err
function tcp_ins:listen(backlog) end

---Waits for the next connection on a listening socket, returning it as a
---new client TCP socket.
---@return tcp_ins|nil
---@return string|nil err
function tcp_ins:accept() end

---Sends data.  With optional start / finish the data is the substring
---data[start..finish].  With the format "*" the data is sent as-is
---(default); "l" blocks until unbuffered.
---@param data string Data to send
---@param start? integer Substring start. Default 1.
---@param finish? integer Substring finish (may be negative). Default -1.
---@param mode? string `"*"` or `"l"`
---@return integer|nil # Number of bytes sent
---@return string|nil err
function tcp_ins:send(data, start, finish, mode) end

---Reads data from the socket.  Format `"*l"` reads a line (default),
---`"*a"` reads until closed, `"*n"` is not supported, a number reads that
---many bytes.
---@param format? string|integer `"*l"`, `"*a"` or a byte count. Default "*l".
---@return string|nil # Data read, nil on error
---@return string|nil err
---@return string|nil partial # Data received on error
function tcp_ins:receive(format) end

---Closes the socket.
---@return boolean|nil
---@return string|nil
function tcp_ins:close() end

---Shuts down part of a full-duplex connection: "send", "receive" or "both".
---@param mode string `"send"`, `"receive"` or `"both"`
---@return boolean|nil
---@return string|nil
function tcp_ins:shutdown(mode) end

---Sets the timeout for blocking operations.
---@param value? number Timeout in seconds; nil clears it
---@param mode? string `"t"` (total) or `"b"` (block); default mode "b"
---@return boolean|nil
---@return string|nil
function tcp_ins:settimeout(value, mode) end

---Sets a socket option.  See LuaSocket documentation for the option list
---(e.g. "keepalive", "reuseaddr", "tcp-nodelay", "linger", ...).
---@param option string Option name
---@param value any Option value, option dependent
---@return boolean|nil
---@return string|nil
function tcp_ins:setoption(option, value) end

---Gets a socket option value.
---@param option string Option name
---@return any # Option value, option dependent
function tcp_ins:getoption(option) end

---Returns the remote peer address and port.
---@return string|nil
---@return string|nil
function tcp_ins:getpeername() end

---Returns the local socket address and port.
---@return string|nil
---@return string|nil
function tcp_ins:getsockname() end

---Returns true when there is unread data in the receive buffer.
---@return boolean
function tcp_ins:dirty() end

---Gets the socket statistics: sent and received bytes, and creation age.
---@return number sent
---@return number received
---@return number age
---@nodiscard
function tcp_ins:getstats() end

---Resets the socket statistics.
---@param sent number|nil
---@param received number|nil
---@param age number|nil
function tcp_ins:setstats(sent, received, age) end

---Returns the socket family name: "inet", "inet6" or "unix".
---@return string
---@nodiscard
function tcp_ins:getfamily() end

---Returns the socket descriptor.
---@return integer
function tcp_ins:getfd() end

---Sets the socket descriptor.
---@param fd integer
function tcp_ins:setfd(fd) end

---@class udp_ins
---A UDP socket instance, returned by [socket.udp](lua://socket.udp),
---socket.udp4 or socket.udp6.
udp_ins = {}

---Associates the socket with a remote peer, so send / receive operate
---directly on the peer.
---@param address string Peer address of the kind "host" or "host:port"
---@param port integer|string Peer port, required unless in address
---@return boolean|nil # nil on error
---@return string|nil err
function udp_ins:setpeername(address, port) end

---Disassociates the socket from its peer (pass "*" as address).
---@param address string `"*"`
function udp_ins:setpeername(address) end

---Binds the socket to a local address.
---@param address string Local address of the kind "host" or "host:port"
---@param port integer|string Local port
---@return boolean|nil
---@return string|nil
function udp_ins:setsockname(address, port) end

---Sends a datagram to the associated peer.
---@param datagram string Data to send
---@return integer|nil # Number of bytes sent
---@return string|nil err
function udp_ins:send(datagram) end

---Sends a datagram to any address, disassociating the socket from its peer.
---@param datagram string Data to send
---@param ip string Destination address
---@param port integer Destination port
---@return integer|nil
---@return string|nil
function udp_ins:sendto(datagram, ip, port) end

---Reads a datagram.
---@param size? integer Maximum datagram size. Default 8192.
---@return string|nil # Datagram, nil on error
---@return string|nil err
function udp_ins:receive(size) end

---Works as [udp_ins.receive](lua://udp_ins.receive), additionally
---returning the sender address and port (unassociates the peer).
---@param size? integer Maximum datagram size. Default 8192.
---@return string|nil Datagram
---@return string|nil err
---@return string|nil ip
---@return integer|nil port
function udp_ins:receivefrom(size) end

---Closes the socket.
---@return boolean|nil
---@return string|nil
function udp_ins:close() end

---Sets the timeout for blocking operations.
---@param value? number Timeout in seconds; nil clears it
---@return boolean|nil
---@return string|nil
function udp_ins:settimeout(value) end

---Sets a socket option (e.g. "dontroute", "broadcast", "reuseaddr",
---"ip-multicast-if", "ip-multicast-ttl", ...).
---@param option string Option name
---@param value any Option value, option dependent
---@return boolean|nil
---@return string|nil
function udp_ins:setoption(option, value) end

---Gets a socket option value.
---@param option string Option name
---@return any
function udp_ins:getoption(option) end

---Returns the remote peer address and port.
---@return string|nil
---@return string|nil
function udp_ins:getpeername() end

---Returns the local socket address and port.
---@return string|nil
---@return string|nil
function udp_ins:getsockname() end

---Returns true when there is unread data waiting.
---@return boolean
function udp_ins:dirty() end

---Returns the socket family name: "inet", "inet6".
---@return string
---@nodiscard
function udp_ins:getfamily() end

---Returns / sets the socket descriptor.
---@return integer
function udp_ins:getfd() end

---Sets the socket descriptor.
---@param fd integer
function udp_ins:setfd(fd) end

---@class socket
---The LuaSocket core module.  Note: connect4 / connect6 / bind and the
---`socket.http`, `socket.ftp`, `socket.smtp`, `socket.tp`, `socket.url`,
---`socket.dns.*` helpers (other than those listed here) are implemented in
---the Lua files under fs/lib/lua.
---@field _VERSION string # LuaSocket version
---@field dns socket_dns # DNS helpers
socket = {}

---Creates and returns a TCP object.
---@return tcp_ins
---@nodiscard
function socket.tcp() end

---Creates an IPv4 TCP object.
---@return tcp_ins
---@nodiscard
function socket.tcp4() end

---Creates an IPv6 TCP object.
---@return tcp_ins
---@nodiscard
function socket.tcp6() end

---Creates and returns a UDP object.
---@return udp_ins
---@nodiscard
function socket.udp() end

---Creates an IPv4 UDP object.
---@return udp_ins
---@nodiscard
function socket.udp4() end

---Creates an IPv6 UDP object.
---@return udp_ins
---@nodiscard
function socket.udp6() end

---Opens a TCP connection with a remote host and returns a client socket.
---@param address string Remote address of the kind "host" or "host:port"
---@param port integer|string Remote port
---@param laddress? string Local address of the kind "host" or "host:port"
---@param lport? integer|string Local port
---@return tcp_ins|nil
---@return string|nil err
---@nodiscard
function socket.connect(address, port, laddress, lport) end

---Waits for a number of sockets to change status.  Pass tables of sockets
---to watch for reading / writing and a timeout in seconds (nil blocks
---forever, 0.0 is non-blocking).  Returns two tables with the sockets
---ready for reading and writing.
---@param recvt tcp_ins[]|udp_ins[] Sockets to watch for reading
---@param sendt tcp_ins[]|udp_ins[] Sockets to watch for writing
---@param timeout? number|nil Timeout in seconds
---@return (tcp_ins|udp_ins)[]
---@return (tcp_ins|udp_ins)[]
---@nodiscard
function socket.select(recvt, sendt, timeout) end

---Skips the first n arguments of a vararg list.
---@param n integer Number of arguments to skip
---@param ... any
---@nodiscard
function socket.skip(n, ...) end

---Returns the OS time, in seconds, possibly fractional.
---@return number
---@nodiscard
function socket.gettime() end

---Sleeps for the given time.
---@param seconds number Seconds to sleep
function socket.sleep(seconds) end

---DNS helpers (`socket.dns`).
---@class socket_dns
socket_dns = {}

---Resolves a host name to its IP address, returning ip and family
---("inet" or "inet6").
---@param name string Host name
---@return string|nil ip
---@return string|nil family
---@nodiscard
function socket_dns.toip(name) end

---Resolves an IP address to its host name.
---@param address string IP address
---@return string|nil hostname
---@nodiscard
function socket_dns.tohostname(address) end

---Returns all addresses for a host, as an array of
---{ name: string, ip: string, family: string } tables.
---@param address string Host name or IP address
---@return table|nil
---@return string|nil err
---@nodiscard
function socket_dns.getaddrinfo(address) end
