#pragma once
#include <U8g2lib.h>

enum class FeederMode : uint8_t { Menu, Manual, Automatic };

U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(
  U8G2_R0, U8X8_PIN_NONE, PIN_SCL, PIN_SDA
);
bool oledOk = false;
bool screenOn = true;
uint32_t lastWakeMs = 0;

void screenWake() { lastWakeMs = millis(); }

void displayInit() {
  if (!i2cLock(500)) return;
  Wire.beginTransmission(OLED_ADDR);
  oledOk = Wire.endTransmission() == 0;
  if (oledOk) {
    oled.setI2CAddress(OLED_ADDR << 1);
    oled.setBusClock(100000);
    oled.begin();
  }
  i2cUnlock();
  screenWake();
}

extern String wifiLine();

void displayUpdate(FeederMode mode, bool wifiSelected, bool buttonDown,
                   const String& rtcMenuText, bool refresh) {
  static uint8_t nextRow = 8;
  if (!oledOk) return;
  const Alarm alarm = feedStatus.alarm;
  const bool want = mode != FeederMode::Automatic || alarm != ALARM_NONE ||
                    feedStatus.busy || millis() - lastWakeMs < cfg.screenOffS * 1000UL;
  if (want != screenOn) {
    if (!i2cLock(20)) return;
    oled.setPowerSave(want ? 0 : 1);
    i2cUnlock();
    screenOn = want;
  }
  if (!screenOn) return;

  if (refresh) {
    nextRow = 0;
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x12_tr);

    if (mode == FeederMode::Menu) {
      oled.drawStr(0, 11, rtcMenuText.c_str());
      if (buttonDown) oled.drawStr(104, 23, "DOWN");
      oled.setFont(u8g2_font_ncenB10_tr);
      oled.drawStr(4, 27, wifiSelected ? "  Manual" : "> Manual");
      oled.drawStr(4, 44, wifiSelected ? "> Wi-Fi" : "  Wi-Fi");
      oled.setFont(u8g2_font_6x12_tr);
      if (buttonDown) {
        oled.drawStr(0, 61, "Hold 1s to select");
      } else {
        oled.drawStr(0, 61, "Tap: move Hold 1s: OK");
      }
    } else if (mode == FeederMode::Manual) {
      oled.setFont(u8g2_font_ncenB10_tr);
      oled.drawStr(0, 20, "Manual");
      oled.setFont(u8g2_font_6x12_tr);
      switch (manualStatus.load()) {
        case ManualStatus::Running:     oled.drawStr(0, 41, "Forward: one turn"); break;
        case ManualStatus::Complete:    oled.drawStr(0, 41, "Done. Auger stopped."); break;
        case ManualStatus::Jammed:      oled.drawStr(0, 41, "Jam. Auger stopped."); break;
        case ManualStatus::Interrupted: oled.drawStr(0, 41, "Turn interrupted"); break;
      }
    } else if (feedStatus.busy) {
      oled.setFont(u8g2_font_ncenB10_tr);
      oled.drawStr(0, 19, "Feeding");
      oled.setFont(u8g2_font_6x12_tr);
      char line[24];
      snprintf(line, sizeof(line), "%.0f / %.0f g", (float)feedStatus.deliveredG, (float)feedStatus.targetG);
      oled.drawStr(0, 36, line);
      if (!scaleUsable()) oled.drawStr(0, 53, "By turns");
    } else {
      oled.setFont(u8g2_font_ncenB10_tr);
      oled.drawStr(0, 13, timeText(OLED_TIME_FORMAT).c_str());
      oled.setFont(u8g2_font_6x12_tr);
      int minutes;
      const int meal = nextMeal(minutes);
      char line[24];
      if (meal >= 0) {
        snprintf(line, sizeof(line), "Next %02d:%02d  %.0f g", cfg.meals[meal].hour,
                 cfg.meals[meal].minute, cfg.meals[meal].grams);
        oled.drawStr(0, 26, line);
      } else {
        oled.drawStr(0, 26, clockValid() ? "No meals set" : "Clock not set");
      }
      oled.drawStr(0, 39, wifiLine().c_str());
      oled.drawStr(0, 53, alarm == ALARM_NONE ? "Click to open menu" : alarmText(alarm));
    }
  }

  // Send one tile row per loop to keep button and angle reads responsive.
  if (nextRow < 8 && i2cLock(20)) {
    oled.updateDisplayArea(0, nextRow++, 16, 1);
    i2cUnlock();
  }
}
