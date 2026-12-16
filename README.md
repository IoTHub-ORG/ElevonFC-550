# ElevonFC 550

![ElevonFC 550 CAD Assembly](<Images/elevonfc 550 zoomed out.jpeg>)

The ElevonFC 550 is a Diy 550mm foam board delta-wing or a RC aircraft made with **Seeed Studio XIAO ESP32-C3** as main cpu and with modes like,
 **auto-launch assist**, and a **TX-switched Wi Fi field-tuning portal**(`192.168.4.1`) to help control plane easily.



## Main Features
- **200 Hz Flight Control loop** Complementary filter (`98%` gyro/ `2%` accelerometer) using an MPU6050 on I2Cpins of xiao.

- **3 Flight Modes on CH5 switch**
  - **Manual:** Direct elevon mixing.
  - **Stabilized:** Works like Angle-mode in FPV which is roll/pitch are stabilized.
  - **Auto-Launch Assist:** Detects hand-launch (`> 1.8 G` with throttle `> 1350 µs`), holds a `12°` climb at `≥ 1650 µs` throttle for `2.5 s`, then switchs back to stabilized flight.
- **Wi-Fi Config Portal (`192.168.4.1`):**
  - Wifi radio is completely **OFF** when flying flight.
  - Turning **CH7** high with throttle at minimum (`< 1100 µs`) to start the AP (`ElevonFC-550` / `12345678`) with locking motor at 1000us.
  - Tune left/right servo centers, direction reversal, flying-wing reflex, and Roll/Pitch PD gains live from a phone browser.
  - One-click **MPU6050 Level Calibration** and **ESP32 Flash** to save everything to flash.
  - Wifi UI stored in `web_ui.h` for simple customization.
- **Safety and Telemetry:** Signal-loss failsafe which turn motor to `1000µs` which is off and levels wing, 3S battery voltage monitor with low battery buzzer, and TX-triggered lost-model buzzer on CH6.



## Airframe Specs
 The main wing has a 550mm wingspan cut out of 5mm foam board. The Elevons have 203mm trailing edge on each side, with a 180x35mm cutouts for left and right elevons.
 Two verticle winglets are on each wing for yaw stability and also there is a cutout notch in rear for the 2205 motor.


### Estimated Weight (Approximate)
As the physical build is still in progress, the flying weight is estimated from the component specs and airframe size which is roughly **230–280 g**:
- **550 mm foam board airframe & winglets:** ~50 g
- **2204/2205 motor + 30A ESC:** ~60 g
- **2x SG90 servos, XIAO ESP32-C3, MPU6050, FS-X8M & wiring:** ~40 g
- **3S LiPo battery:** ~80–115 g (depending on capacity), but mainly 90g for 850 mah battery which I listed.

All the 3D CAD file `/CAD` folder.


## Hardware and Bill of Materials (BOM)
check the bom in root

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



## Wiring and Pinout (XIAO ESP32-C3)

![ElevonFC 550 Block Diagram](<Images/Screenshot_2026-12-11-14-33-20-466_com.android.chrome-edit.jpg>)

Fritzing wiring files and `BOM.csv` are located in root 

> **Note on the Fritzing Diagram:** as exact custom Fritzing parts were not available for a some components, the visual diagram which is in `root directory` uses similar parts and is not visually exact. However, reference with `BOM.csv` and the pinout table below makes the connection easy to understand.

 ![ElevonFC 550 Block Diagram](<Images/pin_map-2.png>)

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



## Transmitter Channel Map (iBUS)

| Channel | Array Index | Function |
| :---: | :---: | :--- |
| **CH1** | `rc[0]` | Roll |
| **CH2** | `rc[1]` | Pitch |
| **CH3** | `rc[2]` | Throttle |
| **CH5** | `rc[4]` | Flight Mode (Manual / Stabilized / Auto-Launch) |
| **CH6** | `rc[5]` | Lost-Model Buzzer (`> 1600 µs`) |
| **CH7** | `rc[6]` | Wifi Config Portal (`> 1700 µs` with throttle `< 1100 µs`) |


## Field Tuning via the WiFi portal

1. Power on the plain with the **throttle stick all the way down**.
2. Switch the **CH7** switch to UP - 3 buzzer beep will beep which confirm the portal is on and motor locked at `1000 µs`.
3. Connect to WiFi SSID name **`ElevonFC-550`** (with password:**`12345678`**).
4. Open the link **`http://192.168.4.1`** in any browser.
5. Adjust servo center sliders, reflex, and PID gains, or Place the plane on ground and select **Calibrate MPU6050 Level** which just configs the gyro to center.
6. Select the **Save All to Flash**, then switch **CH7** DOWN(1 long beep will confirm that Wifi is off and flight mode is active).
---
