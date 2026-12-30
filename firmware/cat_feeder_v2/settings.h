// ============================================================================
//  settings.h  -  everything you can change from the web page, kept in flash.
//  It survives power cuts and firmware updates. If you ADD a field to Settings,
//  raise SETTINGS_VERSION: old saved settings are then replaced by the defaults.
// ============================================================================
#pragma once
#include <Preferences.h>
#include <stddef.h>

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
// Keep v3 configuration and day blobs compatible with installed feeders.
bool scheduleEnabled = true;
bool onlineSelected = false;
bool batteryAlert = false;
struct PowerPlan {
  uint8_t lightSleep = 1;
  uint8_t modemSleep = 1;
  uint8_t retryMinutes = 5;
  uint8_t hotspotMinutes = 5;
} powerPlan;

bool savePower(const PowerPlan& next) {
  Preferences p;
  if (!p.begin("feeder", false)) return false;
  bool saved = p.putBytes("power", &next, sizeof(next)) == sizeof(next);
  p.end();
  if (saved) powerPlan = next;
  return saved;
}
bool storageReady = true;
bool storeFlag(const char* name, bool& target, bool enable) {
  Preferences p;
  if (!p.begin("feeder", false)) return false;
  bool saved = p.putBool(name, enable) == 1;
  p.end();
  if (saved) target = enable;
  return saved;
}

void defaultSettings() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.version = SETTINGS_VERSION;
  const uint8_t h[MAX_MEALS] = {7, 12, 18, 22, 3, 15};
  for (int i = 0; i < MAX_MEALS; i++) {
    cfg.meals[i].on = false;  // Never arm example meals on a fresh board.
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
  cfg.screenOffS   = 30;
  strlcpy(cfg.apPass, DEFAULT_AP_PASS, sizeof(cfg.apPass));
}

bool saveSettings() {
  Preferences prefs;
  if (!prefs.begin("feeder", false)) return false;
  bool saved = prefs.putBytes("cfg", &cfg, sizeof(cfg)) == sizeof(cfg);
  prefs.end();
  return saved;
}

void loadSettings() {
  Preferences prefs;
  if (!prefs.begin("feeder", false)) { storageReady = false; return; }
  // Retire the old combined operating mode. Neither connectivity choice disables meals.
  batteryAlert = prefs.getBool("rtcAlert", false);
  onlineSelected = prefs.getBool("online", false);
  scheduleEnabled = prefs.getBool("schedule", true);
  if (prefs.getBytesLength("power") == sizeof(powerPlan)) {
    PowerPlan loaded;
    if (prefs.getBytes("power",&loaded,sizeof(loaded)) == sizeof(loaded) &&
        loaded.retryMinutes >= 1 && loaded.retryMinutes <= 60 &&
        loaded.hotspotMinutes >= 1 && loaded.hotspotMinutes <= 30) powerPlan = loaded;
  }
  bool existing = prefs.isKey("cfg");
  size_t n = existing ? prefs.getBytes("cfg", &cfg, sizeof(cfg)) : 0;
  prefs.end();
  if (n != sizeof(cfg) || cfg.version != SETTINGS_VERSION) {
    defaultSettings();
    storageReady = !existing && saveSettings();
  }
}

// ---------- the day's running totals (also kept, so a power cut can't reset the daily limit) ----------
struct DayState {
  int   yday;           // year-aware day number (legacy values 0..365)
  float givenG;         // food given today
  int   lastMealKey;    // day number * 1440 + minute of the last scheduled meal: never feed the same meal twice
  float afterFeedG;     // bowl weight right after the last feed (to work out how much the cat ate)
  float pendingG;       // reserved before motion, cleared when measured totals are saved
} day;

bool saveDay() {
  Preferences prefs;
  if (!prefs.begin("feeder", false)) return false;
  bool saved = prefs.putBytes("day", &day, sizeof(day)) == sizeof(day);
  prefs.end();
  return saved;
}

void loadDay() {
  Preferences prefs;
  if (!prefs.begin("feeder", false)) { storageReady = false; return; }
  bool existing = prefs.isKey("day");
  const size_t len = existing ? prefs.getBytesLength("day") : 0;
  const bool supported = len == sizeof(day) || len == offsetof(DayState, pendingG);
  size_t n = supported ? prefs.getBytes("day", &day, len) : 0;
  if (existing && (!supported || n != len)) storageReady = false;
  prefs.end();
  if (!n) { day.yday = -1; day.givenG = 0; day.lastMealKey = -1; day.afterFeedG = NAN; }
}
