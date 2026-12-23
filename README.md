# ESP32 Smart Light Switch

A Wi-Fi-enabled physical light switch controller powered by an **ESP32**, an **SG90/MG90S micro servo**, and a **0.96" I2C SSD1306 OLED display**. It serves a zero-reload dark web dashboard directly from Flash (`PROGMEM`) and flips your existing wall switch mechanically — zero AC mains wiring required.

**Interactive Demo & Docs (GitHub Pages):** https://shreyasMH26.github.io/esp32-smart-switch/

## What Makes This Version Different

- **Zero-Reload AJAX Dashboard (`web_ui.h`)** — Instant `ON`, `OFF`, and `Toggle` actions over `fetch()` with live Wi-Fi signal strength, uptime, cycle counter, and keyboard shortcuts (`Space` / `T`, `1`, `0`), all served from `PROGMEM` with zero external CDN dependencies.
- **Non-Blocking Servo State Machine** — Actuates the switch using `millis()` instead of `delay()`, keeping the web server responsive and automatically detaching PWM after returning to neutral so the servo stays silent and jitter-free.
- **Live OLED Telemetry Card** — Displays device title, signal strength bars, inverted/outlined status badge (`ON`, `OFF`, `READY`, `MOVING`), and local IP with automatic `0x3C` / `0x3D` I2C detection.
- **mDNS + REST JSON API** — Reachable at `http://smartswitch.local` as well as its DHCP IP, with `/api/status`, `/api/switch`, and quick `/on`, `/off`, `/toggle` routes for automation or iOS Shortcuts.
- **Background Wi-Fi Auto-Reconnect** — Monitors connection health without blocking the main loop.

---

## Hardware Required

- ESP32 Development Board
- SG90 or MG90S Micro Servo Motor
- 0.96" SSD1306 I2C OLED Display (`128x64`)
- Jumper wires & 5V USB power supply

---

## Wiring Diagram

### 1. OLED Display (I2C SSD1306)

| OLED Pin | ESP32 Pin | Function |
| :--- | :--- | :--- |
| `GND` | `GND` | Ground |
| `VCC` | `3V3` | 3.3V Power |
| `SCL` | `GPIO 22` | I2C Clock |
| `SDA` | `GPIO 21` | I2C Data |

### 2. Servo Motor (SG90 / MG90S)

| Servo Wire | ESP32 Pin | Function |
| :--- | :--- | :--- |
| Brown / Black | `GND` | Ground |
| Red | `VIN` (5V) | 5V Power from USB |
| Orange / Yellow | `GPIO 13` | PWM Signal |

> **Tip:** Always power the servo from `VIN` (5V), not `3V3`, to avoid brownout resets on the ESP32 when the servo moves under load.

---

## Project Structure

```text
esp32-smart-switch/
├── esp32-smart-switch.ino   # Main firmware, non-blocking servo FSM, OLED UI, HTTP API
├── config.h                 # Wi-Fi credentials, pinout, and servo angle calibration
├── web_ui.h                 # Flash-stored (PROGMEM) responsive dark web dashboard
├── README.md
└── LICENSE
```

---

## Setup & Upload (Arduino IDE)

1. **Install Libraries** via **Sketch → Include Library → Manage Libraries**:
   - `ESP32Servo` by Kevin Harrington
   - `Adafruit GFX Library` by Adafruit
   - `Adafruit SSD1306` by Adafruit

2. **Configure Wi-Fi & Angles** in [`config.h`](config.h):
   ```cpp
   #define WIFI_SSID           "YOUR_WIFI_SSID"
   #define WIFI_PASSWORD       "YOUR_WIFI_PASSWORD"
   #define SERVO_NEUTRAL_ANGLE 90
   #define SERVO_ON_ANGLE      135
   #define SERVO_OFF_ANGLE     45
   ```

3. **Upload** `esp32-smart-switch.ino` to your ESP32 board (Serial Monitor baud rate: `115200`).

4. **Control** by opening `http://smartswitch.local` or the IP address printed on the OLED screen.

---

## HTTP API Reference

| Endpoint | Method | Description |
| :--- | :--- | :--- |
| `/` | `GET` | Serves the interactive web dashboard |
| `/api/status` | `GET` | Returns JSON telemetry (`state`, `isOn`, `busy`, `ip`, `hostname`, `rssi`, `uptimeSec`, `toggles`) |
| `/api/switch?state=on&#124;off&#124;toggle` | `GET` / `POST` | Actuates the servo and returns updated JSON status |
| `/on`, `/off`, `/toggle` | `GET` / `POST` | Quick control routes (redirects to `/` in browsers, or returns JSON with `?json=1` / `Accept: application/json`) |

---

## Troubleshooting

- **OLED stays blank:** Open Serial Monitor at `115200` baud and verify whether `[OLED]` detected `0x3C`/`0x3D`. Recheck `SDA -> GPIO 21`, `SCL -> GPIO 22`, and `VCC -> 3V3`.
- **Switch doesn't flip far enough:** Adjust `SERVO_ON_ANGLE`, `SERVO_OFF_ANGLE`, and `SERVO_NEUTRAL_ANGLE` in `config.h` to match your switch bracket geometry.
- **`smartswitch.local` not resolving on Android:** Some Android versions lack mDNS resolution in older browsers — use the IPv4 address shown on the OLED bottom row instead.
