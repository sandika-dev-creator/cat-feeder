// ============================================================================
//  feeder.h  -  the feeding logic: schedule, portions, jam release, tank-empty check, daily limit, log.
//
//  ONE FEED, STEP BY STEP (see the flow chart in GUIDE.md)
//   1. Checks: daily limit not reached? bowl on the plate? (scheduled meals only:) bowl not still full?
//   2. Weigh the bowl (start weight).
//   3. Repeat "pulses": turn forward 1 turn, back 1/4 turn, short pause, look at the weight.
//        - Enough food in the bowl (portion minus the food still falling)  -> stop.
//        - No scale: stop after the number of turns that "grams per turn" says.
//        - Safety: never more than 2 x the expected turns.
//   4. If the auger gets stuck during a pulse -> RELEASE: turn back half a turn, wait, try again
//      slowly (a stepper is stronger at low speed). Up to 3 times. Still stuck -> JAM alarm, stop.
//   5. Wait for the bowl to settle, weigh again: delivered = end weight - start weight.
//   6. Turned a lot but almost nothing came out -> "TANK EMPTY?" alarm.
//   7. Learn: grams per turn = delivered / turns (slowly averaged), so feeding without the scale stays accurate.
//   8. Add to today's total, write to the log, save.
//
//  The feed runs in its own FreeRTOS task (feedTask), so the web page, screen and button keep
//  working while the motor turns. Other parts ask for a feed with requestFeed().
// ============================================================================
#pragma once
#include <atomic>

enum Alarm : uint8_t { ALARM_NONE, ALARM_JAM, ALARM_EMPTY, ALARM_SENSOR };
const char* alarmText(Alarm a) {
  switch (a) {
    case ALARM_JAM:    return "Auger jammed";
    case ALARM_EMPTY:  return "Tank empty?";
    case ALARM_SENSOR: return "Angle sensor/magnet";
    default:           return "";
  }
}

struct FeedStatus {
  volatile bool  busy = false;
  volatile float targetG = 0, deliveredG = 0;
  volatile Alarm alarm = ALARM_NONE;
  String lastResult = "";      // read and written only while holding textMutex
} feedStatus;
SemaphoreHandle_t textMutex;   // the log and lastResult are used by two tasks: one at a time

enum class FeedSource : uint8_t { Schedule, Web, Manual };
enum class ManualStatus : uint8_t { Running, Complete, Jammed, Interrupted };
std::atomic<ManualStatus> manualStatus{ManualStatus::Complete};
struct FeedRequest { float grams; FeedSource source; };
QueueHandle_t feedQueue;

// ---------- event log (newest first on the web page) ----------
#define LOG_SIZE 24
String logLines[LOG_SIZE];
int logHead = 0;
void logEvent(const String& msg) {
  String line = timeText("%d/%m %H:%M") + "  " + msg;
  xSemaphoreTake(textMutex, portMAX_DELAY);
  logLines[logHead] = line;
  logHead = (logHead + 1) % LOG_SIZE;
  xSemaphoreGive(textMutex);
  Serial.println(line);
}
void setResult(const String& s) {
  xSemaphoreTake(textMutex, portMAX_DELAY);
  feedStatus.lastResult = s;
  xSemaphoreGive(textMutex);
  logEvent(s);
}
String getResult() {
  xSemaphoreTake(textMutex, portMAX_DELAY);
  String s = feedStatus.lastResult;
  xSemaphoreGive(textMutex);
  return s;
}

// ---------- day handling ----------
void newDayIfNeeded() {
  struct tm t;
  if (!localNow(t)) return;
  if (t.tm_yday != day.yday) {
    day.yday = t.tm_yday;
    day.givenG = 0;
    saveDay();
  }
}

bool requestFeed(float grams, FeedSource source) {
  if (grams <= 0 || grams > 200) return false;
  FeedRequest r{grams, source};
  return xQueueSend(feedQueue, &r, 0) == pdTRUE;
}

bool requestManualTurn() {
  manualStatus.store(ManualStatus::Running);
  const FeedRequest request{0, FeedSource::Manual};
  if (xQueueSend(feedQueue, &request, 0) == pdTRUE) return true;
  manualStatus.store(ManualStatus::Interrupted);
  return false;
}

void doManualTurn() {
  newDayIfNeeded();
  sensorCheck();
  float degrees = 0;
  const MoveResult result = augerMove(1.0f, MANUAL_RPM, &degrees);
  const float turns = result == MOVE_OK ? 1.0f : constrain(degrees / 360.0f, 0.0f, 1.0f);
  day.givenG += turns * cfg.gramsPerTurn;
  saveDay();

  if (result == MOVE_STALL) {
    feedStatus.alarm = ALARM_JAM;
    setResult("Manual: auger jammed");
    manualStatus.store(ManualStatus::Jammed);
  } else if (result != MOVE_OK) {
    setResult("Manual: turn interrupted");
    manualStatus.store(ManualStatus::Interrupted);
  } else {
    setResult("Manual: one forward turn");
    manualStatus.store(ManualStatus::Complete);
  }
}

// ---------- release a stuck auger ----------
// Turn back half a turn, wait, then try one forward turn slowly. Up to JAM_RETRIES times.
bool releaseJam() {
  for (int k = 1; k <= JAM_RETRIES && !abortMove; k++) {
    logEvent("Stuck: release try " + String(k));
    augerMove(-JAM_BACKOFF_TURN, RETRY_RPM);      // stall while going back is ignored: we only want room
    vTaskDelay(pdMS_TO_TICKS(400));
    if (augerMove(cfg.fwdTurn, RETRY_RPM) == MOVE_OK) return true;
  }
  return false;
}

// ---------- one feed ----------
void doFeed(const FeedRequest& r) {
  newDayIfNeeded();
  const String who = r.source == FeedSource::Schedule ? "Meal" : "Web";

  // 1. checks
  if (clockValid() && day.givenG + r.grams > cfg.dailyMaxG + 0.5f) {
    setResult(who + ": skipped, daily limit " + String(cfg.dailyMaxG, 0) + " g"); return;
  }
  bool useScale = scaleUsable();
  if (useScale && scale.bowlG < BOWL_MISSING_G) {
    setResult(who + ": skipped, bowl not on the plate"); return;
  }
  if (useScale && r.source == FeedSource::Schedule && scale.bowlG >= cfg.maxInBowlG) {
    setResult(who + ": skipped, bowl still has " + String(scale.bowlG, 0) + " g"); return;
  }
  sensorCheck();
  if (!sensor.present || !sensor.magnetOk) logEvent("Warning: angle sensor not ready, feeding without jam check");

  feedStatus.targetG = r.grams;
  feedStatus.deliveredG = 0;

  // 2. start weight (and what the cat ate since the last feed)
  float w0 = useScale ? scaleSettled(2000) : 0;
  if (useScale && r.source == FeedSource::Schedule && !isnan(day.afterFeedG) && day.afterFeedG - w0 > 1)
    logEvent("Since the last feed the cat ate " + String(day.afterFeedG - w0, 0) + " g");

  // 3. pulses
  float expectedTurns = r.grams / cfg.gramsPerTurn;
  float maxTurns = useScale ? expectedTurns * MAX_TURN_FACTOR + 1 : expectedTurns;
  float turnsDone = 0;
  bool jammed = false;
  while (turnsDone < maxTurns && !abortMove) {
    if (useScale) {
      feedStatus.deliveredG = scale.fastG - w0;
      if (feedStatus.deliveredG >= r.grams - cfg.inFlightG) break;
    }
    float fwd = useScale ? cfg.fwdTurn : min(cfg.fwdTurn, maxTurns - turnsDone + cfg.backTurn);
    float deg = 0;
    MoveResult m = augerMove(fwd, cfg.rpm, &deg);
    if (m == MOVE_ABORT) break;
    if (m == MOVE_STALL) {
      turnsDone += max(0.0f, deg / 360.0f);
      if (!releaseJam()) { jammed = !abortMove; break; }   // 4. release failed
      turnsDone += cfg.fwdTurn;
    } else {
      turnsDone += fwd;
    }
    augerMove(-cfg.backTurn, cfg.rpm);              // the little step back loosens kibble
    turnsDone -= cfg.backTurn;
    vTaskDelay(pdMS_TO_TICKS(PAUSE_BETWEEN_MS));
  }

  // 5. final weight
  float delivered;
  if (useScale) {
    vTaskDelay(pdMS_TO_TICKS(SETTLE_MS));
    delivered = scaleSettled(3000) - w0;
  } else {
    delivered = max(0.0f, turnsDone) * cfg.gramsPerTurn;   // an estimate only
  }
  if (delivered < 0) delivered = 0;
  feedStatus.deliveredG = delivered;

  // 6. alarms
  String result;
  if (jammed) {
    feedStatus.alarm = ALARM_JAM;
    result = who + ": JAMMED after " + String(delivered, 0) + " g";
  } else if (useScale && !abortMove && turnsDone >= expectedTurns * 1.5f && delivered < r.grams * EMPTY_FRACTION) {
    feedStatus.alarm = ALARM_EMPTY;
    result = who + ": only " + String(delivered, 0) + " g came out - tank empty?";
  } else {
    result = who + ": " + String(delivered, 0) + " g" + (useScale ? "" : " (by turns)") + (abortMove ? " - stopped" : "");
    if (feedStatus.alarm == ALARM_EMPTY && delivered > r.grams * 0.7f) feedStatus.alarm = ALARM_NONE;   // food again: clear
  }

  // 7. learn grams per turn from a good, weighed feed
  if (useScale && !jammed && turnsDone > 0.7f && delivered > 3) {
    float measured = delivered / turnsDone;
    if (measured > 0.5f && measured < 40) cfg.gramsPerTurn = cfg.gramsPerTurn * (1 - LEARN_RATE) + measured * LEARN_RATE;
    saveSettings();
  }

  // 8. totals
  day.givenG += delivered;
  if (useScale) day.afterFeedG = w0 + delivered;
  saveDay();
  setResult(result);
}

void feedTask(void*) {
  FeedRequest r;
  for (;;) {
    if (xQueueReceive(feedQueue, &r, portMAX_DELAY) != pdTRUE) continue;
    xSemaphoreTake(motorMutex, portMAX_DELAY);
    abortMove = false;
    feedStatus.busy = true;
    if (r.source == FeedSource::Manual) doManualTurn();
    else doFeed(r);
    feedStatus.busy = false;
    abortMove = false;
    xSemaphoreGive(motorMutex);
  }
}

// ---------- schedule: called once a second from loop() ----------
void checkSchedule() {
  struct tm t;
  if (!localNow(t)) return;                         // no clock yet: no scheduled meals
  newDayIfNeeded();
  int key = t.tm_yday * 1440 + t.tm_hour * 60 + t.tm_min;
  if (key == day.lastMealKey) return;
  for (int i = 0; i < MAX_MEALS; i++) {
    const Meal& m = cfg.meals[i];
    if (m.on && m.hour == t.tm_hour && m.minute == t.tm_min) {
      day.lastMealKey = key;                         // saved at once: a reboot in this minute cannot feed twice
      saveDay();
      requestFeed(m.grams, FeedSource::Schedule);
      return;
    }
  }
}

// Next enabled meal from now (for the screen and the web page). Returns -1 if none.
int nextMeal(int& inMinutes) {
  struct tm t;
  if (!localNow(t)) return -1;
  int now = t.tm_hour * 60 + t.tm_min, best = -1, bestD = 99999;
  for (int i = 0; i < MAX_MEALS; i++) {
    if (!cfg.meals[i].on) continue;
    int d = cfg.meals[i].hour * 60 + cfg.meals[i].minute - now;
    if (d <= 0) d += 1440;
    if (d < bestD) { bestD = d; best = i; }
  }
  inMinutes = bestD;
  return best;
}
