// Cat feeder v2 for the ESP32, A4988, AS5600, DS3231 and SH1106 OLED.
// Tap to move, hold for half a second to select.
#include "config.h"
#include "settings.h"
#include "auger.h"
#include "clock_ds3231.h"
#include "scale.h"
#include "feeder.h"
constexpr char OLED_TIME_FORMAT[] = "%H:%M:%S";
#include "display.h"
#include "net.h"
#include "power.h"

FeederMode mode = FeederMode::Home;
uint8_t selection = 0;
bool buttonDown = false;
uint32_t manualDoneAt = 0, menuAt = 0, splashAt = 0;
bool showingManualResult = false, splash = false;

void chooseMenuOption() {
  if (motorOccupied()) return;
  if (selection == (mode == FeederMode::OfflineMenu ? 3 : 2)) {
    // Navigation alone never starts a turn or changes connectivity.
    mode = mode == FeederMode::OfflineMenu ? FeederMode::Menu : FeederMode::Home;
    selection = 0;
  } else if (mode == FeederMode::Menu) {
    const bool online = selection == 1;
    if (!selectNetwork(online)) return;
    mode = online ? FeederMode::Home : FeederMode::OfflineMenu;
    selection = 0;
  } else if (selection == 0) {
    if (!storageReady || (!scheduleEnabled && !storeFlag("schedule", scheduleEnabled, true))) return;
    logEvent("Offline automatic feeding selected");
    mode = FeederMode::Home;
  } else if (selection == 1) {
    if (!requestManualTurn()) return;
    mode = FeederMode::Manual;
    showingManualResult = false;
  } else if (openDashboard()) {
    mode = FeederMode::Local;
  }
  menuAt = millis();
  screenWake();
}

void buttonLoop() {
  static bool rawDown = digitalRead(PIN_BUTTON) == LOW;
  static bool stableDown = rawDown;
  static bool pressed = false;
  static uint32_t rawChangedAt = 0;
  static uint32_t downAt = 0;

  const uint32_t now = millis();
  const bool down = digitalRead(PIN_BUTTON) == LOW;
  if (down != rawDown) {
    rawDown = down;
    rawChangedAt = now;
  }

  buttonDown = stableDown;
  if (pressed && stableDown && rawDown && (mode == FeederMode::Menu || mode == FeederMode::OfflineMenu) &&
      now - downAt >= BUTTON_HOLD_MS) {
    pressed = false;  // Consume the hold, including its eventual release.
    chooseMenuOption();
    return;
  }
  if (rawDown == stableDown || now - rawChangedAt < BUTTON_DEBOUNCE_MS) return;
  stableDown = rawDown;
  buttonDown = stableDown;
  if (stableDown) {
    pressed = mode != FeederMode::Manual && !(mode == FeederMode::Local && oledOk && !screenOn);
    downAt = rawChangedAt;
    menuAt = now;
    screenWake();
    return;
  }
  if (!pressed) return;
  pressed = false;
  if ((mode == FeederMode::Menu || mode == FeederMode::OfflineMenu)) {
    if (rawChangedAt - downAt >= BUTTON_HOLD_MS) chooseMenuOption();
    else selection = (selection + 1) % (mode == FeederMode::OfflineMenu ? 4 : 3);
    return;
  }

  if (mode == FeederMode::Local) {
    joinSavedNetwork();
    mode = FeederMode::Home;
    return;
  }
  if (mode == FeederMode::Home && !motorOccupied()) {
    selection = 0;
    mode = FeederMode::Menu;
  }
}

void setup() {
  pinMode(PIN_EN, OUTPUT);   digitalWrite(PIN_EN, HIGH);
  pinMode(PIN_STEP, OUTPUT); digitalWrite(PIN_STEP, LOW);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.begin(115200);

  i2cMutex = xSemaphoreCreateMutex();
  textMutex = xSemaphoreCreateMutex();
  motorMutex = xSemaphoreCreateMutex();
  feedQueue = xQueueCreate(4, sizeof(FeedRequest));

  setenv("TZ", TIMEZONE, 1);
  tzset();
  defaultSettings();
  loadSettings();
  cfg.sensorSign = 0;  // Relearn with this build’s forward polarity.
  loadDay();
  restoreDiary();

  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  displayInit();
  kittenSplash(false);
  splashAt = millis();
  splash = oledOk;
  motorInit();
  sensorCheck();
  scaleInit();
  rtcInit();

  const bool clockOk = clockFromRtc();
  recoverInterruptedFeed();
  logEvent(String("Start, firmware " FW_VERSION) + (clockOk ? ", clock ok" : ", clock not set"));
  if (!sensor.present) logEvent("AS5600 not found");
  else if (!sensor.magnetOk) logEvent("AS5600 magnet not detected or wrong distance");
  if (!scale.present) logEvent("Feeding by turns (no scale)");
  if (!oledOk) Serial.println("SH1106 OLED not found");

  xTaskCreatePinnedToCore(feedTask, "feed", 8192, nullptr, 2, nullptr, 1);
  joinSavedNetwork();
  startRelay();
  if (!clockOk) logEvent("Schedule paused until the clock is set");
}

void loop() {
  static uint32_t lastSecond = 0, lastScreen = 0, lastRtcSync = 0;
  const uint32_t now = millis();
  static bool blinking = false;
  const bool blink = now - splashAt >= 720 && now - splashAt < 940;
  if (splash && blinking != blink) { blinking = blink; kittenSplash(blink); }
  if (splash && now - splashAt >= 1800) { splash = false; screenWake(); }
  if (!splash) buttonLoop();
  scaleUpdate();
  if (!clockValid() && now - lastRtcSync >= 30000UL) {
    lastRtcSync = now;
    if (!rtcPresent) rtcInit();
    if (clockFromRtc()) logEvent("Clock recovered");
  }
  // The policy runs independently of the OLED, temporary Wi-Fi and manual turns.
  if (now - lastSecond >= 1000 || !lastSecond) {
    lastSecond = now;
    checkSchedule();
  }
  wifiLoop();
  relayLoop();
  if (mode == FeederMode::Local && wifiState != WIFI_AP_ON) mode = FeederMode::Home;
  if ((mode == FeederMode::Menu || mode == FeederMode::OfflineMenu) && !buttonDown && millis() - menuAt >= 30000UL)
    mode = FeederMode::Home;
  if (mode == FeederMode::Manual && manualStatus.load() != ManualStatus::Running) {
    if (!showingManualResult) { manualDoneAt = now; showingManualResult = true; }
    if (now - manualDoneAt >= 2200) mode = FeederMode::Home;
  }
  static bool shownDown = false;
  static uint8_t shownSelection = 255;
  static FeederMode shownMode = FeederMode::Home;
  const bool refresh = now - lastScreen >= 250 || buttonDown != shownDown ||
                       selection != shownSelection || mode != shownMode;
  if (!splash) {
    if (refresh) {
      lastScreen = now;
      shownDown = buttonDown;
      shownSelection = selection;
      shownMode = mode;
    }
    displayUpdate(mode, selection, buttonDown, refresh);
  }
  if (now - lastRtcSync >= 6UL * 3600 * 1000 && !motorOccupied() && !ntpDone) {
    lastRtcSync = now;
    if (!clockFromRtc()) logEvent("RTC unavailable, using ESP32 clock");
  }
  if (splash || mode != FeederMode::Home || buttonDown || !idleSleep()) delay(5);
}
