// ============================================================================
//  auger.h  -  the motor (TMC2209 + NEMA 17) and the angle sensor (AS5600).
//
//  THE IDEA (plain words)
//  The motor is told: "turn 1600 steps" (= 1 auger turn). A stepper motor cannot tell if it really
//  turned: when kibble jams the auger, the motor just slips ("skips steps") and buzzes.
//  The AS5600 sensor looks at a magnet on the end of the auger and reports the REAL angle.
//  While the motor turns, we compare every 10 ms:
//        how far the motor was told to go   vs.   how far the auger really went
//  If the auger falls behind by more than STALL_LAG_DEG (40 degrees), it is stuck.
//  Then the "release" routine (in feeder.h) turns backwards a little and tries again, slower.
//
//  The motor itself is driven by the FastAccelStepper library: it makes the step pulses in the
//  background with hardware timers, with smooth speed-up and slow-down, so the rest of the program
//  (web page, screen, button) keeps running while the motor turns.
// ============================================================================
#pragma once
#include <Wire.h>
#include <FastAccelStepper.h>

FastAccelStepperEngine engine;
FastAccelStepper* stepper = nullptr;
SemaphoreHandle_t i2cMutex;          // the AS5600, the OLED and the DS3231 clock share the I2C wires: one at a time

// ---------- AS5600 ----------
struct Sensor {
  bool  present = false;             // answers on I2C
  bool  magnetOk = false;            // magnet detected, not too weak or too strong
  int   lastRaw = 0;
  float totalDeg = 0;                // unwrapped angle: keeps counting past 360
} sensor;

static bool i2cLock(uint32_t ms = 50) { return xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(ms)) == pdTRUE; }
static void i2cUnlock() { xSemaphoreGive(i2cMutex); }

static int as5600Read16(uint8_t reg) {     // returns -1 on error
  if (!i2cLock()) return -1;
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(reg);
  int v = -1;
  if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)AS5600_ADDR, (uint8_t)2) == 2) {
    v = (Wire.read() << 8) | Wire.read();
  }
  i2cUnlock();
  return v;
}

static int as5600Status() {                // register 0x0B: bit 5 magnet detected, bit 4 too weak, bit 3 too strong
  if (!i2cLock()) return -1;
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(0x0B);
  int v = -1;
  if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)AS5600_ADDR, (uint8_t)1) == 1) v = Wire.read();
  i2cUnlock();
  return v;
}

// Checks the sensor (at start-up and before each feed).
void sensorCheck() {
  int st = as5600Status();
  sensor.present = st >= 0;
  sensor.magnetOk = sensor.present && (st & 0x20) && !(st & 0x18);
  int raw = as5600Read16(0x0C);            // RAW ANGLE, 0..4095 for 0..360 degrees
  if (raw >= 0) sensor.lastRaw = raw & 0x0FFF;
}

// Reads the angle and adds the change to totalDeg. Must be called often (every 10 ms while turning):
// between two reads the auger must turn less than half a turn, or the direction gets mixed up.
bool sensorUpdate() {
  int raw = as5600Read16(0x0C);
  if (raw < 0) return false;
  raw &= 0x0FFF;
  int d = raw - sensor.lastRaw;
  if (d > 2048) d -= 4096;                 // went past 0 / 360 backwards
  if (d < -2048) d += 4096;                // went past 360 / 0 forwards
  sensor.totalDeg += d * 360.0f / 4096.0f;
  sensor.lastRaw = raw;
  return true;
}

float sensorAngle360() { return sensor.lastRaw * 360.0f / 4096.0f; }

// ---------- motor ----------
void motorInit() {
  engine.init();
  stepper = engine.stepperConnectToPin(PIN_STEP);
  if (!stepper) { Serial.println("ERROR: stepper pin not usable"); return; }
  stepper->setDirectionPin(PIN_DIR, DIR_FORWARD_HIGH);
  stepper->setEnablePin(PIN_EN, true);     // true = the driver is ON when EN is LOW (TMC2209)
  stepper->setAutoEnable(true);            // power the motor only while it moves: quiet and cool
  stepper->setDelayToEnable(2000);         // us: driver wakes up before the first step
  stepper->setDelayToDisable(200);         // ms: holds briefly after a move, then switches off
  stepper->setAcceleration(ACCEL_STEPS_S2);
}

uint32_t rpmToHz(float rpm) { return (uint32_t)(rpm * STEPS_PER_REV / 60.0f); }

enum MoveResult { MOVE_OK, MOVE_STALL, MOVE_ABORT };
volatile bool abortMove = false;           // set by the web page ("stop") to stop the motor at once
volatile bool jogBusy = false;             // a test turn from the web page is running

// Turns the auger `turns` (negative = backwards) at `rpm`, watching the sensor.
// Returns MOVE_STALL as soon as the auger falls behind the motor by more than STALL_LAG_DEG.
// `progressDeg` (optional) receives how far the auger really turned, in degrees.
MoveResult augerMove(float turns, float rpm, float* progressDeg = nullptr) {
  if (!stepper) return MOVE_ABORT;
  long steps = lroundf(turns * STEPS_PER_REV);
  if (steps == 0) return MOVE_OK;
  float dir = steps > 0 ? 1.0f : -1.0f;

  bool watch = sensor.present && sensor.magnetOk;
  if (watch) sensorUpdate();
  float act0 = sensor.totalDeg;
  int32_t pos0 = stepper->getCurrentPosition();

  stepper->setSpeedInHz(rpmToHz(rpm));
  stepper->move(steps);

  MoveResult result = MOVE_OK;
  bool signLearned = cfg.sensorSign != 0;
  while (stepper->isRunning()) {
    vTaskDelay(pdMS_TO_TICKS(SENSOR_SAMPLE_MS));
    if (abortMove) { stepper->forceStop(); result = MOVE_ABORT; break; }
    if (!watch) continue;
    if (!sensorUpdate()) continue;                        // one bad read: just try again next time

    float cmdDeg = (stepper->getCurrentPosition() - pos0) * 360.0f / STEPS_PER_REV;   // where the motor is
    float actDeg = sensor.totalDeg - act0;                                             // where the auger is
    if (fabsf(cmdDeg) < STALL_MIN_MOVE_DEG) continue;

    if (!signLearned) {
      // The very first time: find out whether the sensor counts up or down when the auger feeds.
      if (fabsf(cmdDeg) >= 90.0f) {
        if (fabsf(actDeg) >= 45.0f) {
          cfg.sensorSign = (actDeg * cmdDeg > 0) ? 1 : -1;
          signLearned = true;
          saveSettings();
          Serial.printf("Sensor direction learned: %d\n", cfg.sensorSign);
        } else {                                         // motor turned 90 degrees, auger not even 45: stuck
          stepper->forceStop(); result = MOVE_STALL; break;
        }
      }
      continue;
    }

    float lag = (cmdDeg - cfg.sensorSign * actDeg) * dir;   // > 0: the auger is behind the motor
    if (lag > STALL_LAG_DEG) {
      stepper->forceStop();
      result = MOVE_STALL;
      Serial.printf("STALL: motor %.0f deg, auger %.0f deg\n", cmdDeg, cfg.sensorSign * actDeg);
      break;
    }
  }
  while (stepper->isRunning()) vTaskDelay(1);              // after forceStop(): wait until it has really stopped
  // forceStop() leaves the motor's step counter where it stopped; keep it as is.
  if (progressDeg) *progressDeg = watch && signLearned ? cfg.sensorSign * (sensor.totalDeg - act0)
                                                       : (stepper->getCurrentPosition() - pos0) * 360.0f / STEPS_PER_REV;
  return result;
}
