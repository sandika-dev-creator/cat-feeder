// ============================================================================
//  CAT FEEDER  -  firmware v2 for the Veroboard v7
//  ESP32 DevKit (30 pin) + TMC2209 + NEMA 17 auger + AS5600 + HX711 load cell + DS3231 + 0.96" OLED
//
//  READ GUIDE.md FIRST. It explains every part, how to install, test, calibrate and change this code.
//
//  Arduino IDE settings:  Board "ESP32 Dev Module", Partition scheme "Default 4MB with spiffs" (OTA needs 2 app slots)
//  Libraries (Library Manager):  FastAccelStepper (gin66), HX711 (Bogdan Necula), Adafruit SSD1306, Adafruit GFX
//
//  The program in one picture:
//     loop()  (core 1, never waits long)          feedTask  (core 1, its own task)
//     - button: short = Wi-Fi on, hold 3 s = feed  - waits for a feed request
//     - schedule check, once a second   --------->  - turns the auger in pulses, watches the angle sensor,
//     - scale reading (HX711)                         frees jams, watches the weight, stops at the portion
//     - screen (OLED), 4 x a second                 - writes the result to the log
//     - Wi-Fi + web page + OTA (when Wi-Fi is on)
// ============================================================================
#include "config.h"
#include "settings.h"
#include "auger.h"          // also holds the I2C lock that the clock uses
#include "clock_ds3231.h"
#include "scale.h"
#include "feeder.h"
#include "display.h"
#include "net.h"

// ---------- mode button ----------
//  short press (< 0.8 s)   : wake the screen, switch Wi-Fi on, clear an alarm
//  hold 3 s                : feed one portion (the first meal's grams). The screen counts 3-2-1.
//  release before 3 s      : nothing (a paw touching the button does nothing)
void buttonLoop() {
  static uint32_t downAt = 0;
  static bool fired = false;
  static bool wasDown = false;
  bool down = digitalRead(PIN_BUTTON) == LOW;
  uint32_t now = millis();

  if (down && !wasDown) { downAt = now; fired = false; screenWake(); }
  if (down) {
    uint32_t held = now - downAt;
    if (held > SHORT_PRESS_MAX_MS && !fired) {
      holdCountdown = (HOLD_TO_FEED_MS - min(held, (uint32_t)HOLD_TO_FEED_MS) + 999) / 1000;
      if (held >= HOLD_TO_FEED_MS) {
        fired = true;
        holdCountdown = -1;
        if (!fs.busy) requestFeed(cfg.meals[0].grams, 1);
      }
    }
  }
  if (!down && wasDown) {
    uint32_t held = now - downAt;
    holdCountdown = -1;
    if (held >= 40 && held <= SHORT_PRESS_MAX_MS) {        // 40 ms: ignore contact bounce
      if (fs.alarm != ALARM_NONE) { fs.alarm = ALARM_NONE; logEvent("Alarm cleared (button)"); }
      wifiOn();
    }
  }
  wasDown = down;
}

void setup() {
  // first thing: keep the motor driver OFF and STEP quiet while the rest starts up
  pinMode(PIN_EN, OUTPUT);   digitalWrite(PIN_EN, HIGH);
  pinMode(PIN_STEP, OUTPUT); digitalWrite(PIN_STEP, LOW);
  Serial.begin(115200);
  delay(200);
  Serial.println("\nCat feeder " FW_VERSION);

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  i2cMutex  = xSemaphoreCreateMutex();
  textMutex = xSemaphoreCreateMutex();
  feedQueue = xQueueCreate(4, sizeof(FeedRequest));

  setenv("TZ", TIMEZONE, 1);                      // local time = Sri Lanka
  tzset();

  loadSettings();
  loadDay();

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  displayInit();
  motorInit();
  sensorCheck();
  scaleInit();
  rtcInit();

  bool clockOk = clockFromRtc();
  logEvent(String("Start, firmware " FW_VERSION) + (clockOk ? ", clock ok" : ", CLOCK NOT SET: press the button for Wi-Fi"));
  if (!sensor.present)       logEvent("AS5600 not found (check SDA/SCL wires)");
  else if (!sensor.magnetOk) logEvent("AS5600: magnet not detected or wrong distance");
  if (!scale.present)        logEvent("HX711 not found: feeding by turns");
  if (!rtcPresent)           logEvent("DS3231 clock not found (check SDA/SCL wires)");
  if (!oledOk)               Serial.println("OLED not found at 0x3C");

  // the feed task: priority 2 (above loop) so the motor checks always run on time
  xTaskCreatePinnedToCore(feedTask, "feed", 8192, nullptr, 2, nullptr, 1);

  if (!clockOk) wifiOn();                         // no time: switch Wi-Fi on so it can get it
}

void loop() {
  buttonLoop();
  scaleUpdate();
  wifiLoop();

  static uint32_t lastSecond = 0, lastScreen = 0, lastRtcSync = 0;
  uint32_t now = millis();
  if (now - lastSecond >= 1000) { lastSecond = now; checkSchedule(); }
  if (now - lastScreen >= 250)  { lastScreen = now; displayUpdate(); }
  if (now - lastRtcSync >= 6UL * 3600 * 1000) {   // every 6 hours: take the time from the DS3231 again
    lastRtcSync = now;
    if (!fs.busy && !ntpDone) clockFromRtc();
  }
  delay(5);
}
