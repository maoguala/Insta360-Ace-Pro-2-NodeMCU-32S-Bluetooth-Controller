# AGENTS.md

# Project: Insta360 Ace Pro 2 × NodeMCU-32S Bluetooth Controller

## 1. Project Description

Develop a physical Bluetooth controller using NodeMCU-32S (ESP32) to control an Insta360 Ace Pro 2 action camera.

The controller uses physical push buttons to trigger camera operations.

### Primary Objectives

- Take photos.
- Start video recording.
- Stop video recording.
- Establish wireless communication with Insta360 Ace Pro 2.
- Maintain a compact hardware design.
- Provide stable and maintainable firmware.

The device is intended to be an external camera accessory.

## 2. Hardware Configuration

### Main Controller

- Board: NodeMCU-32S
- MCU: ESP32
- Framework: Arduino
- Programming Language: C++
- Development Environment: PlatformIO

### Hardware Components

- NodeMCU-32S
- Physical push buttons
- Rechargeable battery
- Battery protection circuit
- Voltage regulator
- Optional status LED
- Compact enclosure

### GPIO Configuration

Keep all GPIO definitions inside:

`include/config.h`

Suggested initial configuration:

| Component | GPIO |
|---|---:|
| Photo Button | GPIO 25 |
| Record Button | GPIO 26 |
| Stop Button | GPIO 27 |
| Status LED | GPIO 33 |

Use INPUT_PULLUP where appropriate.

Button connections should use a common GND.

Verify GPIO availability and board pin mapping before hardware assembly.

## 3. Bluetooth Architecture

### Bluetooth Technology

Use Bluetooth Low Energy (BLE) as the initial communication research target.

Important hardware limitation:

The original ESP32 used by NodeMCU-32S supports Bluetooth 4.2 and BLE.

Insta360 Ace Pro 2 supports BLE 5.2.

Do not assume that BLE version compatibility guarantees application protocol compatibility.

### BLEManager Responsibilities

- Initialize BLE.
- Scan nearby devices.
- Identify the camera.
- Manage connections.
- Monitor connection status.
- Handle disconnections.
- Implement reconnection logic.
- Report communication errors.

### Protocol Verification

Before implementing camera commands:

1. Review official Insta360 documentation.
2. Identify officially supported remote-control interfaces.
3. Determine whether third-party BLE peripherals are supported.
4. Verify available GATT services and characteristics through authorized testing.
5. Document all verified protocol information.

Never invent UUIDs, GATT characteristics, packet formats, or command codes.

## 4. Software Architecture

Use modular programming.

Separate hardware input, Bluetooth communication, camera control, and application state.

### Project Structure

```text
Insta360-ESP32-Controller/
│
├── AGENTS.md
├── README.md
├── platformio.ini
│
├── include/
│   ├── config.h
│   └── definitions.h
│
├── src/
│   ├── main.cpp
│   │
│   ├── hardware/
│   │   ├── Button.h
│   │   └── Button.cpp
│   │
│   ├── bluetooth/
│   │   ├── BLEManager.h
│   │   └── BLEManager.cpp
│   │
│   ├── camera/
│   │   ├── CameraController.h
│   │   └── CameraController.cpp
│   │
│   └── system/
│       ├── StateManager.h
│       └── StateManager.cpp
│
├── test/
│   ├── test_button/
│   └── test_state/
│
└── docs/
    ├── hardware.md
    ├── bluetooth_protocol.md
    └── development_log.md
```

## 5. Functional Requirements

### 5.1 Button Module

Implement:

- Button press detection.
- Button release detection.
- Software debouncing.
- Short press detection.
- Long press detection.
- Duplicate event prevention.

Button handling must not directly implement BLE communication.

### 5.2 BLE Module

Implement:

- BLE initialization.
- Device scanning.
- Connection management.
- Connection monitoring.
- Reconnection handling.
- Error handling.

Keep BLE functionality independent from button logic.

### 5.3 Camera Controller

Create an abstraction for camera commands.

Required interfaces:

```cpp
void takePhoto();
void startRecording();
void stopRecording();
```

These functions must only execute verified camera commands.

Until a compatible protocol has been confirmed, implement these functions as interfaces or mock functions.

Do not pretend that a successful BLE connection means camera control is working.

### 5.4 State Management

Use an enum class to manage device states.

```cpp
enum class ControllerState {
    DISCONNECTED,
    SCANNING,
    CONNECTING,
    CONNECTED,
    ERROR
};
```

The state manager must handle connection failures and unexpected disconnections.

## 6. Development Environment

Use PlatformIO.

Suggested platformio.ini:

```ini
[env:nodemcu-32s]
platform = espressif32
board = nodemcu-32s
framework = arduino

monitor_speed = 115200

build_flags =
    -std=gnu++17
```

Select compatible BLE libraries only after verifying their support for the ESP32 Arduino framework version.

## 7. Development Phases

### Phase 1: Hardware Initialization

- Configure NodeMCU-32S.
- Verify USB programming.
- Test Serial Monitor.
- Configure GPIO.
- Test physical buttons.
- Implement debouncing.

### Phase 2: BLE Research

- Confirm ESP32 BLE functionality.
- Scan nearby BLE devices.
-