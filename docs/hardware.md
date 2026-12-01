# Hardware Design & Pin Mapping

## Main Controller

- **Board:** NodeMCU-32S
- **SoC:** ESP32 (ESP-WROOM-32 module, Bluetooth 4.2 + BLE, Wi-Fi)
- **Logic Level:** 3.3V (GPIO pins are **not** 5V-tolerant)

## GPIO Assignments (`include/config.h`)

| Component | GPIO | Direction / Mode | Active Level | Notes |
|---|---:|---|---|---|
| Photo Button | GPIO 25 | `INPUT_PULLUP` | Low (`0V`) | Safe ADC2/DAC1 digital I/O; no boot strapping conflict |
| Record Button | GPIO 26 | `INPUT_PULLUP` | Low (`0V`) | Safe digital I/O; no boot strapping conflict |
| Stop Button | GPIO 27 | `INPUT_PULLUP` | Low (`0V`) | Safe digital I/O; no boot strapping conflict |
| Status LED | GPIO 33 | `OUTPUT` | High (`3.3V`) | Safe digital I/O; use 220Ω–470Ω series resistor |

> **Pre-Assembly Check:** Always verify the silkscreen labels on your specific NodeMCU-32S revision (`G25`, `G26`, `G27`, `G33`) with a multimeter before soldering. Avoid strapping pins (`GPIO 0`, `GPIO 2`, `GPIO 5`, `GPIO 12`, `GPIO 15`) and flash SPI pins (`GPIO 6–11`).

## Wiring Schematic

```text
NodeMCU-32S                         External Components
-----------                         -------------------
GPIO 25  o----[ Photo Button  ]----o GND
GPIO 26  o----[ Record Button ]----o GND
GPIO 27  o----[ Stop Button   ]----o GND

GPIO 33  o----[ 330 Ohm ]----|>|---o GND   (Status LED: Anode -> Resistor -> GPIO 33, Cathode -> GND)
```

- All push buttons share a common `GND` return.
- Internal pull-up resistors (`INPUT_PULLUP`) hold each button pin at `3.3V` when idle.
- Software debouncing (`35 ms` default in `include/config.h`) suppresses mechanical contact bounce.

## Power Subsystem (Portable Enclosure Target)

- **Battery:** Single-cell Li-Po / Li-Ion (`3.7V` nominal, `4.2V` max).
- **Protection Circuit:** Dedicated BMS/protection IC (over-charge, over-discharge, over-current, short-circuit protection — e.g., DW01A + FS8205A or integrated charger/protector module).
- **Voltage Regulation:** Low-dropout (LDO) 3.3V regulator (e.g., ≥ 500 mA peak capability for ESP32 RF TX bursts) feeding the `3V3` rail, **or** a regulated 5V boost stage into `VIN`/`5V` depending on board power architecture. Never supply > 3.6V directly to `3V3`.
- **Decoupling:** Place bulk capacitance (e.g., 100 µF–470 µF) near the ESP32 power rails to prevent brownout resets during BLE radio bursts.

## Status LED Patterns

| Controller State | LED Behavior |
|---|---|
| `DISCONNECTED` | Slow blink (`1000 ms` period, brief pulse) |
| `SCANNING` | Medium blink (`400 ms` period, 50% duty) |
| `CONNECTING` | Fast blink (`160 ms` period, 50% duty) |
| `CONNECTED` | Solid ON |
| `ERROR` | Double-flash error cadence |
