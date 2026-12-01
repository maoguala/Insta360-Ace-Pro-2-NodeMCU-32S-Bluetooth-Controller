#pragma once

#include "bluetooth/BLEManager.h"
#include "definitions.h"

/**
 * @brief High-level camera command abstraction for the Insta360 Ace Pro 2.
 *
 * Commands execute ONLY when a verified official/authorized protocol is
 * implemented. Until then, all actions operate as safe stubs and never claim
 * that a BLE link implies working camera control.
 */
class CameraController {
public:
    explicit CameraController(BLEManager& bleManager);

    void takePhoto();
    void startRecording();
    void stopRecording();

    bool isProtocolVerified() const { return _protocolVerified; }
    CameraCommandResult getLastResult() const { return _lastResult; }

private:
    void executeUnverifiedCommand(const char* commandName);

    BLEManager& _bleManager;
    bool _protocolVerified = false;
    CameraCommandResult _lastResult = CameraCommandResult::NOT_IMPLEMENTED_PROTOCOL_UNVERIFIED;
};
