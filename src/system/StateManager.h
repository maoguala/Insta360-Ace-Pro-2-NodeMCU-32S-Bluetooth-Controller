#pragma once

#include <cstddef>
#include <cstdint>

#include "definitions.h"

/**
 * @brief Manages controller connection lifecycle states and failure recovery.
 */
class StateManager {
public:
    static constexpr std::size_t MAX_ERROR_LEN = 96;

    StateManager();

    ControllerState getState() const { return _state; }
    ControllerState getPreviousState() const { return _previousState; }
    uint32_t getStateEnteredAtMs() const { return _stateEnteredAtMs; }
    uint32_t getConsecutiveFailures() const { return _consecutiveFailures; }
    const char* getLastError() const { return _lastError; }
    bool isConnected() const { return _state == ControllerState::CONNECTED; }

    bool startScan(uint32_t nowMs);
    bool onDeviceFound(uint32_t nowMs);
    bool onScanFinishedNoTarget(uint32_t nowMs);
    bool onConnected(uint32_t nowMs);
    bool onConnectionFailed(const char* reason, uint32_t nowMs);
    bool onUnexpectedDisconnect(const char* reason, uint32_t nowMs);
    void setError(const char* reason, uint32_t nowMs);
    bool recoverFromError(uint32_t nowMs);
    void reset(uint32_t nowMs);

    /**
     * @brief Returns true when enough time has elapsed in DISCONNECTED or ERROR to retry scanning.
     */
    bool shouldAttemptReconnect(uint32_t nowMs,
                                uint32_t reconnectIntervalMs,
                                uint32_t errorCooldownMs) const;

private:
    void transitionTo(ControllerState nextState, uint32_t nowMs);
    void copyError(const char* reason);

    ControllerState _state = ControllerState::DISCONNECTED;
    ControllerState _previousState = ControllerState::DISCONNECTED;
    uint32_t _stateEnteredAtMs = 0;
    uint32_t _consecutiveFailures = 0;
    char _lastError[MAX_ERROR_LEN] = {0};
};
