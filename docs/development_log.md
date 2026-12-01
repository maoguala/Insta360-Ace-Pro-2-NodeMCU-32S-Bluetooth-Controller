# Development Log

## 2026-12-01 — Initial Project Scaffolding

### Completed
- Created modular PlatformIO project layout matching `AGENTS.md`:
  - `platformio.ini` configured for `nodemcu-32s` (`espressif32`, `arduino`, `-std=gnu++17`, `115200` baud) and a `native` test environment.
  - `include/config.h` centralizing GPIO pins (`25`, `26`, `27`, `33`), debounce/long-press timings, and BLE scan/reconnect intervals.
  - `include/definitions.h` defining `ControllerState`, `ButtonEvent`, and `CameraCommandResult`.
  - `src/hardware/Button.{h,cpp}` implementing debounced press/release/short-press/long-press detection with duplicate event suppression and zero BLE coupling.
  - `src/system/StateManager.{h,cpp}` implementing validated `ControllerState` transitions, failure tracking, and reconnect eligibility.
  - `src/bluetooth/BLEManager.{h,cpp}` implementing ESP32 BLE lifecycle, device scanning/logging, connection monitoring, and reconnection scheduling without unverified UUIDs.
  - `src/camera/CameraController.{h,cpp}` implementing safe command interfaces (`takePhoto`, `startRecording`, `stopRecording`) gated on protocol verification.
  - `src/main.cpp` integrating buttons, state/BLE management, camera controller stubs, and non-blocking status LED feedback.
  - `test/test_button/` and `test/test_state/` unit tests covering button state machine and controller state transitions.
  - `docs/hardware.md` and `docs/bluetooth_protocol.md`.

### Next Steps
1. Verify physical NodeMCU-32S USB flashing and Serial Monitor output (`Phase 1`).
2. Wire push buttons and status LED on a breadboard and validate debounce/long-press behavior.
3. Run Phase 2 BLE scanning near an Insta360 Ace Pro 2 and review official Insta360 SDK eligibility.
