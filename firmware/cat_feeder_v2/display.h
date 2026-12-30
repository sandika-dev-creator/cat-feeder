#pragma once
#include <U8g2lib.h>

enum class FeederMode : uint8_t { Menu, Manual, Home };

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

// A little tabby peeking over its paws, drawn directly on the SH1106.
void kittenSplash() {
  if (!oledOk || !i2cLock(200)) return;
  oled.clearBuffer();
  oled.setDrawColor(1);
  oled.drawTriangle(40, 23, 42, 2, 58, 14);
  oled.drawTriangle(88, 23, 86, 2, 70, 14);
  oled.drawFilledEllipse(64, 24, 25, 16);
  oled.setDrawColor(0);
  oled.drawTriangle(44, 16, 45, 7, 51, 12);
  oled.drawTriangle(84, 16, 83, 7, 77, 12);
  for (int x = 58; x <= 70; x += 6) oled.drawTriangle(x-2, 8, x+2, 8, x, x==64 ? 16 : 13);
  for (int x : {54,74}) oled.drawDisc(x, 23, 4);
  oled.drawTriangle(61, 26, 67, 26, 64, 29);
  oled.drawLine(64, 29, 61, 32); oled.drawLine(61, 32, 58, 30);
  oled.drawLine(64, 29, 67, 32); oled.drawLine(67, 32, 70, 30);
  oled.setDrawColor(1);
  for (int x : {54,74}) oled.drawDisc(x-1, 22, 1);
  for (int side : {-1,1}) {
    for (int y=-1; y<=1; y++) oled.drawLine(64+side*23,27+y*3,64+side*35,27+y*6);
    int x = 64+side*17;
    oled.setDrawColor(0); oled.drawFilledEllipse(x,39,8,6);
    oled.setDrawColor(1); oled.drawFilledEllipse(x,39,7,5);
    oled.setDrawColor(0);
    for (int dx : {-2,2}) oled.drawVLine(x+dx,41,4);
    oled.setDrawColor(1);
    x = 64 + side*38;
    oled.drawHLine(x-3,12,7); oled.drawVLine(x,9,7);
    oled.drawPixel(x+side*6,17);
  }
  oled.setFont(u8g2_font_ncenB10_tr);
  oled.drawStr((128-oled.getStrWidth("Meaw"))/2, 60, "Meaw");
  oled.sendBuffer();
  i2cUnlock();
}

void displayUpdate(FeederMode mode, uint8_t selection, bool buttonDown, bool refresh) {
  static uint8_t nextRow = 8;
  if (!oledOk) return;
  const Alarm alarm = feedStatus.alarm;
  const bool want = mode != FeederMode::Home || alarm != ALARM_NONE ||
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
      const char* labels[] = {"Automatic", "Manual: one turn", "Wi-Fi: dashboard"};
      for (int i=0; i<3; ++i) {
        if (selection == i) {
          oled.drawRBox(0,i*15,128,14,3);
          oled.setDrawColor(0);
        }
        oled.drawStr(6,11+i*15,labels[i]);
        oled.setDrawColor(1);
      }
      oled.drawStr(0,60,!storageReady ? "Storage error" : motorOccupied() ? "Motor busy" : buttonDown ? "Hold 1s to select" : "Tap: move  Hold: OK");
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
      oled.drawStr(87, 12, automatic ? "AUTO" : "WI-FI");
      int minutes;
      const int meal = nextMeal(minutes);
      char line[24];
      if (meal >= 0) {
        snprintf(line, sizeof(line), "Next %02d:%02d  %.0f g", cfg.meals[meal].hour,
                 cfg.meals[meal].minute, cfg.meals[meal].grams);
        oled.drawStr(0, 26, line);
      } else {
        oled.drawStr(0, 26, !storageReady ? "Storage error" : !automatic ? "Schedules paused" : clockValid() ? "No meals set" : "Set clock via Wi-Fi");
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
