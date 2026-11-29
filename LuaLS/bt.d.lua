---@meta
---Lua RTOS - bluetooth module definition.
---Source: lua/modules/bluetooth/bluetooth.c, bluetooth_eddystone.inc

---@class bt_eddystone_ins
---An Eddystone beacon instance, returned by
---[bt_eddystone.uid](lua://bt_eddystone.uid) or
---[bt_eddystone.url](lua://bt_eddystone.url).
bt_eddystone_ins = {}


---Starts advertising the beacon.
function bt_eddystone_ins:start() end

---Stops advertising the beacon.  The beacon stays registered until the
---instance is garbage collected.
function bt_eddystone_ins:stop() end

---@class bt_eddystone
---The Eddystone service, available as [bt.service.eddystone](lua://bt.service.eddystone).
---@field uid fun(address: string, tx_power: integer, namespace: string, instance: string): bt_eddystone_ins # Adds an Eddystone-UID beacon, `@nodiscard`
---@field url fun(address: string, tx_power: integer, url: string): bt_eddystone_ins # Adds an Eddystone-URL beacon, `@nodiscard`
bt_eddystone = {}

---@class bt
---@field mode { Idle: integer, BLE: integer, Classic: integer, Dual: integer }
---Advertisement types (`bt.adv`).
---@field adv { ADV_IND: integer, ADV_DIRECT_IND_HIGH: integer, ADV_DIRECT_IND_LOW: integer, ADV_NONCONN_IND: integer, ADV_SCAN_IND: integer }
---Own address types (`bt.ownaddr`).
---@field ownaddr { Public: integer, Random: integer, PrivatePublic: integer, PrivateRandom: integer }
---Peer address types (`bt.peeraddr`).
---@field peeraddr { Public: integer, Random: integer }
---Advertising channel map (`bt.chann`).
---@field chann { ["37"]: integer, ["38"]: integer, ["39"]: integer, All: integer }
---Advertising filter policy (`bt.filter`).
---@field filter { ConnAllScanAll: integer, ConnAllScanWhite: integer, ConnWhiteScanAll: integer, ConnWhiteScanWhite: integer }
---Advertisement frame types (`bt.frameType`).
---@field frameType { EddystoneUID: integer, EddystoneURL: integer }
---Controllers and beacons.
---@field advertise bt_advertise # Advertiser control
---@field scan bt_scan # Scanner control
---@field service bt_service # Bluetooth services
bt = {}

---Attaches (sets up) the Bluetooth controller in the given mode.
---@param mode integer Controller mode, one of the `bt.mode.*` constants
function bt.attach(mode) end

---@class bt_advertise
---Advertiser control, available as [bt.advertise](lua://bt.advertise).
bt_advertise = {}

---Begins advertising.  Interval arguments are in milliseconds.  The peer
---address and advertise data are hex strings.  Advertise data is decoded
---to at most 30 bytes.
---@param interval_min_ms integer Minimum advertising interval in ms
---@param interval_max_ms integer Maximum advertising interval in ms
---@param adtype integer Advertisement type, one of `bt.adv.*`
---@param own_addr_type integer Own address type, one of `bt.ownaddr.*`
---@param peer_addr_type integer Peer address type, one of `bt.peeraddr.*`
---@param peer_addr string Peer address as hex string
---@param channel_map integer Channel map, one of `bt.chann.*`
---@param filter_policy integer Filter policy, one of `bt.filter.*`
---@param adv_data string Advertise data as hex string (max 30 bytes)
function bt_advertise.start(interval_min_ms, interval_max_ms, adtype, own_addr_type, peer_addr_type, peer_addr, channel_map, filter_policy, adv_data) end

---Stops advertising.
function bt_advertise.stop() end

---@class bt_scan
---Scanner control, available as [bt.scan](lua://bt.scan).
bt_scan = {}

---Begins scanning for advertisement frames.  For each frame received the
---callback is invoked with a table holding `type`, `rssi`, `raw` (hex),
---`len` and, for Eddystone frames, `namespace`, `instance`, `txPower`,
---`distance` or `url`.
---@param callback fun(data: bt_scan_frame)
function bt_scan.start(callback) end

---Stops scanning.
function bt_scan.stop() end

---@class bt_scan_frame
--- Advertisement frame data passed to the [bt.scan.start](lua://bt.scan.start) callback.
---@field type integer # Frame type, one of `bt.frameType.*`
---@field rssi integer # Received signal strength
---@field raw string # Raw frame data as hex string
---@field len integer # Raw frame length in bytes
---@field namespace? string # Eddystone-UID: namespace id as hex string
---@field instance? string # Eddystone-UID: instance id as hex string
---@field txPower? integer # Eddystone: TX power
---@field distance? number # Eddystone: estimated distance
---@field url? string # Eddystone-URL: advertised URL
bt_scan_frame = {}

---@class bt_service
---Bluetooth services, available as [bt.service](lua://bt.service).
bt_service = {}
