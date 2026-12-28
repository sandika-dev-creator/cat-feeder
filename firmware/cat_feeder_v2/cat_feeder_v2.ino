// Cat feeder v2 for the ESP32, A4988, AS5600, DS3231 and SH1106 OLED.
// Tap to move, hold for one second to select.
#include "config.h"
#include "settings.h"
#include "auger.h"
#include "clock_ds3231.h"
#include "scale.h"
#include "feeder.h"
constexpr char OLED_TIME_FORMAT[] = "%H:%M:%S";
#include "display.h"
#include "net.h"

FeederMode mode = FeederMode::Menu;
bool wifiSelected = false;
bool buttonDown = false;
String rtcMenuText = "Checking clock";
uint32_t manualDoneAt = 0;
bool showingManualResult = false;

void chooseMenuOption() {
  if (wifiSelected) {
    mode = FeederMode::Automatic;
    wifiOn();
  } else {
    mode = FeederMode::Manual;
    showingManualResult = false;
    requestManualTurn();
  }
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
  if (pressed && stableDown && rawDown && mode == FeederMode::Menu &&
      now - downAt >= BUTTON_HOLD_MS) {
    pressed = false;  // Consume the hold, including its eventual release.
    chooseMenuOption();
    return;
  }
  if (rawDown == stableDown || now - rawChangedAt < BUTTON_DEBOUNCE_MS) return;
  stableDown = rawDown;
  buttonDown = stableDown;
  if (stableDown) {
    pressed = mode != FeederMode::Manual;
    downAt = rawChangedAt;
    screenWake();
    return;
  }
  if (!pressed) return;
  pressed = false;
  if (mode == FeederMode::Menu) {
    if (rawChangedAt - downAt >= BUTTON_HOLD_MS) chooseMenuOption();
    else wifiSelected = !wifiSelected;
    return;
  }

  if (mode == FeederMode::Automatic) {
    if (feedStatus.busy || jogBusy || uxQueueMessagesWaiting(feedQueue)) return;
    wifiOff();
    mode = FeederMode::Menu;
    return;
  }
}

// Read the hardware clock itself so menu seconds test the DS3231.
void updateRtcMenu() {
  if (!rtcPresent) rtcInit();
  if (!rtcPresent) {
    rtcMenuText = "RTC not found";
    return;
  }

  struct tm reading;
  if (!rtcRead(reading)) {
    rtcMenuText = "Set clock via Wi-Fi";
    return;
  }

  if (!clockValid()) setClockLocal(reading);
  char text[16];
  strftime(text, sizeof(text), OLED_TIME_FORMAT, &reading);
  rtcMenuText = text;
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
  loadSettings();
  cfg.sensorSign = 0;  // Relearn with this build’s forward polarity.
  loadDay();

  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  displayInit();
  motorInit();
  sensorCheck();
  scaleInit();
  rtcInit();

  const bool clockOk = clockFromRtc();
  logEvent(String("Start, firmware " FW_VERSION) + (clockOk ? ", clock ok" : ", clock not set"));
  if (!sensor.present) logEvent("AS5600 not found");
  else if (!sensor.magnetOk) logEvent("AS5600 magnet not detected or wrong distance");
  if (!scale.present) logEvent("Feeding by turns (no scale)");
  if (!oledOk) Serial.println("SH1106 OLED not found");

  xTaskCreatePinnedToCore(feedTask, "feed", 8192, nullptr, 2, nullptr, 1);
  updateRtcMenu();
  displayUpdate(mode, wifiSelected, buttonDown, rtcMenuText, true);
}

void loop() {
  buttonLoop();
  scaleUpdate();

  static uint32_t lastSecond = 0, lastScreen = 0, lastRtcSync = 0, lastRtcDisplay = 0;
  const uint32_t now = millis();
  wifiLoop();

  if (mode == FeederMode::Menu && now - lastRtcDisplay >= 1000) {
    lastRtcDisplay = now;
    updateRtcMenu();
  }

  if (mode == FeederMode::Automatic) {
    if (now - lastSecond >= 1000) {
      lastSecond = now;
      checkSchedule();
    }
  } else if (mode == FeederMode::Manual && manualStatus.load() != ManualStatus::Running) {
    if (!showingManualResult) {
      manualDoneAt = now;
      showingManualResult = true;
    }
    if (now - manualDoneAt >= 2200) mode = FeederMode::Menu;
  }

  static bool shownDown = false, shownSelection = false;
  static FeederMode shownMode = FeederMode::Menu;
  const bool refreshScreen = now - lastScreen >= 250 || buttonDown != shownDown ||
                             wifiSelected != shownSelection ||
                             mode != shownMode;
  if (refreshScreen) {
    lastScreen = now;
    shownDown = buttonDown;
    shownSelection = wifiSelected;
    shownMode = mode;
  }
  displayUpdate(mode, wifiSelected, buttonDown, rtcMenuText, refreshScreen);
  if (now - lastRtcSync >= 6UL * 3600 * 1000 && !feedStatus.busy && !ntpDone) {
    lastRtcSync = now;
    clockFromRtc();
  }
  delay(5);
}
