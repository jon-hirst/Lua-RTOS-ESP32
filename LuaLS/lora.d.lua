---@meta
---Lua RTOS - LoRa module definition (Semtech SX1276 / SX1301).
---Source: lua/modules/middleware/lora.c

---Attaches the LoRa transceiver.  For a node (`lora.NODE`) only the band
---argument is needed.  For a gateway (`lora.GATEWAY`) a UDP connection to
---a network server is configured: host, port, radio frequency and data rate
---defaults match The Things Network.
---@param band integer Radio band, `lora.BAND433`, `lora.BAND868` or `lora.BAND915`
---@param type? integer Node (0) or gateway (1). Default 0 (`lora.NODE`).
---@param host? string GW: network server host. Default "router.eu.thethings.network".
---@param port? integer GW: network server UDP port. Default 1700.
---@param freq? integer GW: radio frequency in Hz. Default 868100000.
---@param drate? integer GW: data rate. Default 5.
function lora.attach(band, type, host, port, freq, drate) end

---Sets the device address, node only.  Hex string, padded to 8 hex chars.
---@param devAddr string Device address as hex string
function lora.setDevAddr(devAddr) end

---Sets the device EUI, node only.  Hex string, padded to 16 hex chars.
---@param devEui string Device EUI as hex string
function lora.setDevEui(devEui) end

---Sets the application EUI, node only.  Hex string, padded to 16 hex chars.
---@param appEui string Application EUI as hex string
function lora.setAppEui(appEui) end

---Sets the network session key, node only.  Hex string, padded to 32 hex chars.
---@param nwkSKey string Network session key as hex string
function lora.setNwksKey(nwkSKey) end

---Sets the application session key, node only.  Hex string, padded to 32 hex chars.
---@param appSKey string Application session key as hex string
function lora.setAppsKey(appSKey) end

---Sets the application key, node only.  Hex string, padded to 32 hex chars.
---@param appKey string Application key as hex string
function lora.setAppKey(appKey) end

---Sets the data rate (0..7), node only.
---@param dr integer Data rate, 0..7
function lora.setDr(dr) end

---Enables or disables adaptive data rate, node only.
---@param adr boolean Adaptive data rate on / off
function lora.setAdr(adr) end

---Sets the number of retransmissions (0..255), node only.
---@param tx_repeat number Retransmission count, 0..255
function lora.setReTx(tx_repeat) end

---Returns the device address, node only.
---@return string devAddr
---@nodiscard
function lora.getDevAddr() end

---Returns the device EUI, node only.
---@return string devEui
---@nodiscard
function lora.getDevEui() end

---Returns the application EUI, node only.
---@return string appEui
---@nodiscard
function lora.getAppEui() end

---Returns the data rate, node only.
---@return integer dr
---@nodiscard
function lora.getDr() end

---Returns whether adaptive data rate is enabled, node only.
---@return boolean|integer adr
---@nodiscard
function lora.getAdr() end

---Returns the retransmission count, node only.
---@return integer reTx
---@nodiscard
function lora.getReTx() end

---Joins the LoRaWAN network, node only.
function lora.join() end

---Sends data through the LoRaWAN network, node only.  Data is a hex
---string; the port must be 1..223.
---@param cnf boolean Confirmed transmission
---@param port integer Port, 1..223
---@param data string Payload as hex string
function lora.tx(cnf, port, data) end

---Registers the callback invoked when data is received, node only.  The
---callback receives the port number and the payload as a string.
---@param callback fun(port: integer, payload: string)
function lora.whenReceived(callback) end

---Radio band constants.
---@field BAND433 integer # 433 MHz band
---@field BAND868 integer # 868 MHz band
---@field BAND915 integer # 915 MHz band
---Device type constants.
---@field NODE integer # Node (0)
---@field GATEWAY integer # Gateway (1)

---@class lora
lora = {}
