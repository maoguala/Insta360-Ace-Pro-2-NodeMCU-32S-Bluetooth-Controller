#include "Button.h"

#ifdef ARDUINO
#include <Arduino.h>
#endif

Button::Button(uint8_t pin, bool activeLow, uint32_t debounceMs, uint32_t longPressMs)
    : _pin(pin),
      _activeLow(activeLow),
      _debounceMs(debounceMs),
      _longPressMs(longPressMs) {}

void Button::begin() {
#ifdef ARDUINO
    pinMode(_pin, _activeLow ? INPUT_PULLUP : INPUT);
#endif
    _initialized = false;
    _lastRawPressed = false;
    _stablePressed = false;
    _longPressTriggered = false;
    _justPressed = false;
    _justReleased = false;
    _justShortPressed = false;
    _justLongPressed = false;
    _lastDebounceTimeMs = 0;
    _pressStartTimeMs = 0;
    _lastEvent = ButtonEvent::NONE;
}

ButtonEvent Button::update() {
#ifdef ARDUINO
    const bool rawPinHigh = (digitalRead(_pin) == HIGH);
    return update(static_cast<uint32_t>(millis()), rawPinHigh);
#else
    return ButtonEvent::NONE;
#endif
}

ButtonEvent Button::update(uint32_t nowMs, bool rawPinHigh) {
    _justPressed = false;
    _justReleased = false;
    _justShortPressed = false;
    _justLongPressed = false;

    const bool rawPressed = _activeLow ? !rawPinHigh : rawPinHigh;

    if (!_initialized) {
        _initialized = true;
        _lastRawPressed = rawPressed;
        _lastDebounceTimeMs = nowMs;
        _lastEvent = ButtonEvent::NONE;
        return ButtonEvent::NONE;
    }

    if (rawPressed != _lastRawPressed) {
        _lastRawPressed = rawPressed;
        _lastDebounceTimeMs = nowMs;
    }

    ButtonEvent emitted = ButtonEvent::NONE;

    if ((nowMs - _lastDebounceTimeMs) >= _debounceMs && rawPressed != _stablePressed) {
        _stablePressed = rawPressed;

        if (_stablePressed) {
            _pressStartTimeMs = nowMs;
            _longPressTriggered = false;
            _justPressed = true;
            emitted = ButtonEvent::PRESSED;
        } else {
            _justReleased = true;
            if (!_longPressTriggered) {
                _justShortPressed = true;
                emitted = ButtonEvent::SHORT_PRESS;
            } else {
                emitted = ButtonEvent::RELEASED;
            }
        }
    } else if (_stablePressed && !_longPressTriggered && (nowMs - _pressStartTimeMs) >= _longPressMs) {
        _longPressTriggered = true;
        _justLongPressed = true;
        emitted = ButtonEvent::LONG_PRESS;
    }

    _lastEvent = emitted;
    return emitted;
}
