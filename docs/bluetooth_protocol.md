# Bluetooth Protocol Research & Verification

## 1. Hardware & Link-Layer Compatibility

| Device | Bluetooth Specification | Notes |
|---|---|---|
| NodeMCU-32S (ESP32) | Bluetooth 4.2 BR/EDR + BLE | No BLE 5.0+ coded PHY / 2M PHY / extended advertising |
| Insta360 Ace Pro 2 | Bluetooth 5.2 (BLE) | Backward-compatible at link layer for standard 1M PHY BLE, subject to camera advertising & pairing rules |

> **Important:** Link-layer BLE compatibility does **not** guarantee application-layer protocol compatibility or open third-party remote control access.

## 2. Official Documentation & SDK Findings

Based on official Insta360 developer resources (`https://www.insta360.com/sdk/apply` and `Insta360Develop/Insta360-Developer_Docs`):

1. **Closed Low-Level BLE Protocol:** Insta360 does not publish a public raw BLE GATT service/characteristic or command packet specification for third-party microcontrollers.
2. **Official Camera SDK (V2.x):**
   - Official remote control for the Ace/X/GO series is provided through Insta360's **Camera SDK**, which requires an approved developer application.
   - **Mobile SDKs (Android / iOS):** Support BLE discovery (`scan()`, `bleWakeUp()`, `connectBle()`) and Wi-Fi control sessions (`connectWiFi()`) through closed/compiled SDK binaries.
   - **Desktop C++ SDK (Windows / Linux):** Officially supports USB connections rather than standalone third-party BLE control.
3. **Third-Party BLE Peripheral Support:** There is currently no publicly documented, officially supported raw GATT command table for bare-metal ESP32 microcontrollers to control the Insta360 Ace Pro 2.

## 3. Policy on Unverified Protocols

Per project rules in `AGENTS.md`:
- **Never** invent or guess UUIDs, GATT characteristics, packet headers, protobuf schemas, or command bytes.
- `BLEManager` is limited to standard BLE initialization, passive/active scanning, logging observed advertisement metadata, and generic connection lifecycle management.
- `CameraController::takePhoto()`, `startRecording()`, and `stopRecording()` remain safe unverified stubs (`CameraCommandResult::NOT_IMPLEMENTED_PROTOCOL_UNVERIFIED`) until authorized documentation or verified testing confirms a supported protocol.

## 4. Phase 2 Authorized Testing Checklist

When running Phase 2 BLE discovery with physical hardware:

- [ ] Flash `nodemcu-32s` firmware and open Serial Monitor at `115200` baud.
- [ ] Power on Insta360 Ace Pro 2 (check both active and standby/wake states).
- [ ] Observe `BLEManager` scan output for:
  - Advertised device name (if present)
  - Advertiser address & address type (public vs random/resolvable)
  - RSSI
  - Advertised Service UUIDs (16-bit / 128-bit)
- [ ] Document any verified findings below with date, firmware version, and source.

## 5. Verified Protocol Log

_No verified GATT services, characteristics, or command formats documented yet._
