// ============================================================================
//  display.h  -  the 0.96" OLED in the box's side wall (128 x 64, SSD1306, I2C).
//
//  Screens:
//   - normal:  big clock, next meal, bowl weight, today's total, Wi-Fi state
//   - feeding: "FEEDING", grams so far / target, a bar
//   - holding the button: "keep holding ... 3 2 1"
//   - alarm:   the alarm text, blinking (stays on until cleared)
//  The screen switches off after cfg.screenOffS seconds (OLEDs burn in if they show the same
//  thing for months). Any button press wakes it. An alarm keeps it on.
// ============================================================================
#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledOk = false;
bool screenOn = true;
uint32_t lastWakeMs = 0;
int holdCountdown = -1;              // >= 0 while the button is held: seconds left (set by the button code)

void screenWake() { lastWakeMs = millis(); }

void displayInit() {
  if (!i2cLock(500)) return;
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (oledOk) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(2);
    oled.setCursor(4, 10);  oled.print("Cat feeder");
    oled.setTextSize(1);
    oled.setCursor(4, 40);  oled.print("firmware " FW_VERSION);
    oled.display();
  }
  i2cUnlock();
  lastWakeMs = millis();
}

static void bar(int x, int y, int w, int h, float frac) {
  frac = constrain(frac, 0.0f, 1.0f);
  oled.drawRect(x, y, w, h, SSD1306_WHITE);
  oled.fillRect(x + 2, y + 2, (int)((w - 4) * frac), h - 4, SSD1306_WHITE);
}

extern String wifiLine();             // from net.h

void displayUpdate() {                // call about 4 times a second
  if (!oledOk) return;
  bool alarm = fs.alarm != ALARM_NONE;
  bool want = alarm || fs.busy || holdCountdown >= 0 || millis() - lastWakeMs < cfg.screenOffS * 1000UL;

  if (!i2cLock(20)) return;           // the angle sensor is busy: try again next time
  if (want != screenOn) {
    oled.ssd1306_command(want ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
    screenOn = want;
  }
  if (!screenOn) { i2cUnlock(); return; }

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  if (holdCountdown >= 0) {
    oled.setTextSize(1); oled.setCursor(10, 4); oled.print("Keep holding to feed");
    oled.setTextSize(4); oled.setCursor(52, 24); oled.print(holdCountdown);
  } else if (fs.busy) {
    oled.setTextSize(2); oled.setCursor(10, 2); oled.print("FEEDING");
    oled.setTextSize(1); oled.setCursor(10, 26);
    oled.printf("%.0f / %.0f g", (float)fs.deliveredG, (float)fs.targetG);
    bar(8, 42, 112, 14, fs.targetG > 0 ? fs.deliveredG / fs.targetG : 0);
  } else {
    oled.setTextSize(3); oled.setCursor(18, 0); oled.print(timeText());
    oled.setTextSize(1);
    int mins; int m = nextMeal(mins);
    oled.setCursor(0, 28);
    if (m >= 0) oled.printf("Next %02d:%02d  %.0f g", cfg.meals[m].hour, cfg.meals[m].minute, cfg.meals[m].grams);
    else oled.print(clockValid() ? "No meals set" : "Clock not set");
    oled.setCursor(0, 40);
    if (scaleUsable()) oled.printf("Bowl %.0f g  Today %.0f", scale.bowlG, day.givenG);
    else oled.printf("Today %.0f g (no scale)", day.givenG);
    oled.setCursor(0, 54);
    if (alarm) {
      if ((millis() / 500) % 2) { oled.fillRect(0, 52, 128, 12, SSD1306_WHITE); oled.setTextColor(SSD1306_BLACK); }
      oled.print("! "); oled.print(alarmText(fs.alarm));
    } else {
      oled.print(wifiLine());
    }
  }
  oled.display();
  i2cUnlock();
}
