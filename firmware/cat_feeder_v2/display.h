#pragma once
#include <U8g2lib.h>

enum class FeederMode : uint8_t { Menu, OfflineMenu, Manual, Local, Home };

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

String localPassword;
const char* linkLabel();

// A little tabby peeking over its paws, drawn directly on the SH1106.
void kittenSplash(bool blink) {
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
  for (int x : {54,74}) {
    if (blink) oled.drawRBox(x-4,22,9,2,1);
    else oled.drawDisc(x, 23, 4);
  }
  oled.drawTriangle(61, 26, 67, 26, 64, 29);
  oled.drawLine(64, 29, 61, 32); oled.drawLine(61, 32, 58, 30);
  oled.drawLine(64, 29, 67, 32); oled.drawLine(67, 32, 70, 30);
  oled.setDrawColor(1);
  if (!blink) for (int x : {54,74}) oled.drawDisc(x-1, 22, 1);
  for (int side : {-1,1}) {
    for (int y=-1; y<=1; y++) oled.drawLine(64+side*23,27+y*3,64+side*35,27+y*6);
    int x = 64+side*17;
    oled.setDrawColor(0); oled.drawFilledEllipse(x,39,8,6);
    oled.setDrawColor(1); oled.drawFilledEllipse(x,39,7,5);
    oled.setDrawColor(0);
    for (int dx : {-2,2}) oled.drawVLine(x+dx,41,4);
    oled.setDrawColor(1);
    x = 64 + side*38;
    if (blink) {
      oled.drawDisc(x-2,10,2); oled.drawDisc(x+2,10,2);
      oled.drawTriangle(x-4,11,x+4,11,x,16);
    } else {
      oled.drawHLine(x-3,12,7); oled.drawVLine(x,9,7);
    }
    oled.drawPixel(x+side*6,17);
  }
  oled.setFont(u8g2_font_ncenB10_tr);
  oled.drawStr((128-oled.getStrWidth("Meaw"))/2, 60, "Meaw");
  for (int x : {30,98}) {
    if (blink) x += x < 64 ? -3 : 3;
    oled.drawFilledEllipse(x,57,4,3);
    oled.drawDisc(x-5,53,1); oled.drawDisc(x+5,53,1);
    oled.drawDisc(x-2,50,1); oled.drawDisc(x+2,50,1);
  }
  oled.sendBuffer();
  i2cUnlock();
}

// Use the existing screen refresh. No extra I2C transfers or animation delays.
void tinyKitten(uint32_t frame) {
  // Keep the whole cat in the top right, clear of time and meal text.
  oled.drawTriangle(98,7,98,1,104,5);
  oled.drawTriangle(112,7,112,1,106,5);
  oled.drawFilledEllipse(105,9,7,5);
  oled.drawRBox(109,8,11,7,3);
  const int tip = 4 + abs(int(frame % 8) - 4);
  oled.drawLine(118,12,123,10);
  oled.drawLine(123,10,124,tip);
  oled.drawDisc(124,tip,1);
  oled.setDrawColor(0);
  for (int x : {102,108}) {
    if (frame % 17 == 0) oled.drawHLine(x-1,9,3);
    else oled.drawVLine(x,8,2);
  }
  oled.drawPixel(105,11);
  oled.setDrawColor(1);
}

void feedingBowl(uint32_t frame, bool done) {
  oled.drawRBox(92,19,32,4,2);
  oled.drawTriangle(94,22,122,22,99,29);
  oled.drawTriangle(99,29,122,22,117,29);
  if (done) {
    oled.drawDisc(105,7,3); oled.drawDisc(111,7,3);
    oled.drawTriangle(102,8,114,8,108,15);
  } else {
    for (int i=0; i<3; ++i)
      oled.drawDisc(100+8*i,3+3*((frame+2*i)%6),1);
  }
}

void displayUpdate(FeederMode mode, uint8_t selection, bool buttonDown, bool refresh) {
  static uint8_t nextRow = 8;
  if (!oledOk) return;
  const Alarm alarm = feedStatus.alarm;
  const bool want = (mode != FeederMode::Home && mode != FeederMode::Local) || alarm != ALARM_NONE ||
                    feedStatus.busy || millis() - lastWakeMs < cfg.screenOffS * 1000UL;
  if (want != screenOn) {
    refresh = true;
    if (!i2cLock(20)) return;
    oled.setPowerSave(want ? 0 : 1);
    i2cUnlock();
    screenOn = want;
  }
  if (!screenOn) return;

  if (refresh) {
    const uint32_t frame = millis()/250;
    nextRow = 0;
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x12_tr);

    if (mode == FeederMode::Local) {
      oled.setFont(u8g2_font_8x13B_tr);
      oled.drawStr(0, 12, "SSID: " AP_NAME);
      oled.setFont(u8g2_font_6x12_tr);
      oled.drawStr(0, 28, "Password");
      oled.setFont(u8g2_font_8x13B_tr);
      // 16 characters per line on the 128-pixel display.
      char first[17];
      strlcpy(first, localPassword.c_str(), sizeof(first));
      oled.drawStr(0, 44, first);
      if (localPassword.length() > 16)
        oled.drawStr(0, 60, localPassword.c_str() + 16);
    } else if (mode == FeederMode::Menu || mode == FeederMode::OfflineMenu) {
      const char* menu[] = {"Offline", "Online", "Back"};
      const char* actions[] = {"Automatic feeding", "Manual feeding", "Wi-Fi control", "Back"};
      bool submenu = mode == FeederMode::OfflineMenu;
      const int pitch = submenu ? 12 : 15;
      for (int i=0; i<(submenu ? 4 : 3); ++i) {
        if (selection == i) {
          oled.drawRBox(0,i*pitch,128,pitch-1,3);
          oled.setDrawColor(0);
        }
        oled.drawStr(6,10+i*pitch,submenu ? actions[i] : menu[i]);
        oled.setDrawColor(1);
      }
      oled.drawStr(0,60,!storageReady ? "Storage error" : motorOccupied() ? "Motor busy" : buttonDown ? "Hold 0.5s to select" : "Tap: move  Hold: OK");
    } else if (mode == FeederMode::Manual) {
      oled.setFont(u8g2_font_ncenB10_tr);
      oled.drawStr(0, 20, "Manual");
      oled.setFont(u8g2_font_6x12_tr);
      const auto status = manualStatus.load();
      if (status == ManualStatus::Running || status == ManualStatus::Complete)
        feedingBowl(frame, status == ManualStatus::Complete);
      switch (status) {
        case ManualStatus::Running:     oled.drawStr(0, 41, "Forward: one turn"); break;
        case ManualStatus::Complete:    oled.drawStr(0, 41, "Done. Auger stopped."); break;
        case ManualStatus::Jammed:      oled.drawStr(0, 41, "Jam. Auger stopped."); break;
        case ManualStatus::Interrupted: oled.drawStr(0, 41, "Turn interrupted"); break;
      }
    } else if (feedStatus.busy) {
      oled.setFont(u8g2_font_ncenB10_tr);
      oled.drawStr(0, 19, "Feeding");
      feedingBowl(frame, false);
      oled.setFont(u8g2_font_6x12_tr);
      char line[24];
      snprintf(line, sizeof(line), "%.0f / %.0f g", (float)feedStatus.deliveredG, (float)feedStatus.targetG);
      oled.drawStr(0, 36, line);
      if (!scaleUsable()) oled.drawStr(0, 53, "By turns");
    } else {
      oled.setFont(u8g2_font_ncenB10_tr);
      oled.drawStr(0, 13, timeText(OLED_TIME_FORMAT).c_str());
      oled.setFont(u8g2_font_6x12_tr);

      tinyKitten(frame);
      int minutes;
      const int meal = nextMeal(minutes);
      char line[24];
      if (meal >= 0) {
        snprintf(line, sizeof(line), "Next meal  %02d:%02d", cfg.meals[meal].hour, cfg.meals[meal].minute);
        oled.drawStr(0, 26, line);
      } else {
        oled.drawStr(0, 26, !storageReady ? "Storage error" : !scheduleEnabled ? "Schedules paused" : clockValid() ? "No meals set" : "Set clock via Wi-Fi");
      }
      oled.drawStr(0, 41, linkLabel());
      oled.drawStr(0, 58, alarm != ALARM_NONE ? alarmText(alarm) : rtcSyncFailed ? "Check clock wiring" : batteryAlert ? "Check RTC battery" : "Click to open menu");
    }
  }

  // Send one tile row per loop to keep button and angle reads responsive.
  if (nextRow < 8 && i2cLock(20)) {
    oled.updateDisplayArea(0, nextRow++, 16, 1);
    i2cUnlock();
  }
}
