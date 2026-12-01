#include "BLEManager.h"

#ifdef ARDUINO
#include <Arduino.h>
#include <map>
#endif

#ifdef ARDUINO
BLEManager* BLEManager::s_activeInstance = nullptr;

class BLEManager::ClientCallbacks : public BLEClientCallbacks {
public:
    explicit ClientCallbacks(BLEManager& owner) : _owner(owner) {}

    void onConnect(BLEClient* /*client*/) override {
        _owner._connectEstablishedPending = true;
    }

    void onDisconnect(BLEClient* /*client*/) override {
        _owner._unexpectedDisconnectPending = true;
    }

private:
    BLEManager& _owner;
};

class BLEManager::ScanCallbacks : public BLEAdvertisedDeviceCallbacks {
public:
    explicit ScanCallbacks(BLEManager& owner) : _owner(owner) {}

    void onResult(BLEAdvertisedDevice advertisedDevice) override {
        const std::string name = advertisedDevice.haveName() ? advertisedDevice.getName() : "(unnamed)";
        const std::string addr = advertisedDevice.getAddress().toString();

        Serial.printf("[BLE][SCAN] Addr=%s RSSI=%d Name=%s",
                      addr.c_str(),
                      advertisedDevice.getRSSI(),
                      name.c_str());
        if (advertisedDevice.haveServiceUUID()) {
            Serial.printf(" ServiceUUID=%s", advertisedDevice.getServiceUUID().toString().c_str());
        }
        Serial.println();

        const std::string& prefix = _owner._targetNamePrefix;
        if (!prefix.empty() && advertisedDevice.haveName() &&
            name.find(prefix) != std::string::npos && _owner._pendingDevice == nullptr) {
            _owner._pendingDevice = new BLEAdvertisedDevice(advertisedDevice);
            Serial.printf("[BLE][SCAN] Matched target prefix '%s': %s (%s)\n",
                          prefix.c_str(),
                          name.c_str(),
                          addr.c_str());
            if (_owner._scan != nullptr) {
                _owner._scan->stop();
            }
        }
    }

private:
    BLEManager& _owner;
};
#endif

BLEManager::BLEManager(StateManager& stateManager)
    : _stateManager(stateManager),
      _targetNamePrefix(config::BLE_TARGET_NAME_PREFIX != nullptr ? config::BLE_TARGET_NAME_PREFIX : "") {}

BLEManager::~BLEManager() {
#ifdef ARDUINO
    clearPendingDevice();
    delete _clientCallbacks;
    delete _scanCallbacks;
    if (s_activeInstance == this) {
        s_activeInstance = nullptr;
    }
#endif
}

void BLEManager::setTargetNamePrefix(const char* prefix) {
    _targetNamePrefix = (prefix != nullptr) ? prefix : "";
}

bool BLEManager::begin(const char* deviceName) {
#ifdef ARDUINO
    s_activeInstance = this;
    BLEDevice::init(deviceName != nullptr ? deviceName : "Insta360-ESP32-Ctrl");

    _scan = BLEDevice::getScan();
    if (_scan == nullptr) {
        logError("begin", "Failed to acquire BLEScan instance");
        _stateManager.setError("BLE scan init failed", static_cast<uint32_t>(millis()));
        return false;
    }

    if (_scanCallbacks == nullptr) {
        _scanCallbacks = new ScanCallbacks(*this);
    }
    _scan->setAdvertisedDeviceCallbacks(_scanCallbacks, false);
    _scan->setActiveScan(true);
    _scan->setInterval(100);
    _scan->setWindow(99);

    _client = BLEDevice::createClient();
    if (_client == nullptr) {
        logError("begin", "Failed to create BLEClient");
        _stateManager.setError("BLE client init failed", static_cast<uint32_t>(millis()));
        return false;
    }

    if (_clientCallbacks == nullptr) {
        _clientCallbacks = new ClientCallbacks(*this);
    }
    _client->setClientCallbacks(_clientCallbacks);

    _initialized = true;
    Serial.println("[BLE] Initialized ESP32 BLE stack (BT 4.2 / BLE).");
    return true;
#else
    (void)deviceName;
    _initialized = true;
    return true;
#endif
}

bool BLEManager::isConnected() const {
#ifdef ARDUINO
    return _initialized && _stateManager.isConnected() && _client != nullptr && _client->isConnected();
#else
    return _initialized && _stateManager.isConnected();
#endif
}

bool BLEManager::requestScan(uint32_t nowMs) {
    if (!_initialized) {
        logError("requestScan", "BLEManager not initialized");
        return false;
    }
    if (_stateManager.getState() == ControllerState::ERROR) {
        _stateManager.recoverFromError(nowMs);
    }
    if (_stateManager.getState() != ControllerState::DISCONNECTED) {
        return false;
    }
    startScanInternal(nowMs);
    return _stateManager.getState() == ControllerState::SCANNING;
}

void BLEManager::disconnect(uint32_t nowMs, const char* reason) {
#ifdef ARDUINO
    if (_client != nullptr && _client->isConnected()) {
        _client->disconnect();
    }
    clearPendingDevice();
#endif
    _unexpectedDisconnectPending = false;
    _connectEstablishedPending = false;
    _connectedAddress.clear();
    _stateManager.onUnexpectedDisconnect(reason, nowMs);
}

void BLEManager::update(uint32_t nowMs) {
    if (!_initialized) {
        return;
    }

    if (_unexpectedDisconnectPending) {
        _unexpectedDisconnectPending = false;
        _connectedAddress.clear();
        logError("connection", "Unexpected BLE disconnection detected");
        _stateManager.onUnexpectedDisconnect("BLE link dropped", nowMs);
    }

    switch (_stateManager.getState()) {
        case ControllerState::DISCONNECTED:
            if (_autoReconnect &&
                _stateManager.shouldAttemptReconnect(nowMs,
                                                     config::BLE_RECONNECT_INTERVAL_MS,
                                                     config::BLE_ERROR_COOLDOWN_MS)) {
                startScanInternal(nowMs);
            }
            break;

        case ControllerState::ERROR:
            if (_autoReconnect &&
                _stateManager.shouldAttemptReconnect(nowMs,
                                                     config::BLE_RECONNECT_INTERVAL_MS,
                                                     config::BLE_ERROR_COOLDOWN_MS)) {
                if (_stateManager.recoverFromError(nowMs)) {
                    startScanInternal(nowMs);
                }
            }
            break;

        case ControllerState::SCANNING:
#ifdef ARDUINO
            if (_scanCompletePending) {
                _scanCompletePending = false;
                handleScanComplete(nowMs);
            } else if ((nowMs - _scanStartedAtMs) >= (config::BLE_SCAN_DURATION_SEC * 1000UL + 500UL)) {
                if (_scan != nullptr) {
                    _scan->stop();
                }
                handleScanComplete(nowMs);
            }
#else
            handleScanComplete(nowMs);
#endif
            break;

        case ControllerState::CONNECTING:
#ifdef ARDUINO
            if (_connectEstablishedPending || (_client != nullptr && _client->isConnected())) {
                _connectEstablishedPending = false;
                _stateManager.onConnected(nowMs);
                Serial.printf("[BLE] Connected to %s\n", _connectedAddress.c_str());
                logDiscoveredServices();
            } else if ((nowMs - _connectStartedAtMs) >= config::BLE_CONNECT_TIMEOUT_MS) {
                logError("connect", "Connection attempt timed out");
                clearPendingDevice();
                _stateManager.onConnectionFailed("BLE connect timeout", nowMs);
            }
#endif
            break;

        case ControllerState::CONNECTED:
#ifdef ARDUINO
            if (_client == nullptr || !_client->isConnected()) {
                _connectedAddress.clear();
                logError("monitor", "Client reported disconnected state");
                _stateManager.onUnexpectedDisconnect("BLE link lost", nowMs);
            }
#endif
            break;
    }
}

void BLEManager::startScanInternal(uint32_t nowMs) {
    if (!_stateManager.startScan(nowMs)) {
        return;
    }

    _scanStartedAtMs = nowMs;
    _scanCompletePending = false;

#ifdef ARDUINO
    clearPendingDevice();
    if (_scan == nullptr) {
        _stateManager.onConnectionFailed("BLEScan null", nowMs);
        return;
    }
    _scan->clearResults();
    Serial.printf("[BLE] Scanning for %lu s (filter='%s')...\n",
                  static_cast<unsigned long>(config::BLE_SCAN_DURATION_SEC),
                  _targetNamePrefix.c_str());
    const bool started = _scan->start(config::BLE_SCAN_DURATION_SEC, onScanCompleteStatic, false);
    if (!started) {
        logError("scan", "Failed to start async BLE scan");
        _stateManager.onConnectionFailed("BLE scan start failed", nowMs);
    }
#endif
}

void BLEManager::handleScanComplete(uint32_t nowMs) {
#ifdef ARDUINO
    if (_pendingDevice != nullptr) {
        attemptConnect(nowMs);
        return;
    }
    Serial.println("[BLE] Scan complete: no matching target selected.");
#endif
    _stateManager.onScanFinishedNoTarget(nowMs);
}

void BLEManager::attemptConnect(uint32_t nowMs) {
#ifdef ARDUINO
    if (_pendingDevice == nullptr || _client == nullptr) {
        _stateManager.onConnectionFailed("Missing pending device or client", nowMs);
        return;
    }

    if (!_stateManager.onDeviceFound(nowMs)) {
        clearPendingDevice();
        return;
    }

    _connectStartedAtMs = nowMs;
    _connectEstablishedPending = false;
    _unexpectedDisconnectPending = false;
    _connectedAddress = _pendingDevice->getAddress().toString();

    Serial.printf("[BLE] Connecting to %s...\n", _connectedAddress.c_str());
    const bool connected = _client->connect(_pendingDevice);
    clearPendingDevice();

    if (!connected) {
        _connectedAddress.clear();
        logError("connect", "BLEClient::connect returned false");
        _stateManager.onConnectionFailed("BLE connect failed", nowMs);
        return;
    }

    _stateManager.onConnected(nowMs);
    Serial.printf("[BLE] Connected to %s\n", _connectedAddress.c_str());
    logDiscoveredServices();
#else
    (void)nowMs;
#endif
}

void BLEManager::logError(const char* context, const char* detail) const {
#ifdef ARDUINO
    Serial.printf("[BLE][ERROR][%s] %s\n",
                  context != nullptr ? context : "unknown",
                  detail != nullptr ? detail : "unspecified");
#else
    (void)context;
    (void)detail;
#endif
}

#ifdef ARDUINO
void BLEManager::clearPendingDevice() {
    delete _pendingDevice;
    _pendingDevice = nullptr;
}

void BLEManager::logDiscoveredServices() {
    if (_client == nullptr || !_client->isConnected()) {
        return;
    }
    std::map<std::string, BLERemoteService*>* services = _client->getServices();
    if (services == nullptr || services->empty()) {
        Serial.println("[BLE][GATT] No GATT services enumerated.");
        return;
    }
    Serial.printf("[BLE][GATT] Enumerated %u service(s):\n",
                  static_cast<unsigned int>(services->size()));
    for (const auto& entry : *services) {
        Serial.printf("  - Service UUID: %s\n", entry.first.c_str());
    }
}

void BLEManager::onScanCompleteStatic(BLEScanResults /*results*/) {
    if (s_activeInstance != nullptr) {
        s_activeInstance->_scanCompletePending = true;
    }
}
#endif
