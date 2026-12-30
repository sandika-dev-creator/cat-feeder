// ============================================================================
//  net.h  -  Wi-Fi (only when you want it), the web page, the web API, internet time, updates over Wi-Fi.
//
//  Automatic uses temporary Wi-Fi. Wi-Fi controlled keeps the radio on.
//   - Select Wi-Fi in the OLED menu. Using the page keeps Wi-Fi on.
//   - It first tries YOUR Wi-Fi (name and password set on the web page, stored in flash).
//     Page: http://catfeeder.local  or the IP shown on the OLED.
//   - Not found within 20 s (or never set) -> the feeder makes its OWN hotspot "CatFeeder"
//     (password catfeeder123 until you change it). Page: http://192.168.4.1
//   - On your Wi-Fi the clock is set from the internet and stored in the DS3231.
//     On the hotspot the page sends your phone's time instead.
//   - While Wi-Fi is on, the Arduino IDE can upload new firmware over the air (OTA, password OTA_PASS).
//
//  WEB API (the page in web_page.h uses these; any app could too). All answers are JSON.
//    GET  /api/status                      everything the page shows
//    GET  /api/log                         the last 24 events
//    POST /api/feed      g=20              feed now (g optional: default = first meal's grams)
//    POST /api/stop                        stop the motor at once
//    POST /api/meals     e0=1&t0=07:00&g0=20 ... e5,t5,g5
//    POST /api/settings  limit, maxbowl, gpt, inflight, rpm, back, usescale, screen
//    POST /api/tare                        empty bowl on the plate -> 0 g
//    POST /api/scalecal  w=100             known weight in the bowl
//    POST /api/jog       d=f|b             one test turn forward / back
//    POST /api/clear                       clear the alarm
//    POST /api/time      epoch=1766140000  set the clock (the page sends the phone's time)
//    POST /api/wifi      ssid=..&pass=..&ap=..   save Wi-Fi details (then reconnects)
//    POST /api/wifioff                     switch Wi-Fi off now
// ============================================================================
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <esp_sntp.h>
#include "web_page.h"

WebServer server(80);


enum WifiState : uint8_t { WIFI_IS_OFF, WIFI_CONNECTING, WIFI_STA_OK, WIFI_AP_ON };
WifiState wifiState = WIFI_IS_OFF;
uint32_t wifiStartMs = 0, wifiLastUseMs = 0;
bool ntpDone = false, otaStarted = false;

String wifiLine() {
  switch (wifiState) {
    case WIFI_CONNECTING: return "Wi-Fi connecting...";
    case WIFI_STA_OK:     return WiFi.localIP().toString();
    case WIFI_AP_ON:      return String("Hotspot ") + AP_NAME;
    default:              return "Wi-Fi off";
  }
}

void webInit();
bool webStarted = false;
void startServices() {
  if (!webStarted) { webInit(); webStarted = true; }  // the web server can only start once the Wi-Fi radio is on
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASS);
  ArduinoOTA.onStart([]() { abortMove = true; });      // stop the motor before an update
  ArduinoOTA.begin();
  otaStarted = true;
}

void wifiOn() {
  wifiLastUseMs = millis();
  if (wifiState != WIFI_IS_OFF) return;
  WiFi.persistent(false);
  if (strlen(cfg.wifiSsid) > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(HOSTNAME);
    WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
    wifiState = WIFI_CONNECTING;
    logEvent(String("Wi-Fi on, connecting to ") + cfg.wifiSsid);
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_NAME, cfg.apPass);
    wifiState = WIFI_AP_ON;
    startServices();
    logEvent("Wi-Fi on: hotspot " AP_NAME " (no home Wi-Fi set)");
  }
  wifiStartMs = millis();
}

void wifiOff() {
  if (wifiState == WIFI_IS_OFF) return;
  if (otaStarted) { ArduinoOTA.end(); MDNS.end(); otaStarted = false; }
  WiFi.disconnect(true);
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiState = WIFI_IS_OFF;
  ntpDone = false;
  logEvent("Wi-Fi off");
}

// Call from loop(): moves the Wi-Fi through its states, keeps the time, switches off when unused.
void wifiLoop() {
  if (wifiState == WIFI_IS_OFF) return;
  if (wifiState == WIFI_CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      wifiState = WIFI_STA_OK;
      startServices();
      configTzTime(TIMEZONE, NTP_1, NTP_2);          // ask the internet for the time (answer comes in the background)
      logEvent("Wi-Fi connected: http://" + WiFi.localIP().toString() + "  (or http://" HOSTNAME ".local)");
    } else if (millis() - wifiStartMs > STA_TIMEOUT_MS) {
      WiFi.disconnect(true);
      WiFi.mode(WIFI_AP);
      WiFi.softAP(AP_NAME, cfg.apPass);
      wifiState = WIFI_AP_ON;
      startServices();
      logEvent("Home Wi-Fi not found: hotspot " AP_NAME " on, page http://192.168.4.1");
    }
  }
  if (wifiState == WIFI_STA_OK && !ntpDone && sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
    clockTrusted = true;
    ntpDone = true;
    const bool saved = rtcFromClock();
    logEvent(saved ? "Internet time verified on DS3231" : "Internet time set, DS3231 write failed");
  }
  static uint32_t lastReconnect = 0;
  if (wifiState == WIFI_STA_OK && WiFi.status() != WL_CONNECTED &&
      millis() - lastReconnect >= 10000UL) {
    lastReconnect = millis();
    WiFi.reconnect();
  }
  if (otaStarted && !motorOccupied()) ArduinoOTA.handle();
  server.handleClient();
  if (automatic && millis() - wifiLastUseMs > WIFI_ON_MINUTES * 60000UL && !motorOccupied()) wifiOff();
}

// ---------- small JSON helpers (no library needed) ----------
static String jstr(const String& s) {
  String o = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c >= 0x20) o += c;
  }
  return o + "\"";
}
static String two(int v) { return (v < 10 ? "0" : "") + String(v); }
static void sendJson(const String& body, int code = 200) {
  wifiLastUseMs = millis();
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}
static void ok(const String& msg = "ok") { sendJson("{\"ok\":true,\"msg\":" + jstr(msg) + "}"); }
static void fail(const String& msg) { sendJson("{\"ok\":false,\"msg\":" + jstr(msg) + "}", 400); }
static float argF(const char* n, float def) { return server.hasArg(n) ? server.arg(n).toFloat() : def; }

void apiStatus() {
  int mins; int nm = nextMeal(mins);
  String j = "{";
  j += "\"fw\":\"" FW_VERSION "\",";
  j += "\"time\":" + jstr(timeText("%H:%M")) + ",\"date\":" + jstr(timeText("%a %d %b")) + ",";
  j += "\"clock\":" + String(clockValid() ? "true" : "false") + ",";
  j += "\"automatic\":" + String(automatic ? "true" : "false") + ",";
  j += "\"busy\":" + String(motorOccupied() ? "true" : "false") + ",";
  j += "\"target\":" + String(feedStatus.targetG, 1) + ",\"delivered\":" + String(feedStatus.deliveredG, 1) + ",";
  j += "\"alarm\":" + jstr(alarmText(feedStatus.alarm)) + ",";
  j += "\"storage\":" + String(storageReady ? "true" : "false") + ",";
  j += "\"success\":" + jstr(lastSuccess()) + ",";
  j += "\"last\":" + jstr(getResult()) + ",";
  j += "\"scale\":" + String(scaleUsable() ? "true" : "false") + ",\"bowl\":" + String(scale.bowlG, 1) + ",";
  j += "\"sensor\":" + String(sensor.present && sensor.magnetOk ? "true" : "false") + ",\"angle\":" + String(sensorAngle360(), 1) + ",";
  struct tm today;
  float total = localNow(today) && day.yday != dayNumber(today) && day.yday != today.tm_yday ? 0 : day.givenG;
  j += "\"today\":" + String(total, 1) + ",\"limit\":" + String(cfg.dailyMaxG, 0) + ",";
  j += "\"next\":" + (nm >= 0 ? jstr(two(cfg.meals[nm].hour) + ":" + two(cfg.meals[nm].minute)) : String("null")) + ",";
  j += "\"nextIn\":" + String(nm >= 0 ? mins : -1) + ",";
  j += "\"wifi\":" + jstr(wifiState == WIFI_AP_ON ? "hotspot" : "home") + ",\"ip\":" + jstr(wifiState == WIFI_AP_ON ? "192.168.4.1" : WiFi.localIP().toString()) + ",";
  j += "\"ssid\":" + jstr(cfg.wifiSsid) + ",";
  j += "\"set\":{\"limit\":" + String(cfg.dailyMaxG, 0) + ",\"maxbowl\":" + String(cfg.maxInBowlG, 0) + ",\"gpt\":" + String(cfg.gramsPerTurn, 2) +
       ",\"inflight\":" + String(cfg.inFlightG, 1) + ",\"rpm\":" + String(cfg.rpm, 0) + ",\"back\":" + String(cfg.backTurn, 2) +
       ",\"usescale\":" + String(LOAD_CELL_CONNECTED && cfg.useScale ? "true" : "false") + ",\"screen\":" + String(cfg.screenOffS) + "},";
  j += "\"meals\":[";
  for (int i = 0; i < MAX_MEALS; i++) {
    const Meal& m = cfg.meals[i];
    if (i) j += ",";
    j += "{\"on\":" + String(m.on ? "true" : "false") + ",\"t\":\"" + two(m.hour) + ":" + two(m.minute) + "\",\"g\":" + String(m.grams, 0) + "}";
  }
  j += "]}";
  sendJson(j);
}

void apiLog() {
  String j = "{\"log\":[";
  bool first = true;
  xSemaphoreTake(textMutex, portMAX_DELAY);
  for (int i = 1; i <= LOG_SIZE; i++) {
    const String& e = logLines[(logHead - i + LOG_SIZE) % LOG_SIZE];
    if (!e.length()) continue;
    if (!first) j += ",";
    j += jstr(e); first = false;
  }
  xSemaphoreGive(textMutex);
  sendJson(j + "]}");
}

void apiFeed() {
  if (motorOccupied() || !storageReady) return fail("Motor busy or storage unavailable");
  float g = argF("g", cfg.meals[0].grams);
  if (feedStatus.busy) return fail("Already feeding");
  if (!requestFeed(constrain(g, 1.0f, 100.0f), FeedSource::Web)) return fail("Could not start");
  ok("Feeding " + String(g, 0) + " g");
}

bool setOperatingMode(bool enable) {
  if (motorOccupied() || !storageReady || !storePolicy(enable)) return false;
  wifiLastUseMs = millis();
  if (!enable) wifiOn();
  screenWake();
  logEvent(enable ? "Automatic selected" : "Wi-Fi controlled: schedules paused");
  return true;
}

void apiMode() {
  String choice = server.arg("mode");
  if (choice != "auto" && choice != "wifi") return fail("Invalid mode");
  if (!setOperatingMode(choice == "auto")) return fail("Wait for idle and check storage");
  ok(automatic ? "Automatic saved" : "Wi-Fi controlled saved. Scheduled meals paused.");
}

void apiMeals() {
  if (motorOccupied() || !storageReady) return fail("Wait for idle and check storage");
  const Settings before = cfg;
  Settings candidate = cfg;
  for (int i = 0; i < MAX_MEALS; i++) {
    String n = String(i);
    if (!server.hasArg("t" + n)) continue;
    Meal& m = candidate.meals[i];
    m.on = server.arg("e" + n) == "1";
    String t = server.arg("t" + n);
    if (!m.on && !t.length()) continue;
    if (t.length() != 5 || t[2] != ':' || !isDigit(t[0]) || !isDigit(t[1]) ||
        !isDigit(t[3]) || !isDigit(t[4]) || t.substring(0,2).toInt() > 23 ||
        t.substring(3).toInt() > 59) return fail("Enter a valid meal time");
    m.hour = t.substring(0,2).toInt();
    m.minute = t.substring(3).toInt();
    if (server.hasArg("g" + n)) m.grams = server.arg("g" + n).toFloat();
    if (!(m.grams >= 1 && m.grams <= 100)) return fail("Use 1 to 100 grams per meal");
  }
  for (int i=0; i<MAX_MEALS; ++i) {
    const Meal& m = candidate.meals[i];
    for (int k=0; k<i; ++k) {
      const Meal& other = candidate.meals[k];
      if (m.on && other.on && m.hour == other.hour && m.minute == other.minute)
        return fail("Use different times for enabled meals");
    }
  }
  cfg = candidate;
  if (!saveSettings()) { cfg = before; return fail("Meal save failed"); }
  logEvent("Meal times saved");
  ok(!automatic ? "Saved. Switch to Automatic to run meals." :
     clockValid() ? "Saved. Schedule active." : "Saved. Set clock to start.");
}

void apiSettings() {
  if (motorOccupied() || !storageReady) return fail("Wait for idle and check storage");
  const Settings before = cfg;
  cfg.dailyMaxG    = constrain(argF("limit", cfg.dailyMaxG), 5.0f, 500.0f);
  cfg.maxInBowlG   = constrain(argF("maxbowl", cfg.maxInBowlG), 0.0f, 300.0f);
  cfg.gramsPerTurn = constrain(argF("gpt", cfg.gramsPerTurn), 0.5f, 40.0f);
  cfg.inFlightG    = constrain(argF("inflight", cfg.inFlightG), 0.0f, 10.0f);
  cfg.rpm          = constrain(argF("rpm", cfg.rpm), 10.0f, 120.0f);
  cfg.backTurn     = constrain(argF("back", cfg.backTurn), 0.0f, 0.5f);
  cfg.screenOffS   = (uint8_t)constrain(argF("screen", cfg.screenOffS), 10.0f, 250.0f);
  if (LOAD_CELL_CONNECTED && server.hasArg("usescale")) cfg.useScale = server.arg("usescale") == "1";
  if (!saveSettings()) { cfg = before; return fail("Settings save failed"); }
  logEvent("Settings saved");
  ok("Saved");
}

void apiTare()     { if (motorOccupied()) return fail("Feeding"); scaleTare() ? ok("Bowl set to 0 g") : fail("Scale not found"); }
void apiScaleCal() {
  if (motorOccupied()) return fail("Feeding");
  float w = argF("w", 0);
  scaleCalibrate(w) ? ok("Scale calibrated") : fail("Put the weight in the bowl first (tare the empty bowl before)");
}
void apiJog() {
  if (motorOccupied() || !storageReady) return fail("Motor busy or storage unavailable");
  if (feedStatus.busy || xSemaphoreTake(motorMutex, 0) != pdTRUE) return fail("Motor busy");
  const bool fwd = server.arg("d") != "b";
  jogBusy = true;
  abortMove = false;
  sensorCheck();
  const MoveResult result = augerMove(fwd ? 1.0f : -1.0f, cfg.rpm);
  jogBusy = false;
  xSemaphoreGive(motorMutex);
  const String message = String(fwd ? "Test turn forward" : "Test turn back")
    + (result == MOVE_STALL ? ": jammed" : result == MOVE_ABORT ? ": interrupted" : ": ok");
  logEvent(message);
  if (result == MOVE_OK) ok(message);
  else fail(message);
}
void apiStop()  { abortMove = true; ok("Stopping"); }
void apiClear() { feedStatus.alarm = ALARM_NONE; logEvent("Alarm cleared"); ok("Cleared"); }
void apiTime() {
  long e = server.arg("epoch").toInt();
  if (e < 1704067200) return fail("Bad time");
  struct timeval tv = { (time_t)e, 0 };
  if (settimeofday(&tv, nullptr) != 0) return fail("Could not set ESP32 time");
  clockTrusted = true;
  const bool saved = rtcFromClock();
  if (!saved) {
    logEvent("Phone time set, DS3231 write failed");
    return fail("ESP32 time set, but DS3231 did not save it. Check its wiring and retry.");
  }
  logEvent("Phone time verified on DS3231");
  ok("Clock set and verified on DS3231");
}
void apiWifi() {
  if (motorOccupied() || !storageReady) return fail("Wait for idle and check storage");
  const Settings before = cfg;
  if (server.hasArg("ssid")) strlcpy(cfg.wifiSsid, server.arg("ssid").c_str(), sizeof(cfg.wifiSsid));
  if (server.hasArg("pass")) strlcpy(cfg.wifiPass, server.arg("pass").c_str(), sizeof(cfg.wifiPass));
  if (server.hasArg("ap") && server.arg("ap").length() >= 8) strlcpy(cfg.apPass, server.arg("ap").c_str(), sizeof(cfg.apPass));
  if (!saveSettings()) { cfg = before; return fail("Settings save failed"); }
  ok("Saved. Reconnecting...");
  delay(300);
  wifiOff(); wifiOn();
}
void apiWifiOff() { if (!automatic) return fail("Select Automatic before turning Wi-Fi off"); ok("Wi-Fi off"); delay(300); wifiOff(); }

void webInit() {
  server.on("/", HTTP_GET, []() { wifiLastUseMs = millis(); server.send_P(200, "text/html", WEB_PAGE); });
  server.on("/api/status",   HTTP_GET,  apiStatus);
  server.on("/api/log",      HTTP_GET,  apiLog);
  server.on("/api/feed",     HTTP_POST, apiFeed);
  server.on("/api/stop",     HTTP_POST, apiStop);
  server.on("/api/mode",     HTTP_POST, apiMode);
  server.on("/api/meals",    HTTP_POST, apiMeals);
  server.on("/api/settings", HTTP_POST, apiSettings);
  server.on("/api/tare",     HTTP_POST, apiTare);
  server.on("/api/scalecal", HTTP_POST, apiScaleCal);
  server.on("/api/jog",      HTTP_POST, apiJog);
  server.on("/api/clear",    HTTP_POST, apiClear);
  server.on("/api/time",     HTTP_POST, apiTime);
  server.on("/api/wifi",     HTTP_POST, apiWifi);
  server.on("/api/wifioff",  HTTP_POST, apiWifiOff);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
}
