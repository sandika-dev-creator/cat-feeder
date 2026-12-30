#pragma once
// Only Online joins a saved station. The direct AP is temporary.
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <esp_sntp.h>
#include "web_page.h"

WebServer server(80);


enum WifiState : uint8_t { WIFI_IS_OFF, WIFI_CONNECTING, WIFI_STA_OK, WIFI_AP_ON, WIFI_REST };
WifiState wifiState = WIFI_IS_OFF;
uint32_t wifiStartMs = 0, wifiLastUseMs = 0;
bool ntpDone = false, otaStarted = false;

void webInit();
bool webStarted = false;
bool relayEnabled = false;
std::atomic<uint32_t> networkEpoch{0};
std::atomic<bool> relayOnline{false};
void startServices() {
  if (!webStarted) { webInit(); webStarted = true; } else server.begin();  // the web server can only start once the Wi-Fi radio is on
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(String(OTA_PASS) == "change-me" ? (localPassword.length() ? localPassword.c_str() : cfg.apPass) : OTA_PASS);
  ArduinoOTA.onStart([]() { abortMove = true; });      // stop the motor before an update
  ArduinoOTA.begin();
  otaStarted = true;
}

void wifiOff() {
  relayOnline.store(false);
  networkEpoch.fetch_add(1);
  if (wifiState == WIFI_IS_OFF || wifiState == WIFI_REST) {
    wifiState = WIFI_IS_OFF;
    return;
  }
  if (otaStarted) { ArduinoOTA.end(); MDNS.end(); otaStarted = false; }
  if (wifiState == WIFI_AP_ON) {
    server.stop();
    WiFi.softAPdisconnect(true);
    localPassword = "";
  } else WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiState = WIFI_IS_OFF;
  ntpDone = false;
}

void joinSavedNetwork() {
  wifiOff();
  if (!onlineSelected || !cfg.wifiSsid[0]) return;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(false);
  WiFi.setSleep(powerPlan.modemSleep != 0);
  WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
  wifiState = WIFI_CONNECTING;
  wifiStartMs = millis();
}

bool openDashboard() {
  wifiOff();
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  // Use the same saved hotspot password on every start and on the OLED.
  localPassword = cfg.apPass;
  if (!WiFi.softAP(AP_NAME, localPassword.c_str())) {
    localPassword = "";
    WiFi.mode(WIFI_OFF);
    joinSavedNetwork();
    return false;
  }
  wifiState = WIFI_AP_ON;
  wifiLastUseMs = millis();
  startServices();
  logEvent("Local dashboard opened");
  return true;
}

void restRadio() {
  wifiOff();
  wifiState = WIFI_REST;
  wifiStartMs = millis();
}

const char* linkLabel() {
  if (wifiState == WIFI_AP_ON) return "Local hotspot";
  if (!onlineSelected) return "Offline";
  if (!cfg.wifiSsid[0]) return "Online: no SSID";
  if (wifiState == WIFI_REST) return "Online: waiting";
  if (wifiState == WIFI_STA_OK) return "Online: linked";
  return "Online: joining";
}

// Compare the physical RTC before writing, even when SNTP already reset ESP time.
bool syncRtcChecked() {
  if (!rtcPresent) rtcInit();
  struct tm before;
  rtcStopped = false;
  const bool valid = rtcRead(before);
  const bool stopped = rtcStopped;
  const double offset = valid ? difftime(time(nullptr), mktime(&before)) : 0;
  if (stopped || offset >= RTC_ALERT_SECONDS || offset <= -RTC_ALERT_SECONDS) {
    if (!batteryAlert && !storeFlag("rtcAlert", batteryAlert, true)) batteryAlert = true;
    logEvent(stopped ? String("RTC stopped. Check backup battery") :
             String("RTC correction (s) ") + String((long)offset) + ". Check battery");
    screenWake();
  }
  rtcSyncFailed = !rtcFromClock();
  if (rtcSyncFailed) screenWake();
  return !rtcSyncFailed;
}

void wifiLoop() {
  if (wifiState == WIFI_REST) {
    if (onlineSelected && !motorOccupied() && millis()-wifiStartMs >= powerPlan.retryMinutes*60000UL)
      joinSavedNetwork();
    return;
  }
  if (wifiState == WIFI_IS_OFF) return;
  if (wifiState == WIFI_AP_ON) {
    if (otaStarted && !motorOccupied()) ArduinoOTA.handle();
    server.handleClient();
    if (wifiState == WIFI_AP_ON && millis() - wifiLastUseMs >= powerPlan.hotspotMinutes * 60000UL && !motorOccupied())
      joinSavedNetwork();
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    if (wifiState == WIFI_STA_OK) {
      logEvent("Wi-Fi lost. Starting a bounded reconnection attempt");
      joinSavedNetwork();
    } else if (millis() - wifiStartMs >= STA_TIMEOUT_MS) {
      restRadio();
    }
    return;
  }
  if (wifiState == WIFI_CONNECTING) {
    wifiState = WIFI_STA_OK;
    configTzTime(TIMEZONE, NTP_1, NTP_2);
    logEvent("Joined saved Wi-Fi");
  }
  if (wifiState == WIFI_STA_OK && !motorOccupied() && sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
    clockTrusted = true;
    ntpDone = true;
    const bool saved = syncRtcChecked();
    logEvent(saved ? "Internet time verified on DS3231" : "Internet time set, DS3231 write failed");
  }
  relayOnline.store(clockValid());
}

// Only the main loop dispatches API handlers, for both local and online requests.
bool remoteCall = false;
String remoteArgs, remoteResult;
int remoteCode = 0;
bool hasParam(const String& name) {
  return remoteCall ? remoteArgs.indexOf("&" + name + "=") >= 0 : server.hasArg(name);
}
String param(const String& name) {
  if (!remoteCall) return server.arg(name);
  int pos = remoteArgs.indexOf("&" + name + "=");
  if (pos < 0) return "";
  pos += name.length()+2;
  return remoteArgs.substring(pos, remoteArgs.indexOf('&',pos));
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
  if (remoteCall) { remoteResult = body; remoteCode = code; return; }
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}
static void ok(const String& msg = "ok") { sendJson("{\"ok\":true,\"msg\":" + jstr(msg) + "}"); }
static void fail(const String& msg) { sendJson("{\"ok\":false,\"msg\":" + jstr(msg) + "}", 400); }
static float argF(const char* n, float def) { return hasParam(n) ? param(n).toFloat() : def; }

void apiStatus() {
  int mins; int nm = nextMeal(mins);
  String j = "{";
  j += "\"canClearHistory\":true,";
  j += "\"paired\":" + String(relayEnabled ? "true" : "false") + ",";
  j += "\"fw\":\"" FW_VERSION "\",";
  j += "\"time\":" + jstr(timeText("%H:%M")) + ",\"date\":" + jstr(timeText("%a %d %b")) + ",";
  j += "\"clock\":" + String(clockValid() ? "true" : "false") + ",";
  j += "\"batteryAlert\":" + String(batteryAlert ? "true" : "false") + ",";
  j += "\"rtcSyncFailed\":" + String(rtcSyncFailed ? "true" : "false") + ",";
  j += "\"automatic\":" + String(scheduleEnabled ? "true" : "false") + ",";
  j += "\"online\":" + String(onlineSelected ? "true" : "false") + ",";
  j += "\"power\":{\"light\":" + String(powerPlan.lightSleep) + ",\"modem\":" + String(powerPlan.modemSleep)
     + ",\"retry\":" + String(powerPlan.retryMinutes) + ",\"hotspot\":" + String(powerPlan.hotspotMinutes) + "},";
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
  j += "\"ssid\":" + jstr(remoteCall ? "" : cfg.wifiSsid) + ",";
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

void apiClearHistory() {
  if (param("confirm") != "1" || motorOccupied() || !storageReady)
    return fail("Confirm while idle with storage available");
  xSemaphoreTake(textMutex, portMAX_DELAY);
  Preferences p;
  bool saved = p.begin("feeder", false) && (!p.isKey("diary") || p.remove("diary"));
  p.end();
  if (saved) {
    diary = {};
    feedStatus.lastResult = "";
    for (auto& line : logLines) line = "";
    logHead = 0;
  }
  xSemaphoreGive(textMutex);
  if (!saved) return fail("Could not clear history");
  ok("History cleared");
}

void apiFeed() {
  if (motorOccupied() || !storageReady) return fail("Motor busy or storage unavailable");
  float g = argF("g", cfg.meals[0].grams);
  if (feedStatus.busy) return fail("Already feeding");
  if (!requestFeed(constrain(g, 1.0f, 100.0f), FeedSource::Web)) return fail("Could not start");
  ok("Feeding " + String(g, 0) + " g");
}

bool selectNetwork(bool online) {
  if (motorOccupied() || !storageReady) return false;
  if (onlineSelected != online && !storeFlag("online",onlineSelected,online)) return false;
  if (!online || wifiState != WIFI_STA_OK) joinSavedNetwork();
  screenWake();
  return true;
}

void apiMode() {
  const String value = param("schedule");
  if (value != "1" && value != "0") return fail("Specify scheduled feeding on or off");
  if (motorOccupied() || !storageReady || !storeFlag("schedule",scheduleEnabled,value=="1"))
    return fail("Wait for idle and check storage");
  const char* msg = scheduleEnabled ? "Schedules enabled" : "Schedules paused";
  logEvent(msg);
  ok(msg);
}

void apiPower() {
  if (motorOccupied() || !storageReady) return fail("Wait for idle and check storage");
  PowerPlan next;
  int retry = param("retry").toInt(), hotspot = param("hotspot").toInt();
  if (retry < 1 || retry > 60 || hotspot < 1 || hotspot > 30 ||
      (param("light") != "0" && param("light") != "1") ||
      (param("modem") != "0" && param("modem") != "1")) return fail("Invalid power settings");
  next.retryMinutes = retry;
  next.hotspotMinutes = hotspot;
  next.lightSleep = param("light") == "1";
  next.modemSleep = param("modem") == "1";
  if (!savePower(next)) return fail("Power settings not saved");
  if (wifiState == WIFI_STA_OK) WiFi.setSleep(powerPlan.modemSleep != 0);
  ok("Power settings saved");
}

void apiMeals() {
  if (motorOccupied() || !storageReady) return fail("Wait for idle and check storage");
  const Settings before = cfg;
  Settings candidate = cfg;
  for (int i = 0; i < MAX_MEALS; i++) {
    String n = String(i);
    if (!hasParam("t" + n)) continue;
    Meal& m = candidate.meals[i];
    m.on = param("e" + n) == "1";
    String t = param("t" + n);
    if (!m.on && !t.length()) continue;
    if (t.length() != 5 || t[2] != ':' || !isDigit(t[0]) || !isDigit(t[1]) ||
        !isDigit(t[3]) || !isDigit(t[4]) || t.substring(0,2).toInt() > 23 ||
        t.substring(3).toInt() > 59) return fail("Enter a valid meal time");
    m.hour = t.substring(0,2).toInt();
    m.minute = t.substring(3).toInt();
    if (hasParam("g" + n)) m.grams = param("g" + n).toFloat();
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
  ok(!scheduleEnabled ? "Saved. Scheduled feeding is paused." :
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
  if (LOAD_CELL_CONNECTED && hasParam("usescale")) cfg.useScale = param("usescale") == "1";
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
  const bool fwd = param("d") != "b";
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
void apiClockCheck() {
  if (param("ack") == "1") {
    if (!storeFlag("rtcAlert", batteryAlert, false)) return fail("Could not dismiss warning");
    return ok("Battery reminder dismissed");
  }
  if (!remoteCall || wifiState != WIFI_STA_OK) return fail("Online connection required");
  // Remote clients cannot submit a timestamp to the feeder.
  configTzTime(TIMEZONE, NTP_1, NTP_2);
  ok("Internet time requested");
}
void apiTime() {
  if (motorOccupied()) return fail("Wait for feeding to finish");
  long e = param("epoch").toInt();
  if (e < 1704067200) return fail("Bad time");
  struct timeval tv = { (time_t)e, 0 };
  if (settimeofday(&tv, nullptr) != 0) return fail("Could not set ESP32 time");
  clockTrusted = true;
  const bool saved = syncRtcChecked();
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
  if (!param("ssid").length()) return fail("Enter the hotspot or router SSID");
  if (param("ssid").length()>32 || param("pass").length()>63 ||
      (param("ap").length() && (param("ap").length()<8 || param("ap").length()>32)))
    return fail("Check SSID or password length");
  if (hasParam("ssid") && param("ssid") != cfg.wifiSsid) cfg.wifiPass[0] = 0;
  if (hasParam("ssid")) strlcpy(cfg.wifiSsid, param("ssid").c_str(), sizeof(cfg.wifiSsid));
  if (param("pass").length()) strlcpy(cfg.wifiPass, param("pass").c_str(), sizeof(cfg.wifiPass));
  if (hasParam("ap") && param("ap").length() >= 8) strlcpy(cfg.apPass, param("ap").c_str(), sizeof(cfg.apPass));
  if (!saveSettings()) { cfg = before; return fail("Settings save failed"); }
  ok(onlineSelected ? "Saved. Joining Wi-Fi." : "Saved. Select Online on the OLED to connect.");
  delay(300);
  joinSavedNetwork();
}
void apiWifiOff() { ok("Closing local hotspot"); delay(250); joinSavedNetwork(); }
#include "relay.h"

void webInit() {
  server.on("/", HTTP_GET, []() {
    wifiLastUseMs = millis();
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html", reinterpret_cast<const char*>(WEB_PAGE), sizeof(WEB_PAGE));
  });
  server.on("/api/status",   HTTP_GET,  apiStatus);
  server.on("/api/history/clear", HTTP_POST, apiClearHistory);
  server.on("/api/log",      HTTP_GET,  apiLog);
  server.on("/api/feed",     HTTP_POST, apiFeed);
  server.on("/api/stop",     HTTP_POST, apiStop);
  server.on("/api/power",    HTTP_POST, apiPower);
  server.on("/api/mode",     HTTP_POST, apiMode);
  server.on("/api/meals",    HTTP_POST, apiMeals);
  server.on("/api/settings", HTTP_POST, apiSettings);
  server.on("/api/tare",     HTTP_POST, apiTare);
  server.on("/api/scalecal", HTTP_POST, apiScaleCal);
  server.on("/api/jog",      HTTP_POST, apiJog);
  server.on("/api/clear",    HTTP_POST, apiClear);
  server.on("/api/clockcheck", HTTP_POST, apiClockCheck);
  server.on("/api/time",     HTTP_POST, apiTime);
  server.on("/api/relay", HTTP_POST, apiRelaySetup);
  server.on("/api/wifi",     HTTP_POST, apiWifi);
  server.on("/api/wifioff",  HTTP_POST, apiWifiOff);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
}
