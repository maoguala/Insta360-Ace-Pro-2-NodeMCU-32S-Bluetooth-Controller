#pragma once

#include <cstdint>
#include <string>

#include "config.h"
#include "definitions.h"
#include "system/StateManager.h"

#ifdef ARDUINO
#include <BLEAdvertisedDevice.h>
#include <BLEClient.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#endif

/**
 * @brief Manages ESP32 BLE initialization, device discovery, connection monitoring,
 *        disconnection handling, reconnection scheduling, and error reporting.
 *
 * Independent of button input logic. Does not assume or invent proprietary
 * Insta360 GATT UUIDs or command protocols.
 */
class BLEManager {
public:
    explicit BLEManager(StateManager& stateManager);
    ~BLEManager();

    bool begin(const char* deviceName = "Insta360-ESP32-Ctrl");
    void update(uint32_t nowMs);

    bool requestScan(uint32_t nowMs);
    void disconnect(uint32_t nowMs, const char* reason = "Requested disconnect");

    bool isInitialized() const { return _initialized; }
    bool isConnected() const;
    ControllerState getState() const { return _stateManager.getState(); }

    void setAutoReconnect(bool enabled) { _autoReconnect = enabled; }
    bool isAutoReconnectEnabled() const { return _autoReconnect; }

    void setTargetNamePrefix(const char* prefix);
    const char* getTargetNamePrefix() const { return _targetNamePrefix.c_str(); }
    const char* getConnectedDeviceAddress() const { return _connectedAddress.c_str(); }

private:
    void startScanInternal(uint32_t nowMs);
    void handleScanComplete(uint32_t nowMs);
    void attemptConnect(uint32_t nowMs);
    void logError(const char* context, const char* detail) const;

    StateManager& _stateManager;
    bool _initialized = false;
    bool _autoReconnect = true;
    std::string _targetNamePrefix;
    std::string _connectedAddress;

    uint32_t _scanStartedAtMs = 0;
    uint32_t _connectStartedAtMs = 0;

    volatile bool _unexpectedDisconnectPending = false;
    volatile bool _connectEstablishedPending = false;
    volatile bool _scanCompletePending = false;

#ifdef ARDUINO
    class ClientCallbacks;
    class ScanCallbacks;

    BLEScan* _scan = nullptr;
    BLEClient* _client = nullptr;
    BLEAdvertisedDevice* _pendingDevice = nullptr;
    ClientCallbacks* _clientCallbacks = nullptr;
    ScanCallbacks* _scanCallbacks = nullptr;

    void clearPendingDevice();
    void logDiscoveredServices();
    static void onScanCompleteStatic(BLEScanResults results);
    static BLEManager* s_activeInstance;
#endif
};
