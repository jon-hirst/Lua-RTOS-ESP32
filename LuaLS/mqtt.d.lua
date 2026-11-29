---@meta
---Lua RTOS - MQTT client module definition (Paho MQTTAsync).
---Source: lua/modules/middleware/mqtt.c

---@class mqtt_cli
---An MQTT client instance, returned by [mqtt.client](lua://mqtt.client).
mqtt_cli = {}


---Connects to the broker, blocking until the connection is established
---(or raising an error on refusal / timeout / no network).  Automatic
---reconnect is enabled with a 10 s maximum retry interval.
---@param user string Username, pass "" for anonymous
---@param password string Password, pass "" when unused
---@param clean? boolean Clean session. Default false.
function mqtt_cli:connect(user, password, clean) end

---Returns true when connected to the broker.
---@return boolean
---@nodiscard
function mqtt_cli:connected() end

---Subscribes to a topic (wildcards + and # supported).  The callback is
---invoked for each matching message with the payload length, the payload,
---the topic length and the topic as arguments.  Requires persistence for
---qos > 0.
---@param topic string Topic to subscribe to
---@param qos integer Quality of service, `mqtt.QOS0` / `mqtt.QOS1` / `mqtt.QOS2`
---@param callback fun(payloadlen: integer, payload: string, topiclen: integer, topic: string)
function mqtt_cli:subscribe(topic, qos, callback) end

---Publishes a message.
---@param topic string Topic to publish to
---@param payload string Message payload
---@param qos integer Quality of service, `mqtt.QOS0` / `mqtt.QOS1` / `mqtt.QOS2`
---@param retained? boolean Retain the message. Default false.
function mqtt_cli:publish(topic, payload, qos, retained) end

---Disconnects from the broker, blocking until the disconnection completes.
function mqtt_cli:disconnect() end

---@class mqtt
---Quality of service constants.
---@field QOS0 integer # At most once (0)
---@field QOS1 integer # At least once (1)
---@field QOS2 integer # Exactly once (2)
---Persistence constants.
---@field PERSISTENCE_FILE integer # File-based default persistence
---@field PERSISTENCE_NONE integer # No persistence
---@field PERSISTENCE_USER integer # Application-provided persistence
mqtt = {}

---Creates an MQTT client, connecting it to the given broker.
---@param clientId string Client identifier
---@param host string Broker host
---@param port integer Broker port
---@param secure boolean Use ssl (true) or tcp (false); needs openSSL support in the build
---@param ca_file? string (secure only) Path to the CA certificate file
---@param persistence? boolean Enable the default persistence (needed for qos > 0). Default false.
---@param persistence_folder? string Folder for the persistent store. Default: MQTTCLIENT_PERSISTENCE_DEFAULT location.
---@return mqtt_cli
---@nodiscard
function mqtt.client(clientId, host, port, secure, ca_file, persistence, persistence_folder) end
