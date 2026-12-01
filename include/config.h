#pragma once

#include <cstdint>

namespace config {

// ============================================================================
// GPIO Pin Mapping (NodeMCU-32S / ESP32)
// Verify physical pinout and board silkscreen before hardware assembly.
// ============================================================================
constexpr uint8_t PIN_BTN_PHOTO = 25;   // Photo shutter button (INPUT_PULLUP, active-low)
constexpr uint8_t PIN_BTN_RECORD = 26;  // Start video recording button (INPUT_PULLUP, active-low)
constexpr uint8_t PIN_BTN_STOP = 27;    // Stop video recording button (INPUT_PULLUP, active-low)
constexpr uint8_t PIN_STATUS_LED = 33;  // Optional external status LED (active-high)

// ============================================================================
// Button Timing & Electrical Configuration
// ============================================================================
constexpr bool BUTTON_ACTIVE_LOW = true;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 35;
constexpr uint32_t BUTTON_LONG_PRESS_MS = 800;

// ============================================================================
// Serial & Diagnostics
// ============================================================================
constexpr uint32_t SERIAL_BAUD_RATE = 115200;

// ============================================================================
// Bluetooth Low Energy (BLE) Configuration
// NOTE: ESP32 supports BLE 4.2; Insta360 Ace Pro 2 supports BLE 5.2.
// No proprietary UUIDs or command bytes are assumed or hardcoded here.
// ============================================================================
constexpr uint32_t BLE_SCAN_DURATION_SEC = 5;
constexpr uint32_t BLE_CONNECT_TIMEOUT_MS = 10000;
constexpr uint32_t BLE_RECONNECT_INTERVAL_MS = 5000;
constexpr uint32_t BLE_ERROR_COOLDOWN_MS = 8000;

// Optional name substring filter for Phase 2 authorized discovery.
// Leave empty ("") during initial BLE research to inspect all nearby advertisers,
// or set to a verified advertisement prefix after hardware scan testing.
constexpr const char* BLE_TARGET_NAME_PREFIX = "";

}  // namespace config
