#include "CameraController.h"

#ifdef ARDUINO
#include <Arduino.h>
#endif

CameraController::CameraController(BLEManager& bleManager)
    : _bleManager(bleManager) {}

void CameraController::takePhoto() {
    executeUnverifiedCommand("takePhoto");
}

void CameraController::startRecording() {
    executeUnverifiedCommand("startRecording");
}

void CameraController::stopRecording() {
    executeUnverifiedCommand("stopRecording");
}

void CameraController::executeUnverifiedCommand(const char* commandName) {
    if (!_bleManager.isConnected()) {
        _lastResult = CameraCommandResult::NOT_CONNECTED;
#ifdef ARDUINO
        Serial.printf("[CAMERA] %s ignored: BLE is not connected (state=%s).\n",
                      commandName,
                      controllerStateToString(_bleManager.getState()));
#else
        (void)commandName;
#endif
        return;
    }

    if (!_protocolVerified) {
        _lastResult = CameraCommandResult::NOT_IMPLEMENTED_PROTOCOL_UNVERIFIED;
#ifdef ARDUINO
        Serial.printf("[CAMERA] %s stub: BLE link is active, but Insta360 Ace Pro 2 control protocol is unverified. No command sent.\n",
                      commandName);
#else
        (void)commandName;
#endif
        return;
    }

    _lastResult = CameraCommandResult::OK;
}
