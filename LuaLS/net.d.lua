---@meta
---Lua RTOS - network module definition.
---Source: lua/modules/net/net.c, lua/modules/net/net_*.inc
---
---Note: the sub-tables compiled in depend on the build configuration.  This
---definition covers this build: `net.wf` (wifi), `net.en` (SPI ethernet),
---and `net.service.{sntp, http, captivedns, telnet, can}`.

---@class net_wifi
---The wifi interface, available as [net.wf](lua://net.wf).
---Authentication constants (`net.wf.auth`).
---@field auth { OPEN: integer, WEP: integer, WPA_PSK: integer, WPA2_PSK: integer, WPA_WPA2_PSK: integer }
---Mode constants (`net.wf.mode`).
---@field mode { STA: integer, AP: integer, APSTA: integer, STAENT: integer }
---Power-save constants (`net.wf.powersave`).
---@field powersave { NONE: integer, MODEM: integer, MODEM_MIN: integer, MODEM_MAX: integer }
---WPS type constants (`net.wf.wpstype`).
---@field wpstype { DISABLE: integer, PBC: integer, PIN: integer }
---Time check behaviour for enterprise mode (`net.wf.timecheck`).
---@field timecheck { DEFAULT: integer, ENABLE: integer, DISABLE: integer }
net_wifi = {}

---Sets up the wifi interface.  For STA mode the optional numeric arguments
---are packed IP addresses (see [net.packip](lua://net.packip)) for ip,
---netmask, gateway, dns1 and dns2, followed by the power-save mode
---(one of `net.wf.powersave.*`, 0 by default) and channel (0 = default).
---For AP / APSTA mode the optional arguments are just power-save and
---channel, plus a hidden-ssid flag.
---@param mode integer `net.wf.mode.STA`, `net.wf.mode.AP`, `net.wf.mode.APSTA` or `net.wf.mode.STAENT`
---@param ssid string SSID to connect to, or to publish
---@param password string WiFi password, may be "" for open APs
---@param ip? integer|number STA: packed IP address. AP/APSTA: power-save mode.
---@param mask? integer|number STA: packed netmask. AP/APSTA: channel.
---@param gw? integer|number STA: packed gateway address. AP/APSTA: hidden SSID flag (boolean).
---@param dns1? integer|number STA: packed DNS1 address
---@param dns2? integer|number STA: packed DNS2 address
---@param powersave? integer STA: power-save mode, one of `net.wf.powersave.*`. Default 0.
---@param channel? integer Channel. 0 = default.
function net_wifi.setup(mode, ssid, password, ip, mask, gw, dns1, dns2, powersave, channel) end

---Scans for access points.  Without an argument (or false) prints the list
---on the console; with true, returns the list as an array of tables with
---the fields `ssid`, `rssi`, `auth`, `ch1` and `ch2`.
---@param table? boolean If true, return the list as a table.
---@nodiscard
function net_wifi.scan(table) end

---Starts the wifi interface.  By default the call is asynchronous, so it
---returns before the interface is up; pass false to block until the
---interface is started.
---@param async? boolean Asynchronous start. Default true.
function net_wifi.start(async) end

---Stops the wifi interface.
function net_wifi.stop() end

---Shows the wifi interface configuration on the console, or returns it as
---a table when `true` is passed (fields `interface`, `ip`, `gw`,
---`netmask`, `mac` and, when available, `ip6`).
---@param table? boolean If true, return the information as a table.
---@nodiscard
function net_wifi.stat(table) end

---Starts WPS provisioning.  With PBC mode (default) no callback is needed;
---with PIN mode a callback receives the PIN as an argument.
---@param wpsmode? integer WPS type, one of `net.wf.wpstype.*`. Default `net.wf.wpstype.PBC`.
---@param callback? fun(pin: string) Called with the generated PIN (PIN mode only)
function net_wifi.startwps(wpsmode, callback) end

---Starts smart provisioning.  The callback receives the ssid and password
---once the provisioning app has provided them.
---@param callback fun(ssid: string, password: string)
function net_wifi.startsc(callback) end

---@class net_eth
---The ethernet interface, available as [net.en](lua://net.en).
net_eth = {}

---Sets up the ethernet interface.  The numeric arguments are packed IP
---addresses (see [net.packip](lua://net.packip)); pass 0 (the default) to
---use DHCP for ip / mask / gw / dns.
---@param ip? integer Packed IP address. Default 0 (DHCP).
---@param mask? integer Packed netmask. Default 0 (DHCP).
---@param gw? integer Packed gateway address. Default 0 (DHCP).
---@param dns1? integer Packed DNS1 address. Default 0 (DHCP).
---@param dns2? integer Packed DNS2 address. Default 0 (DHCP).
function net_eth.setup(ip, mask, gw, dns1, dns2) end

---Starts the ethernet interface.  By default the call is asynchronous;
---pass false to block until the interface is started.
---@param async? boolean Asynchronous start. Default true.
function net_eth.start(async) end

---Stops the ethernet interface.
function net_eth.stop() end

---Shows the ethernet interface configuration on the console, or returns it
---as a table when `true` is passed (fields `interface`, `ip`, `gw`,
---`netmask` and `mac`).
---@param table? boolean If true, return the information as a table.
---@nodiscard
function net_eth.stat(table) end

---@class net_service_sntp
---The SNTP service, available as [net.service.sntp](lua://net.service.sntp).
net_service_sntp = {}

---Starts the SNTP client, synchronising the system clock against the given
---NTP server.
---@param ntp_server? string NTP server. Default "pool.ntp.org".
function net_service_sntp.start(ntp_server) end

---Stops the SNTP client.
function net_service_sntp.stop() end

---Returns true when the SNTP client is running.
---@return boolean
---@nodiscard
function net_service_sntp.running() end

---@class net_service_http
---The HTTP / HTTPS web server, available as
---[net.service.http](lua://net.service.http).
net_service_http = {}

---Starts the web server serving `CONFIG_LUA_RTOS_HTTP_SERVER_DOCUMENT_ROOT`.
function net_service_http.start() end

---Stops the web server.
function net_service_http.stop() end

---Returns true when the web server is running.
---@return boolean
---@nodiscard
function net_service_http.running() end

---Writes response chunks to the current request.  Only valid inside a Lua
---script served by the web server.
---@param ... string Chunks to write
function net_service_http.print_chunk(...) end

---Sends the response headers for the current request.  Only valid inside a
---Lua script served by the web server; headers are only sent once.
---@param code? integer HTTP status code. Default 200.
---@param title? string Status title. Default "OK".
---@param extra_headers? string Additional headers to send
---@param content_type? string Content type. Default "text/html".
---@param content_length? integer Content length, -1 for unknown. Default -1.
function net_service_http.set_headers(code, title, extra_headers, content_type, content_length) end

---Marks the served script so that the device reboots when it finishes.
---Only valid inside a Lua script served by the web server.
function net_service_http.do_reboot() end

---@class net_service_captivedns
---The captive DNS service, available as
---[net.service.captivedns](lua://net.service.captivedns).  Requires the
---wifi interface in AP or APSTA mode.
net_service_captivedns = {}

---Starts the captive DNS server, waiting (up to 20 s) for the network.
function net_service_captivedns.start() end

---Stops the captive DNS server.
function net_service_captivedns.stop() end

---Returns true when the captive DNS server is running.
---@return boolean
---@nodiscard
function net_service_captivedns.running() end

---@class net_service_telnet
---The telnet server, available as
---[net.service.telnet](lua://net.service.telnet).
net_service_telnet = {}

---Starts the telnet server.
function net_service_telnet.start() end

---Stops the telnet server.
function net_service_telnet.stop() end

---Returns true when the telnet server is running.
---@return boolean
---@nodiscard
function net_service_telnet.running() end

---Prints a message to the connected telnet clients.
---@param ... string Messages to print
function net_service_telnet.print(...) end

---@class net_service_can
---The CAN-over-TCP gateway service, available as
---[net.service.can](lua://net.service.can).
net_service_can = {}

---Starts the CAN gateway for the given CAN unit, serving the given TCP port.
---@param id integer CAN unit, `can.CAN0`
---@param speed integer CAN bus speed in bits / s
---@param port integer TCP port to listen on
function net_service_can.start(id, speed, port) end

---Stops the CAN gateway.
function net_service_can.stop() end

---Returns true when the CAN gateway is running.
---@return boolean
---@nodiscard
function net_service_can.running() end

---@class net_service
---@field sntp net_service_sntp # SNTP client
---@field http net_service_http # HTTP / HTTPS web server (CONFIG_LUA_RTOS_USE_HTTP_SERVER)
---@field captivedns net_service_captivedns # Captive DNS (CONFIG_LUA_RTOS_USE_HTTP_SERVER)
---@field telnet net_service_telnet # Telnet server (CONFIG_LUA_RTOS_USE_TELNET_SERVER)
---@field can net_service_can # CAN-over-TCP gateway (CONFIG_LUA_RTOS_LUA_USE_CAN)
net_service = {}

---@class net
---@field wf net_wifi # WiFi interface
---@field en net_eth # Ethernet interface (SPI or RMII hardware)
---@field service net_service # Network services
---@field scp table # SCP client (needs CONFIG_LUA_RTOS_USE_SSH_SERVER; not in this build)
---@field ssh table # SSH client (needs CONFIG_LUA_RTOS_USE_SSH_SERVER; not in this build)
---@field tu table # OpenVPN tunnel (needs CONFIG_LUA_RTOS_USE_OPENVPN; not in this build)
---@field curl table # cURL client (needs CONFIG_LUA_RTOS_LUA_USE_CURL_NET; not in this build)
---@field http table # HTTP client (needs CONFIG_LUA_RTOS_USE_HTTP_CLIENT; not in this build)
net = {}

---Shows the status of all network interfaces on the console, or returns
---them as a table keyed by interface number when `true` is passed.
---@param table? boolean If true, return the information as a table.
---@nodiscard
function net.stat(table) end

---Returns true when the network is available (any interface is up).
---@return boolean
---@nodiscard
function net.connected() end

---Resolves a host name, returning the address as a dotted string, or as
---the raw 32-bit value when raw is passed.
---@param name string Host name to resolve
---@param raw? boolean Return the raw address instead of a string
---@return string|integer
---@nodiscard
function net.lookup(name, raw) end

---Packs an IP address into its raw 32-bit representation.  Either pass
---four integer octets, or a single dotted string.
---@param a_or_ip integer|string First octet, or dotted IP string
---@param b? integer Second octet
---@param c? integer Third octet
---@param d? integer Fourth octet
---@return integer # Packed IP address
---@nodiscard
function net.packip(a_or_ip, b, c, d) end

---Unpacks a raw 32-bit IP address.  With `"*n"` returns the four octets as
---integers; with `"*s"` returns a dotted string.
---@param ip integer Packed IP address
---@param fmt string `"*n"` or `"*s"`
---@nodiscard
function net.unpackip(ip, fmt) end

---Pings a host.
---@param name string Host name or IP to ping
---@param count? integer Number of pings
---@param interval? integer Milliseconds between pings
---@param size? integer Packet size
---@param timeout? integer Timeout in milliseconds
function net.ping(name, count, interval, size, timeout) end

---Checks for and installs a firmware upgrade (OTA).
function net.ota() end

---Registers a callback raised when the state of a network interface
---changes.  The callback receives a table with the `interface` name
---("wf", "en" or "tu") and the `type` of event.
---@param callback fun(data: { interface: string, type: string })
function net.callback(callback) end
