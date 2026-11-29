# ElevonFC 550

A custom 550mm foam board delta-wing RC aircraft made using **Seeed Studio XIAO ESP32-C3** featuring a **200 Hz stabilization loop**,
 **auto-launch assist**, and a **TX-switched Wi Fi field-tuning portal**(`192.168.4.1`).

---

## Main Features
- **200 Hz Flight Control loop** Complementary filter (`98%` gyro/ `2%` accelerometer) using an MPU6050 with I2C.

- **3 Flight Modes on CH5**
  - **Manual:** Direct elevon mixing with reflex trim.
  - **Stabilized:** Angle-mode roll/pitch stabilization.
  - **Auto-Launch Assist:** Detects hand-launch (`> 1.8 G` with throttle `> 1350 µs`), holds a `12°` climb at `≥ 1650 µs` throttle for `2.5 s`, then hands off smoothly to stabilized flight.
- **Wi-Fi Config Portal (`192.168.4.1`):**
  - Wi-Fi radio stays completely **OFF** during flight.
  - Flipping **CH7** high with throttle at minimum (`< 1100 µs`) to start the AP (`ElevonFC-550` / `12345678`) with a **hard ESC motor lockout (`1000 µs`)**.
  - Tune left/right servo centers, direction reversal, flying-wing reflex, and Roll/Pitch PD gains live from a phone browser.
  - One-tap **MPU6050 Level Calibration** and **ESP32 Flash (`Preferences`)** persistence.
  - Modular UI stored in `web_ui.h` for easy customization.
- **Safety and Telemetry:** Signal-loss failsafe which cuts motor to `1000µs` and levels wing, 3S battery voltage monitor with low battery buzzer, and TX-triggered lost-model buzzer on CH6.

---

## Airframe Specs

| Parameter | Dimension |
| :--- | :--- |
| **Wingspan** | 550 mm |
| **Material / Thickness** | 5 mm Foam Board |
| **Trailing Edge (per side)** | 203 mm |
| **Elevon Cutouts** | 180 mm (hinge line) × 35 mm (chord) |
| **Winglets** | Dual vertical tip winglets |
| **Motor Mount** | Rear center brushless motor notch |

3D CAD files (`.stl`) are located in `/CAD`.

---
## Hardware and Bill of Materials (BOM)

| Component | Specification / Model | Qty |
| :--- | :--- | :---: |
| **Flight Controller MCU** | Seeed Studio XIAO ESP32-C3 | 1 |
| **IMU Sensor** | MPU6050 (GY-521, I2C `0x68`) | 1 |
| **RC Receiver** | FlySky FS-X8M (iBUS) | 1 |
| **RC Transmitter** | FlySky FS-i6 Nova (or any iBUS TX) | 1 |
| **ESC** | 30A Brushless ESC with 5V BEC | 1 |
| **Motor** | 2204 / 2205 Brushless Outrunner | 1 |
| **Elevon Servos** | SG90 9g Micro Servo | 2 |
| **Buzzer** | 5V Active Buzzer | 1 |
| **Voltage Divider** | Resistor divider (`VBAT_DIV = 5.7`) for 3S LiPo | 1 |
| **Battery** | 3S 11.1V LiPo | 1 |

---

## Wiring and Pinout (XIAO ESP32-C3)

Fritzing wiring files and `BOM.csv` are located in `/PCB`.

> **Note on the Fritzing Diagram:** Because exact custom Fritzing parts were unavailable for a few RC components, the visual diagram in `/PCB` uses stand-in parts and is not visually exact. However, cross-referencing `PCB/BOM.csv` and the pinout table below makes every connection easy to follow.

| XIAO Pin | Function | Connects To |
| :---: | :--- | :--- |
| **D1** | `PIN_VBAT` | Battery voltage divider output (`5.7×` ratio) |
| **D2** | `PIN_LEFT` | Left Elevon SG90 signal |
| **D3** | `PIN_RIGHT` | Right Elevon SG90 signal |
| **D4** | `PIN_SDA` | MPU6050 `SDA` |
| **D5** | `PIN_SCL` | MPU6050 `SCL` |
| **D6** | `PIN_BUZZER` | Active buzzer `+` |
| **D7 (RX)** | `PIN_IBUS` | FlySky FS-X8M iBUS signal |
| **D10** | `PIN_ESC` | 30A ESC throttle signal |
| **5V / GND** | Power Rail | 30A ESC 5V BEC, Servos VCC/GND, FS-X8M VCC/GND |
| **3V3 / GND** | Sensor Power | MPU6050 VCC/GND |

> **Flashing Safety** Disconnect the Lipo battery or ESC's 5v BEC wire before connecting the XIAO ESP32 C3 to USB.

---

## Transmitter Channel Map (iBUS)

| Channel | Array Index | Function |
| :---: | :---: | :--- |
| **CH1** | `rc[0]` | Roll |
| **CH2** | `rc[1]` | Pitch |
| **CH3** | `rc[2]` | Throttle |
| **CH5** | `rc[4]` | Flight Mode (Manual / Stabilized / Auto-Launch) |
| **CH6** | `rc[5]` | Lost-Model Buzzer (`> 1600 µs`) |
| **CH7** | `rc[6]` | Wi-Fi Config Portal (`> 1700 µs` with throttle `< 1100 µs`) |

---

## Field Tuning via the WiFi portal

1. Power on the wing with the **throttle stick all the way down**.
2. Flip the **CH7** switch UP - 3 quick buzzer beeps will confirm the portal is on/active and motor is locked at `1000 µs`.
3. Connect to WiFi SSID **`ElevonFC-550`** (password:**`12345678`**).
4. Open **`http://192.168.4.1`** in any browser.
5. Adjust servo center sliders, reflex, and PID gains, or Place the wing level and select **Calibrate MPU6050 Level**.
6. Select the **Save All to Flash**, then flip **CH7** DOWN(1 long beep confirms that Wifi is off and flight mode is active).

---

## Repository Structure

```text
├── CAD/
│   ├── ElevonsFC 550 TORQ... (.stl)    # Onshape 3D airframe export
│   └── ElevonsFC 550 TORQ... (.png)    # Airframe CAD renders
├── firmware/
│   └── code/
│       ├── code.ino                    # Flight controller firmware v2.5 (XIAO ESP32-C3)
│       └── web_ui.h                    # Standalone HTML/CSS/JS calibration portal (PROGMEM)
├── PCB/
│   ├── BOM.csv                         # Complete Bill of Materials
│   └── elevonFC550 diagram             # Fritzing wiring diagram & schematic source
├── LICENSE
└── README.md
```
