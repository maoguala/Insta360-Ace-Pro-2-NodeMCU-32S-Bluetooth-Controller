#pragma once

#include <cstdint>

enum class ControllerState : uint8_t {
    DISCONNECTED,
    SCANNING,
    CONNECTING,
    CONNECTED,
    ERROR
};

enum class ButtonEvent : uint8_t {
    NONE,
    PRESSED,
    SHORT_PRESS,
    LONG_PRESS,
    RELEASED
};

enum class CameraCommandResult : uint8_t {
    OK,
    NOT_CONNECTED,
    NOT_IMPLEMENTED_PROTOCOL_UNVERIFIED,
    TRANSPORT_ERROR
};

inline const char* controllerStateToString(ControllerState state) {
    switch (state) {
        case ControllerState::DISCONNECTED:
            return "DISCONNECTED";
        case ControllerState::SCANNING:
            return "SCANNING";
        case ControllerState::CONNECTING:
            return "CONNECTING";
        case ControllerState::CONNECTED:
            return "CONNECTED";
        case ControllerState::ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

inline const char* buttonEventToString(ButtonEvent event) {
    switch (event) {
        case ButtonEvent::NONE:
            return "NONE";
        case ButtonEvent::PRESSED:
            return "PRESSED";
        case ButtonEvent::SHORT_PRESS:
            return "SHORT_PRESS";
        case ButtonEvent::LONG_PRESS:
            return "LONG_PRESS";
        case ButtonEvent::RELEASED:
            return "RELEASED";
        default:
            return "UNKNOWN";
    }
}
