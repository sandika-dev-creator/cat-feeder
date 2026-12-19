# Firmware

Arduino sketches for the ESP32. In the Arduino IDE, use the board **"ESP32 Dev Module"** and set the Serial Monitor to 115200 baud.

| Sketch | What it does |
|---|---|
| `cat_feeder_a4988/` | The feeder program. Schedule of up to 4 meals, 1 turn forward + 1/4 turn back pattern, soft start and stop, a web page (feed now, schedule, portion, calibration), feed button, daily limit, settings kept in flash. Optional HX711 scale (`USE_SCALE 1`). |
| `a4988_as5600_motor_test/` | Bench test: turns the auger and prints the AS5600 angle and the measured speed live. |
| `a4988_motor_test/` | Simple motor test from the Serial Monitor. |
| `esp32_board_test/` | Checks a bare ESP32 board: chip info, LED, pins, Wi-Fi scan, and a small test hotspot for a phone. |

## Before you flash the feeder sketch
Open `cat_feeder_a4988.ino` and set:
- `WIFI_SSID` and `WIFI_PASS` (your own Wi-Fi). Never commit your real password.
- `TZ_OFFSET` for your time zone (set to Sri Lanka, UTC+5:30).
- `DIR_FORWARD`: flip it if food moves the wrong way.

## Pin update needed for the new board
These sketches were written for the first test wiring with an A4988 driver. The TMC2209 in standalone mode uses the same STEP/DIR/EN signals, so the code works once the pins match the new Veroboard:

| Signal | Old pin | New board pin |
|---|---|---|
| STEP / DIR / EN | 25 / 26 / 27 | **18 / 5 / 23** |
| Microstepping | 1/16 (`MICROSTEPS = 16`) | **1/8** (`MICROSTEPS = 8`) |
| HX711 DT / SCK | 18 / 19 | **4 / 15** |
| Button | 33 | **13** (mode button) |
| I2C SDA / SCL (AS5600, OLED) | 21 / 22 | **16 / 17** (`Wire.begin(16, 17)`) |
| Clock | DS3231 (I2C) | **DS1302: CLK 32, DAT 33, RST 25** |

Still to add: DS1302 clock support, OLED status screen, and the mode button that turns Wi-Fi on (with an auto-off timer) for manual control and over-the-air updates.
