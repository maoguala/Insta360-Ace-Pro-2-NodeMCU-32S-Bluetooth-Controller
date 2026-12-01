#pragma once

#include <cstdint>

#include "config.h"
#include "definitions.h"

/**
 * @brief Debounced physical push-button driver with short/long press detection.
 *
 * Intentionally decoupled from Bluetooth and camera logic.
 */
class Button {
public:
    Button(uint8_t pin,
           bool activeLow = config::BUTTON_ACTIVE_LOW,
           uint32_t debounceMs = config::BUTTON_DEBOUNCE_MS,
           uint32_t longPressMs = config::BUTTON_LONG_PRESS_MS);

    /**
     * @brief Configures the GPIO pin mode on Arduino hardware.
     */
    void begin();

    /**
     * @brief Samples the hardware pin using Arduino millis()/digitalRead().
     */
    ButtonEvent update();

    /**
     * @brief Deterministic state-machine update using caller-supplied clock and raw pin level.
     *
     * @param nowMs Current monotonic timestamp in milliseconds.
     * @param rawPinHigh Raw electrical pin level (true = HIGH, false = LOW).
     * @return Primary ButtonEvent emitted on this tick, or ButtonEvent::NONE.
     */
    ButtonEvent update(uint32_t nowMs, bool rawPinHigh);

    bool isPressed() const { return _stablePressed; }
    bool justPressed() const { return _justPressed; }
    bool justReleased() const { return _justReleased; }
    bool justShortPressed() const { return _justShortPressed; }
    bool justLongPressed() const { return _justLongPressed; }
    ButtonEvent lastEvent() const { return _lastEvent; }
    uint8_t pin() const { return _pin; }

private:
    uint8_t _pin;
    bool _activeLow;
    uint32_t _debounceMs;
    uint32_t _longPressMs;

    bool _initialized = false;
    bool _lastRawPressed = false;
    bool _stablePressed = false;
    bool _longPressTriggered = false;

    bool _justPressed = false;
    bool _justReleased = false;
    bool _justShortPressed = false;
    bool _justLongPressed = false;

    uint32_t _lastDebounceTimeMs = 0;
    uint32_t _pressStartTimeMs = 0;
    ButtonEvent _lastEvent = ButtonEvent::NONE;
};
