# Insta360 Ace Pro 2 × NodeMCU-32S Bluetooth Controller

A modular ESP32 (NodeMCU-32S) firmware project designed to serve as a compact physical push-button Bluetooth Low Energy (BLE) controller for an Insta360 Ace Pro 2 action camera.

> **Protocol Status:** Unverified. No proprietary BLE UUIDs, GATT characteristics, packet formats, or command bytes are assumed or implemented. `CameraController` currently provides safe mock/interface stubs until an official or authorized BLE protocol is verified.

## Hardware Target

- **Board:** NodeMCU-32S (ESP32, Bluetooth 4.2 / BLE)
- **Framework:** Arduino via PlatformIO (`-std=gnu++17`)
- **Inputs:** 3 tactile push buttons (`INPUT_PULLUP`, common `GND`)
- **Output:** Status LED on `GPIO 33`

### GPIO Pinout (`include/config.h`)

| Component | GPIO | Mode | Notes |
|---|---:|---|---|
| Photo Button | 25 | `INPUT_PULLUP` | Active-low to `GND` |
| Record Button | 26 | `INPUT_PULLUP` | Active-low to `GND` |
| Stop Button | 27 | `INPUT_PULLUP` | Active-low to `GND` |
| Status LED | 33 | `OUTPUT` | Active-high via current-limiting resistor |

## Software Architecture

```text
include/
├── config.h             # GPIO pins, debounce/timing, BLE parameters
└── definitions.h        # Shared enums (ControllerState, ButtonEvent, CameraCommandResult)
src/
├── main.cpp             # Application loop, wiring buttons -> state/BLE/camera & status LED
├── hardware/            # Debounced Button driver (short/long press, release, no BLE coupling)
├── bluetooth/           # BLEManager (init, scan, connect, monitor, reconnect, error handling)
├── camera/              # CameraController (takePhoto, startRecording, stopRecording stubs)
└── system/              # StateManager (ControllerState transitions, error & reconnect tracking)
test/
├── test_button/         # Unit tests for Button debouncing, short/long press, and deduplication
└── test_state/          # Unit tests for ControllerState transitions and failure recovery
docs/
├── hardware.md          # Electrical wiring, power, and GPIO verification notes
├── bluetooth_protocol.md# BLE compatibility notes and Phase 2 verification checklist
└── development_log.md   # Engineering log across project phases
```

## Build & Test (PlatformIO)

```bash
# Build firmware for NodeMCU-32S
pio run -e nodemcu-32s

# Flash and monitor serial output (115200 baud)
pio run -e nodemcu-32s -t upload -t monitor

# Run native unit tests
pio test -e native
```

## Development Phases

1. **Phase 1 — Hardware Initialization:** GPIO setup, serial diagnostics, button debouncing, short/long press verification.
2. **Phase 2 — BLE Research:** ESP32 BLE scanning, Insta360 Ace Pro 2 advertisement inspection, official SDK/GATT verification.
3. **Phase 3 — Verified Control Integration:** Implement verified camera commands inside `CameraController` only after protocol confirmation.
