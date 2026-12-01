#include <Arduino.h>

#include "bluetooth/BLEManager.h"
#include "camera/CameraController.h"
#include "config.h"
#include "definitions.h"
#include "hardware/Button.h"
#include "system/StateManager.h"

namespace {

StateManager stateManager;
BLEManager bleManager(stateManager);
CameraController cameraController(bleManager);

Button photoButton(config::PIN_BTN_PHOTO);
Button recordButton(config::PIN_BTN_RECORD);
Button stopButton(config::PIN_BTN_STOP);

ControllerState lastLoggedState = ControllerState::DISCONNECTED;

void updateStatusLed(ControllerState state, uint32_t nowMs) {
    bool ledOn = false;

    switch (state) {
        case ControllerState::DISCONNECTED: {
            // Brief pulse every 1000 ms
            ledOn = (nowMs % 1000UL) < 100UL;
            break;
        }
        case ControllerState::SCANNING: {
            // Medium 400 ms blink
            ledOn = (nowMs % 400UL) < 200UL;
            break;
        }
        case ControllerState::CONNECTING: {
            // Fast 160 ms blink
            ledOn = (nowMs % 160UL) < 80UL;
            break;
        }
        case ControllerState::CONNECTED: {
            ledOn = true;
            break;
        }
        case ControllerState::ERROR: {
            // Double-flash error pattern every 1200 ms
            const uint32_t phase = nowMs % 1200UL;
            ledOn = (phase < 100UL) || (phase >= 220UL && phase < 320UL);
            break;
        }
    }

    digitalWrite(config::PIN_STATUS_LED, ledOn ? HIGH : LOW);
}

void logStateTransitionIfChanged() {
    const ControllerState current = stateManager.getState();
    if (current != lastLoggedState) {
        Serial.printf("[STATE] %s -> %s",
                      controllerStateToString(lastLoggedState),
                      controllerStateToString(current));
        if (current == ControllerState::ERROR || current == ControllerState::DISCONNECTED) {
            const char* err = stateManager.getLastError();
            if (err != nullptr && err[0] != '\0') {
                Serial.printf(" (reason: %s)", err);
            }
        }
        Serial.println();
        lastLoggedState = current;
    }
}

void handleButtonAction(const char* label, Button& button, void (CameraController::*shortAction)(), uint32_t nowMs) {
    const ButtonEvent event = button.update();
    if (event == ButtonEvent::NONE) {
        return;
    }

    Serial.printf("[BTN] %s -> %s\n", label, buttonEventToString(event));

    if (event == ButtonEvent::SHORT_PRESS) {
        (cameraController.*shortAction)();
    } else if (event == ButtonEvent::LONG_PRESS && button.pin() == config::PIN_BTN_STOP) {
        Serial.println("[SYS] Long-press on Stop button: requesting fresh BLE scan.");
        if (bleManager.isConnected()) {
            bleManager.disconnect(nowMs, "User requested rescan");
        }
        bleManager.requestScan(nowMs);
    }
}

}  // namespace

void setup() {
    Serial.begin(config::SERIAL_BAUD_RATE);
    delay(200);

    Serial.println();
    Serial.println("==========================================");
    Serial.println(" Insta360 Ace Pro 2 x NodeMCU-32S Control ");
    Serial.println("==========================================");

    pinMode(config::PIN_STATUS_LED, OUTPUT);
    digitalWrite(config::PIN_STATUS_LED, LOW);

    photoButton.begin();
    recordButton.begin();
    stopButton.begin();

    if (bleManager.begin()) {
        bleManager.requestScan(static_cast<uint32_t>(millis()));
    }
}

void loop() {
    const uint32_t nowMs = static_cast<uint32_t>(millis());

    handleButtonAction("PHOTO", photoButton, &CameraController::takePhoto, nowMs);
    handleButtonAction("RECORD", recordButton, &CameraController::startRecording, nowMs);
    handleButtonAction("STOP", stopButton, &CameraController::stopRecording, nowMs);

    bleManager.update(nowMs);
    logStateTransitionIfChanged();
    updateStatusLed(stateManager.getState(), nowMs);
}
