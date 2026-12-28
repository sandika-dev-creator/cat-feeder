// ============================================================================
//  config.h  -  pins and fixed numbers. Change things HERE, not in the other files.
//  Everything you can change from the web page (meals, grams, Wi-Fi name ...) is
//  NOT here: it lives in settings.h and is kept in the ESP32's flash.
// ============================================================================
#pragma once

// ---------- pins: the Veroboard v8 (see docs/ELECTRONICS.md) ----------
#define PIN_STEP        18   // A4988 STEP
#define PIN_DIR          5   // A4988 DIR
#define PIN_EN          23   // A4988 ENABLE (LOW = motor powered)
#define PIN_SDA         16   // I2C: AS5600 angle sensor + OLED
#define PIN_SCL         17
#define PIN_HX_DT        4   // HX711 load cell amplifier
#define PIN_HX_SCK      15
#define LOAD_CELL_CONNECTED 0  // Set to 1 after connecting the load cell and HX711
// DS3231 clock module: on the same I2C wires (SDA 16, SCL 17), address 0x68. No pins of its own.
#define PIN_BUTTON      13   // mode button to GND (internal pull-up)
// NEVER use 26 or 27 for anything: on this board they sit on the I2C strips (SCL / SDA).

// ---------- I2C addresses ----------
#define AS5600_ADDR   0x36
#define OLED_ADDR     0x3C   // some OLEDs are 0x3D: the hardware test sketch prints what it finds

// ---------- motor and auger ----------
#define FULL_STEPS_PER_REV   200     // NEMA 17, 1.8 degrees per step
#define MICROSTEPS             4     // A4988: MS1 = GND, MS2 = 3.3 V, MS3 open -> 1/4
#define STEPS_PER_REV  (FULL_STEPS_PER_REV * MICROSTEPS)   // 800 steps = 1 auger turn
#define DIR_FORWARD_HIGH    false    // LOW is forward on the assembled feeder
#define ACCEL_STEPS_S2      1000     // soft start / stop
#define MANUAL_RPM            15     // one forward turn from the OLED menu
#define RETRY_RPM             15     // slower = stronger: used when freeing a jam

// ---------- jam detection (AS5600 on the auger's end) ----------
#define STALL_LAG_DEG         40.0f  // auger behind the motor by more than this = stuck
#define STALL_MIN_MOVE_DEG    25.0f  // don't judge the first few degrees of a move (backlash, start-up)
#define JAM_RETRIES            3     // reverse-and-retry attempts before giving up
#define JAM_BACKOFF_TURN    0.50f    // how far back to turn when freeing a jam
#define SENSOR_SAMPLE_MS      10     // read the angle every 10 ms while the motor turns

// ---------- feeding ----------
#define MAX_MEALS              6
#define SETTLE_MS           1500     // wait this long for the bowl to stop moving before the final weighing
#define PAUSE_BETWEEN_MS     350     // short pause after each forward + back pulse (weight check)
#define MAX_TURN_FACTOR      2.0f    // with the scale: never turn more than 2 x the expected turns
#define EMPTY_FRACTION       0.30f   // less than 30 % of the portion after all turns = "tank empty?"
#define BOWL_MISSING_G     -40.0f    // bowl weight below this = bowl lifted off: don't feed
#define LEARN_RATE           0.20f   // how fast "grams per turn" follows real weighings (0 = never)

// ---------- buttons, screen, Wi-Fi ----------
#define BUTTON_DEBOUNCE_MS    20
#define BUTTON_HOLD_MS       1000
#define WIFI_ON_MINUTES       15     // Wi-Fi switches itself off after this long without use
#define STA_TIMEOUT_MS     20000     // no home Wi-Fi after 20 s -> own hotspot
#define AP_NAME   "CatFeeder"        // the feeder's own hotspot (when your Wi-Fi is not reachable)
#define HOSTNAME  "catfeeder"        // http://catfeeder.local on your Wi-Fi
#define TIMEZONE  "<+0530>-5:30"     // Sri Lanka, UTC+5:30 (POSIX format: the sign is the other way round)
#define NTP_1     "pool.ntp.org"
#define NTP_2     "time.google.com"

// Default passwords used only until you set your own on the web page (Settings).
// Do NOT put your real passwords here if you share the code (GitHub).
#define DEFAULT_AP_PASS   "catfeeder123"     // hotspot password, at least 8 characters
#define OTA_PASS          "change-me"        // password for over-the-air updates from the Arduino IDE

#define FW_VERSION  "2.2.1"
