# Motion Ring — DIY Wearable Bluetooth Air Mouse

A tiny finger-worn Bluetooth air mouse built with a **Seeed Studio XIAO ESP32C3**, an **MPU6050** 6-axis IMU, and a **TTP223** capacitive touch sensor—powered by a compact 3.7V cylindrical battery with no external charging or boost boards required.

Wave or tilt your hand in mid-air to move the cursor on your **PC, Mac, Android, or iPhone/iPad**, and tap or hold the thumb touch pad to click and scroll through Reels, Shorts, slides, or documents.



---

## Bill of Materials (BOM)

| Component | Spec / Notes | Qty |
| :--- | :--- | :---: |
| **Seeed Studio XIAO ESP32C3** | Built-in LiPo charger + USB-C; **snap on the included U.FL antenna** | 1 |
| **MPU6050 (GY-521)** | 6-axis gyroscope + accelerometer (desolder headers to save space) | 1 |
| **TTP223 Touch Sensor** | Mini red capacitive touch module (active-HIGH default) | 1 |
| **3.7V 300 mAh Cylindrical Li-ion/LiPo** | `12.5 mm` diameter × `24.5 mm` length (with pre-welded leads) | 1 |
| **Mini 3-Pin SPDT Slide Switch** | Used as an ON/OFF power switch on the `BAT+` lead | 1 |
| **30 AWG Silicone Wire** | Flexible wire for compact internal routing | — |
| **3D-Printed Ring Enclosure** | Place your STL / STEP / SCAD files in the `cad/` folder | 1 |

---

## Pin-by-Pin Wiring

| Component Pin | XIAO ESP32C3 Pin | Notes |
| :--- | :--- | :--- |
| **MPU6050 VCC** | `3V3` | **Do not use `5V`** (turns off on battery) |
| **MPU6050 GND** | `GND` | Common ground |
| **MPU6050 SDA** | `D4` (GPIO6) | Hardware I2C data |
| **MPU6050 SCL** | `D5` (GPIO7) | Hardware I2C clock |
| **TTP223 VCC** | `3V3` | 3.3V logic safe |
| **TTP223 GND** | `GND` | Common ground |
| **TTP223 I/O** | `D1` (GPIO3) | Capacitive touch signal |
| **Battery (+) Red** | Switch **Pin 2 (Middle)** | Power input to slide switch |
| **Switch Outer Pin (Pin 1)** | Back pad **`BAT+`** | Leave the other outer pin (**Pin 3**) **empty**! |
| **Battery (-) Black** | Back pad **`BAT-`** | Direct connection to XIAO ground/battery return |

### Important Hardware Notes
* **3-Pin Switch:** Only wire the **middle pin** and **one outer pin**. Never connect the third pin to `GND`/`BAT-` (that will short the battery).
* **Charging:** Plug USB-C into the XIAO ESP32C3 with the **slide switch ON** to charge the battery. Keep an eye on cell temperature during your first charge since the XIAO charges at ~380 mA.
* **Bluetooth Range:** Always snap on the included **stick-on U.FL antenna** and stick it on the plastic side opposite the cylindrical battery (metal battery cans detune 2.4 GHz Bluetooth).
* **Battery Safety:** Never solder directly to bare metal battery terminals—use a cell with pre-welded tabs/wires.

---

## Software Setup & Flashing (Arduino IDE)

1. **Install ESP32 Board Support:**
   * Open Arduino IDE → **File → Preferences** and add the Espressif board manager URL if not already installed.
   * Go to **Tools → Board → Boards Manager**, search **`esp32`** by Espressif Systems, and install it.
2. **Install Required Libraries:**
   * From **Library Manager**: install **`Adafruit MPU6050`** (accept its dependencies) and **`NimBLE-Arduino`**.
   * From GitHub (Download ZIP → **Sketch → Include Library → Add .ZIP Library**): install **[ESP32-NimBLE-Mouse](https://github.com/wakwak-koba/ESP32-NimBLE-Mouse)**.
3. **Select Board & Upload:**
   * Select **Tools → Board → esp32 → `XIAO_ESP32C3`** *(the sketch uses raw GPIOs `3`, `6`, `7`, so `ESP32C3 Dev Module` also compiles cleanly—just enable **USB CDC On Boot** if you want Serial Monitor output)*.
   * Open `firmware/MotionRing/MotionRing.ino` and click **Upload**.
4. **Pair Over Bluetooth:**
   * Leave the ring flat and still for **~2 seconds** on boot so it calibrates the gyro zero-offset.
   * Pair with **`Motion Ring`** from your PC, Android, or iPhone/iPad Bluetooth settings.
   * *(iOS tip: turn on **Settings → Accessibility → Touch → AssistiveTouch** to see the cursor on iPhone/iPad.)*

---

## Controls & Gestures

| Gesture | Action |
| :--- | :--- |
| **Move / tilt finger in mid-air** | Move cursor |
| **Single quick tap** | Left click |
| **Double tap** *(within 320 ms)* | Right click |
| **Press & hold + tilt wrist up/down** | Scroll wheel (great for Reels & Shorts) |
| **Hold still for 2.5 seconds** | Manual gyro re-calibration |

### Quick Tuning (`MotionRing.ino`)
* **Cursor moves the wrong direction?** Flip `INVERT_X` or `INVERT_Y` between `1.0f` and `-1.0f` at the top of the sketch.
* **Too fast or too slow?** Adjust `CURSOR_SENS` (default `14.0f`) and `SCROLL_SENS` (default `2.2f`).
* **Built-in Drift Protection:** The firmware includes a `0.09 rad/s` deadzone plus automatic slow thermal-drift tracking whenever your hand is resting.

---

## Repository Structure

```text
motion-ring/
├── README.md
├── LICENSE
├── docs/
│   └── wiring_schematic.png
├── firmware/
│   └── MotionRing/
│       └── MotionRing.ino
└── cad/
    └── (drop your 3D-printable STL / STEP / SCAD files here)
```

---

## Troubleshooting

* **Board keeps disconnecting on COM port / won't upload:** Hold **`B` (BOOT)**, tap **`R` (RESET)**, then release **`B`** to lock into bootloader mode. Use a **USB-A to USB-C data cable** plugged directly into your PC (avoid unpowered hubs).
* **MPU6050 not found in Serial Monitor:** Double-check that `VCC` is on `3V3` (not `5V`) and `SDA`/`SCL` are on `D4` (GPIO6) and `D5` (GPIO7).
* **Cursor drifts when resting:** Set the ring flat on the desk and hold the touch sensor for 2.5 seconds (or press Reset) to re-zero the gyro. If drift persists, raise `GYRO_DEADZONE` slightly (e.g., `0.11f`).

---

## License
MIT License — feel free to build, modify, and share!
