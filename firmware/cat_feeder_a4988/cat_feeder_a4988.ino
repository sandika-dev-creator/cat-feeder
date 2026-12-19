// Cat feeder firmware: ESP32 + A4988 (or DRV8825) + NEMA 17 auger
//
// Board:      "ESP32 Dev Module" (Arduino IDE, esp32 board package by Espressif)
// Libraries:  none needed for the basic version
//             RTClib (by Adafruit)              - only if USE_RTC 1
//             HX711 (by Bogdan Necula / bogde)  - only if USE_SCALE 1
//
// What it does:
//  - Feeds on a daily schedule (up to 4 meals), time from the internet (NTP)
//  - Turns the auger 1 turn forward, 1/4 turn back, repeated (frees stuck kibble)
//  - Soft start and stop on every move, so the motor doesn't skip steps
//  - Web page on your Wi-Fi: feed now, test turns, schedule, portion, calibration
//  - Push button: feed one meal now
//  - Daily limit, so the cat can't be overfed by repeated button presses
//  - Settings and the last feeding are kept in flash, so they survive power cuts
//
// The A4988 can't tell when the auger is jammed. With USE_SCALE 1 the feeder
// weighs the bowl and raises an alarm when no food comes out.
//
// Wiring: see SHOPPING_AND_WIRING.md (A4988 section)

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>

#define USE_RTC   0   // 1 = DS3231 module fitted (keeps time without Wi-Fi)
#define USE_SCALE 0   // 1 = load cell + HX711 under the bowl (exact portions)

#if USE_RTC
#include <RTClib.h>
RTC_DS3231 rtc;
#endif
#if USE_SCALE
#include <HX711.h>
HX711 scale;
const float SCALE_FACTOR = 420.0;  // set this from your own load cell calibration
const float IN_FLIGHT_G  = 2.0;    // food still falling when the motor stops
#endif

// ---------- your settings ----------
const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const long  TZ_OFFSET = 5 * 3600 + 30 * 60;   // Sri Lanka, UTC+5:30

// ---------- pins ----------
const int PIN_STEP = 25, PIN_DIR = 26, PIN_EN = 27;   // A4988 STEP, DIR, ENABLE
const int PIN_BUTTON = 33, PIN_BUZZER = 32;
const int PIN_HX_DT = 18, PIN_HX_SCK = 19;
// MS1, MS2, MS3 are wired to 3.3 V on the board (1/16 microstepping).

// ---------- motor ----------
const int   MICROSTEPS = 16;
const long  STEPS_PER_REV = 200L * MICROSTEPS;
const float RPM = 40;               // slow = more force for the 44 mm auger
const float START_RPM = 10;         // soft start speed
const float RAMP_REVS = 0.15;       // turns used to speed up and slow down
const float BACK_TURN = 0.25;       // turns backwards after each forward turn
const bool  DIR_FORWARD = true;     // flip this if food moves the wrong way
const float MAX_GRAMS_PER_DAY = 150;  // safety limit for all feedings in one day

WebServer server(80);
Preferences prefs;

// ---------- settings kept in flash ----------
const int MAX_MEALS = 4;
struct Settings {
  bool  enabled[MAX_MEALS];
  int   hour[MAX_MEALS];
  int   minute[MAX_MEALS];
  float grams;         // per meal
  float gramsPerRev;   // from calibration
} cfg;

int   lastFedKey = -1;   // day*1440 + minute of the last scheduled meal
int   todayYday = -1;    // day of year the total below belongs to
float todayGrams = 0;    // grams given today

void defaultSettings() {
  const int h[MAX_MEALS] = {7, 12, 18, 22};
  for (int i = 0; i < MAX_MEALS; i++) {
    cfg.enabled[i] = i < 3;
    cfg.hour[i] = h[i];
    cfg.minute[i] = 0;
  }
  cfg.grams = 20;
  cfg.gramsPerRev = 8.0;
}

void loadSettings() {
  prefs.begin("feeder", true);
  bool ok = prefs.getBytes("cfg", &cfg, sizeof(cfg)) == sizeof(cfg);
  lastFedKey = prefs.getInt("lastKey", -1);
  todayYday = prefs.getInt("yday", -1);
  todayGrams = prefs.getFloat("today", 0);
  prefs.end();
  if (!ok) defaultSettings();
}

void saveSettings() {
  prefs.begin("feeder", false);
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
}

void saveFeedState() {
  prefs.begin("feeder", false);
  prefs.putInt("lastKey", lastFedKey);
  prefs.putInt("yday", todayYday);
  prefs.putFloat("today", todayGrams);
  prefs.end();
}

// ---------- event log (last few events, shown on the web page) ----------
const int LOG_SIZE = 12;
String eventLog[LOG_SIZE];
int logHead = 0;

bool clockSet() {
  struct tm t;
  return getLocalTime(&t, 10) && t.tm_year >= 120;
}

String timeString() {
  struct tm t;
  if (!getLocalTime(&t, 10) || t.tm_year < 120) return "--:--";
  char buf[20];
  strftime(buf, sizeof(buf), "%d/%m %H:%M", &t);
  return buf;
}

void logEvent(const String& msg) {
  eventLog[logHead] = timeString() + "  " + msg;
  logHead = (logHead + 1) % LOG_SIZE;
  Serial.println(msg);
}

void beep(int times, int ms) {
  for (int i = 0; i < times; i++) {
    digitalWrite(PIN_BUZZER, HIGH); delay(ms);
    digitalWrite(PIN_BUZZER, LOW);  delay(ms);
  }
}

// ---------- motor ----------

// Microseconds between steps at a given speed.
unsigned long stepInterval(float rpm) {
  return (unsigned long)(60.0e6 / (rpm * STEPS_PER_REV));
}

// Turns the auger with a soft start and stop.
void turn(float revs, bool forward) {
  long steps = lround(revs * STEPS_PER_REV);
  long ramp = min((long)(RAMP_REVS * STEPS_PER_REV), steps / 2);
  unsigned long slow = stepInterval(START_RPM), fast = stepInterval(RPM);
  digitalWrite(PIN_DIR, forward == DIR_FORWARD ? HIGH : LOW);
  delayMicroseconds(5);
  for (long i = 0; i < steps; i++) {
    long edge = min(i, steps - 1 - i);   // distance from the nearest end of the move
    unsigned long us = edge < ramp ? slow - (slow - fast) * edge / ramp : fast;
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(4);
    digitalWrite(PIN_STEP, LOW);
    delayMicroseconds(us - 4);
    if ((i & 511) == 0) yield();
  }
}

void motorOn()  { digitalWrite(PIN_EN, LOW);  delay(5); }
void motorOff() { digitalWrite(PIN_EN, HIGH); }   // off between feeds: cool and quiet

// ---------- feeding ----------
void resetDayIfNeeded() {
  struct tm t;
  if (!getLocalTime(&t, 10) || t.tm_year < 120) return;
  if (t.tm_yday != todayYday) {
    todayYday = t.tm_yday;
    todayGrams = 0;
    saveFeedState();
  }
}

#if USE_SCALE
float bowlWeight() { return scale.get_units(3); }
#endif

// Turns forward `revs` net turns (1 forward, BACK_TURN back, repeated).
// With the scale, stops as soon as `grams` have arrived in the bowl.
float runAuger(float revs, float grams, bool useScale) {
  float done = 0;
#if USE_SCALE
  float startW = useScale ? bowlWeight() : 0;
  if (useScale) revs *= 2;   // the scale decides; this is only a safety limit
#endif
  motorOn();
  while (done < revs) {
#if USE_SCALE
    if (useScale && bowlWeight() - startW >= grams - IN_FLIGHT_G) break;
#endif
    float fwd = min(1.0f, revs - done + BACK_TURN);
    turn(fwd, true);
    turn(BACK_TURN, false);
    done += fwd - BACK_TURN;
  }
  motorOff();
#if USE_SCALE
  if (useScale) return bowlWeight() - startW;
#endif
  return grams;
}

bool feed(float grams, const String& reason) {
  resetDayIfNeeded();
  // The limit needs a working clock to know when a new day starts.
  if (clockSet() && todayGrams + grams > MAX_GRAMS_PER_DAY) {
    logEvent(reason + ": skipped, daily limit of " + String(MAX_GRAMS_PER_DAY, 0) + " g reached");
    return false;
  }
  float got = runAuger(grams / cfg.gramsPerRev, grams, true);
  todayGrams += got;
  saveFeedState();
#if USE_SCALE
  if (got < grams * 0.5) {
    logEvent(reason + ": only " + String(got, 0) + " g came out. Jammed or tank empty?");
    beep(5, 300);
    return false;
  }
#endif
  logEvent(reason + ": " + String(got, 0) + " g");
  return true;
}

// ---------- time ----------
void setupTime(bool wifiOk) {
  configTime(TZ_OFFSET, 0, "pool.ntp.org", "time.google.com");
  struct tm t;
  bool synced = wifiOk && getLocalTime(&t, 10000);
#if USE_RTC
  if (rtc.begin()) {
    if (synced) {
      rtc.adjust(DateTime(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec));
    } else if (!rtc.lostPower()) {
      struct timeval tv = { (time_t)(rtc.now().unixtime() - TZ_OFFSET), 0 };
      settimeofday(&tv, nullptr);
      synced = true;
    }
  }
#endif
  logEvent(synced ? "Clock set" : "No clock yet, schedule waits for Wi-Fi");
}

// ---------- web page ----------
String two(int v) { return String(v < 10 ? "0" : "") + String(v); }

void handleRoot() {
  resetDayIfNeeded();
  String h = F("<!doctype html><html><head><meta name=viewport content='width=device-width,initial-scale=1'>"
               "<title>Cat feeder</title><style>body{font-family:sans-serif;max-width:480px;margin:auto;padding:12px}"
               "button,input{font-size:16px;padding:6px;margin:3px 0}.log{font-size:13px;color:#555}"
               "form{display:inline}</style></head><body>");
  h += "<h2>Cat feeder</h2><p>Time: " + timeString() + "<br>Today: " + String(todayGrams, 0) +
       " g of " + String(MAX_GRAMS_PER_DAY, 0) + " g limit</p>";
  h += F("<p><form action=/feed><button>Feed one meal now</button></form></p>");
  h += F("<h3>Test</h3><p><form action=/jog><input type=hidden name=d value=f><button>1 turn forward</button></form> "
         "<form action=/jog><input type=hidden name=d value=b><button>1 turn back</button></form></p>");
  h += F("<h3>Schedule</h3><form action=/save>");
  for (int i = 0; i < MAX_MEALS; i++) {
    h += "<div><input type=checkbox name=e" + String(i) + (cfg.enabled[i] ? " checked" : "") + "> ";
    h += "<input type=time name=t" + String(i) + " value=" + two(cfg.hour[i]) + ":" + two(cfg.minute[i]) + "></div>";
  }
  h += "<p>Grams per meal: <input name=g type=number step=1 min=1 max=100 value=" + String(cfg.grams, 0) + "></p>";
  h += "<p>Grams per turn: <input name=r type=number step=0.1 min=0.5 max=40 value=" + String(cfg.gramsPerRev, 1) + "></p>";
  h += F("<button>Save</button></form>");
  h += F("<h3>Calibrate</h3><p>Put an empty cup under the outlet, press Run, then weigh the food.</p>"
         "<p><form action=/calibrate><button>Run 5 turns</button></form></p>"
         "<p><form action=/setcal>Food from 5 turns (g): <input name=w type=number step=0.1 min=1>"
         "<button>Set</button></form></p>");
  h += F("<h3>Recent events</h3><div class=log>");
  for (int i = 1; i <= LOG_SIZE; i++) {
    const String& e = eventLog[(logHead - i + LOG_SIZE) % LOG_SIZE];
    if (e.length()) h += e + "<br>";
  }
  h += F("</div></body></html>");
  server.send(200, "text/html", h);
}

void redirectHome() {
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleFeed() {
  feed(cfg.grams, "Manual feed (web)");
  redirectHome();
}

void handleJog() {
  bool fwd = server.arg("d") != "b";
  motorOn();
  turn(1.0, fwd);
  motorOff();
  logEvent(fwd ? "Test: 1 turn forward" : "Test: 1 turn back");
  redirectHome();
}

void handleSave() {
  for (int i = 0; i < MAX_MEALS; i++) {
    cfg.enabled[i] = server.hasArg("e" + String(i));
    String t = server.arg("t" + String(i));
    if (t.length() >= 5) {
      cfg.hour[i] = constrain(t.substring(0, 2).toInt(), 0, 23);
      cfg.minute[i] = constrain(t.substring(3, 5).toInt(), 0, 59);
    }
  }
  if (server.hasArg("g")) cfg.grams = constrain(server.arg("g").toFloat(), 1.0f, 100.0f);
  if (server.hasArg("r")) cfg.gramsPerRev = constrain(server.arg("r").toFloat(), 0.5f, 40.0f);
  saveSettings();
  logEvent("Settings saved");
  redirectHome();
}

void handleCalibrate() {
  runAuger(5, 0, false);
  logEvent("Calibration: 5 turns done, weigh the food");
  redirectHome();
}

void handleSetCal() {
  float w = server.arg("w").toFloat();
  if (w > 0) {
    cfg.gramsPerRev = w / 5.0;
    saveSettings();
    logEvent("Calibrated: " + String(cfg.gramsPerRev, 2) + " g per turn");
  }
  redirectHome();
}

// ---------- schedule, button, Wi-Fi ----------
void checkSchedule() {
  struct tm t;
  if (!getLocalTime(&t, 10) || t.tm_year < 120) return;   // clock not set yet
  int key = t.tm_yday * 1440 + t.tm_hour * 60 + t.tm_min;
  if (key == lastFedKey) return;
  for (int i = 0; i < MAX_MEALS; i++) {
    if (cfg.enabled[i] && t.tm_hour == cfg.hour[i] && t.tm_min == cfg.minute[i]) {
      lastFedKey = key;   // saved by feed(), so a reboot in the same minute can't feed twice
      feed(cfg.grams, "Meal " + String(i + 1));
      return;
    }
  }
}

void checkButton() {
  static unsigned long pressedAt = 0;
  if (digitalRead(PIN_BUTTON) == LOW) {
    if (pressedAt == 0) pressedAt = millis();
  } else {
    if (pressedAt && millis() - pressedAt > 50) feed(cfg.grams, "Manual feed (button)");
    pressedAt = 0;
  }
}

void checkWifi() {
  static unsigned long lastTry = 0;
  if (WiFi.status() == WL_CONNECTED || millis() - lastTry < 30000) return;
  lastTry = millis();
  WiFi.reconnect();
}

// ---------- setup / loop ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_STEP, LOW);
  motorOff();
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);

  loadSettings();

#if USE_SCALE
  scale.begin(PIN_HX_DT, PIN_HX_SCK);
  scale.set_scale(SCALE_FACTOR);
  scale.tare();
#endif

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(250);
  bool wifiOk = WiFi.status() == WL_CONNECTED;
  if (wifiOk) logEvent("Wi-Fi connected: http://" + WiFi.localIP().toString());
  else logEvent("Wi-Fi not connected, will keep trying");
  setupTime(wifiOk);

  server.on("/", handleRoot);
  server.on("/feed", handleFeed);
  server.on("/jog", handleJog);
  server.on("/save", handleSave);
  server.on("/calibrate", handleCalibrate);
  server.on("/setcal", handleSetCal);
  server.begin();
  beep(1, 100);
}

void loop() {
  server.handleClient();
  checkButton();
  checkWifi();
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 1000) {
    lastCheck = millis();
    checkSchedule();
  }
}
