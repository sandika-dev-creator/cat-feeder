// ============================================================================
//  settings.h  -  everything you can change from the web page, kept in flash.
//  It survives power cuts and firmware updates. If you ADD a field to Settings,
//  raise SETTINGS_VERSION: old saved settings are then replaced by the defaults.
// ============================================================================
#pragma once
#include <Preferences.h>

#define SETTINGS_VERSION 3

struct Meal {
  bool    on;
  uint8_t hour, minute;
  float   grams;
};

struct Settings {
  uint16_t version;
  Meal  meals[MAX_MEALS];
  float dailyMaxG;       // never more than this per day, all feeds together
  float gramsPerTurn;    // learned automatically from the scale; used when the scale is off
  float maxInBowlG;      // scheduled meal is skipped if the bowl already holds this much
  float inFlightG;       // food still falling when the motor stops (stop this much early)
  float fwdTurn;         // forward part of one pulse (turns)
  float backTurn;        // backward part of one pulse (turns): shakes stuck kibble loose
  float rpm;             // normal auger speed
  float scaleFactor;     // HX711 counts per gram (from "calibrate scale")
  long  scaleOffset;     // HX711 counts with the empty bowl (from "tare")
  int8_t sensorSign;     // +1 / -1: does the AS5600 count up or down when the auger feeds? 0 = not learned yet
  bool  useScale;        // false = feed by turns only
  uint8_t screenOffS;    // OLED turns off after this many seconds (protects it from burn-in)
  char  wifiSsid[33];
  char  wifiPass[65];
  char  apPass[33];
};

Settings cfg;
Preferences prefs;

void defaultSettings() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.version = SETTINGS_VERSION;
  const uint8_t h[MAX_MEALS] = {7, 12, 18, 22, 3, 15};
  for (int i = 0; i < MAX_MEALS; i++) {
    cfg.meals[i].on = i < 3;
    cfg.meals[i].hour = h[i];
    cfg.meals[i].minute = 0;
    cfg.meals[i].grams = 20;
  }
  cfg.dailyMaxG    = 120;
  cfg.gramsPerTurn = 8.0;
  cfg.maxInBowlG   = 30;
  cfg.inFlightG    = 1.5;
  cfg.fwdTurn      = 1.0;
  cfg.backTurn     = 0.25;
  cfg.rpm          = 40;
  cfg.scaleFactor  = 420.0;   // placeholder until you calibrate
  cfg.scaleOffset  = 0;
  cfg.sensorSign   = 0;
  cfg.useScale     = true;
  cfg.screenOffS   = 60;
  strlcpy(cfg.apPass, DEFAULT_AP_PASS, sizeof(cfg.apPass));
}

void saveSettings() {
  prefs.begin("feeder", false);
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
}

void loadSettings() {
  prefs.begin("feeder", true);
  size_t n = prefs.getBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
  if (n != sizeof(cfg) || cfg.version != SETTINGS_VERSION) {
    defaultSettings();
    saveSettings();
  }
}

// ---------- the day's running totals (also kept, so a power cut can't reset the daily limit) ----------
struct DayState {
  int   yday;           // day of the year these numbers belong to
  float givenG;         // food given today
  int   lastMealKey;    // yday*1440 + minute of the last scheduled meal: never feed the same meal twice
  float afterFeedG;     // bowl weight right after the last feed (to work out how much the cat ate)
} day;

void saveDay() {
  prefs.begin("feeder", false);
  prefs.putBytes("day", &day, sizeof(day));
  prefs.end();
}

void loadDay() {
  prefs.begin("feeder", true);
  size_t n = prefs.getBytes("day", &day, sizeof(day));
  prefs.end();
  if (n != sizeof(day)) { day.yday = -1; day.givenG = 0; day.lastMealKey = -1; day.afterFeedG = NAN; }
}
