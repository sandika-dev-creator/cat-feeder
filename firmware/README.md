# Firmware

**Start with [GUIDE.md](GUIDE.md).** It covers installing, testing every part, calibration, daily use,
how the logic works, all settings, the web API, troubleshooting, and notes for the next developer.

| Folder | What it is |
|---|---|
| [`cat_feeder_v2/`](cat_feeder_v2) | **The feeder program** for the Veroboard v8 (A4988, AS5600, HX711, DS3231, OLED, mode button). Schedule, weighed portions, jam detection and release, tank-empty warning, daily limit, Wi-Fi on demand, web page, updates over Wi-Fi. |
| [`hardware_test_v2/`](hardware_test_v2) | **Test sketch**: checks each part on its own from the Serial Monitor (I2C, angle sensor, motor, load cell, clock, OLED, button). Run it first. |
| [`web/index.html`](web/index.html) | The web page's readable source. Opened from disk it runs in demo mode. Its copy inside the firmware is `cat_feeder_v2/web_page.h`. |
| `cat_feeder_a4988/` | Old program for the first A4988 test wiring (old pins). Kept for reference only. |
| `a4988_as5600_motor_test/`, `a4988_motor_test/`, `esp32_board_test/` | Old bench tests from the A4988 stage. |

Library for v2: **U8g2** (SH1106 OLED). Install **HX711** (Bogdan Necula) when enabling the load cell in config.h.

Version 2.3.0 boots into the saved mode after the Meaw splash. Automatic runs enabled meals in the background. Tap to open or scroll the OLED menu and hold for one second to select. Automatic saves the mode, Manual runs one turn, and Wi-Fi opens the dashboard. The dashboard also offers Wi-Fi controlled mode for continuous local control with schedules paused.
Board: **ESP32 Dev Module**, partition scheme **Default 4MB with spiffs**.

Never put your real Wi-Fi password in the code: type it on the feeder's web page (it is stored only inside the feeder).
