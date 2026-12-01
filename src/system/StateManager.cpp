#include "StateManager.h"

#include <cstring>

StateManager::StateManager() {
    _lastError[0] = '\0';
}

void StateManager::transitionTo(ControllerState nextState, uint32_t nowMs) {
    if (_state != nextState) {
        _previousState = _state;
        _state = nextState;
        _stateEnteredAtMs = nowMs;
    }
}

void StateManager::copyError(const char* reason) {
    if (reason == nullptr) {
        _lastError[0] = '\0';
        return;
    }
    std::strncpy(_lastError, reason, MAX_ERROR_LEN - 1);
    _lastError[MAX_ERROR_LEN - 1] = '\0';
}

bool StateManager::startScan(uint32_t nowMs) {
    if (_state != ControllerState::DISCONNECTED && _state != ControllerState::ERROR) {
        return false;
    }
    transitionTo(ControllerState::SCANNING, nowMs);
    return true;
}

bool StateManager::onDeviceFound(uint32_t nowMs) {
    if (_state != ControllerState::SCANNING) {
        return false;
    }
    transitionTo(ControllerState::CONNECTING, nowMs);
    return true;
}

bool StateManager::onScanFinishedNoTarget(uint32_t nowMs) {
    if (_state != ControllerState::SCANNING) {
        return false;
    }
    transitionTo(ControllerState::DISCONNECTED, nowMs);
    return true;
}

bool StateManager::onConnected(uint32_t nowMs) {
    if (_state != ControllerState::CONNECTING) {
        return false;
    }
    _consecutiveFailures = 0;
    _lastError[0] = '\0';
    transitionTo(ControllerState::CONNECTED, nowMs);
    return true;
}

bool StateManager::onConnectionFailed(const char* reason, uint32_t nowMs) {
    if (_state != ControllerState::CONNECTING && _state != ControllerState::SCANNING) {
        return false;
    }
    ++_consecutiveFailures;
    copyError(reason != nullptr ? reason : "Connection failed");
    transitionTo(ControllerState::ERROR, nowMs);
    return true;
}

bool StateManager::onUnexpectedDisconnect(const char* reason, uint32_t nowMs) {
    if (_state == ControllerState::CONNECTED) {
        copyError(reason != nullptr ? reason : "Unexpected BLE disconnect");
        transitionTo(ControllerState::DISCONNECTED, nowMs);
        return true;
    }
    if (_state == ControllerState::CONNECTING) {
        ++_consecutiveFailures;
        copyError(reason != nullptr ? reason : "Disconnected while connecting");
        transitionTo(ControllerState::ERROR, nowMs);
        return true;
    }
    return false;
}

void StateManager::setError(const char* reason, uint32_t nowMs) {
    ++_consecutiveFailures;
    copyError(reason != nullptr ? reason : "Unknown controller error");
    transitionTo(ControllerState::ERROR, nowMs);
}

bool StateManager::recoverFromError(uint32_t nowMs) {
    if (_state != ControllerState::ERROR) {
        return false;
    }
    transitionTo(ControllerState::DISCONNECTED, nowMs);
    return true;
}

void StateManager::reset(uint32_t nowMs) {
    _consecutiveFailures = 0;
    _lastError[0] = '\0';
    _previousState = _state;
    _state = ControllerState::DISCONNECTED;
    _stateEnteredAtMs = nowMs;
}

bool StateManager::shouldAttemptReconnect(uint32_t nowMs,
                                          uint32_t reconnectIntervalMs,
                                          uint32_t errorCooldownMs) const {
    if (_state == ControllerState::DISCONNECTED) {
        return (nowMs - _stateEnteredAtMs) >= reconnectIntervalMs;
    }
    if (_state == ControllerState::ERROR) {
        return (nowMs - _stateEnteredAtMs) >= errorCooldownMs;
    }
    return false;
}
