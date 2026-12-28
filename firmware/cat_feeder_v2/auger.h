// ============================================================================
//  auger.h  -  the motor (A4988 + NEMA 17) and the angle sensor (AS5600).
//
//  THE IDEA (plain words)
//  The motor is told: "turn 800 steps" (= 1 auger turn). A stepper motor cannot tell if it really
//  turned: when kibble jams the auger, the motor just slips ("skips steps") and buzzes.
//  The AS5600 sensor looks at a magnet on the end of the auger and reports the REAL angle.
//  While the motor turns, we compare every 10 ms:
//        how far the motor was told to go   vs.   how far the auger really went
//  If the auger falls behind by more than STALL_LAG_DEG (40 degrees), it is stuck.
//  Then the "release" routine (in feeder.h) turns backwards a little and tries again, slower.
//
//  The feed worker sends STEP pulses directly and yields between pulses.
// ============================================================================
#pragma once
#include <Wire.h>

SemaphoreHandle_t i2cMutex;    // AS5600, OLED and DS3231 share the bus
SemaphoreHandle_t motorMutex;  // serialize feeds and web jogs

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
  int raw = as5600Read16(0x0C);
  sensor.magnetOk = sensor.present && (st & 0x20) && !(st & 0x18) && raw >= 0;            // RAW ANGLE, 0..4095 for 0..360 degrees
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
  pinMode(PIN_DIR, OUTPUT);
  digitalWrite(PIN_DIR, DIR_FORWARD_HIGH ? HIGH : LOW);
}

enum MoveResult { MOVE_OK, MOVE_STALL, MOVE_ABORT };
volatile bool abortMove = false;
volatile bool jogBusy = false;

// A move owns motorMutex. Each pulse counts toward the requested turn even
// when the AS5600 is absent. With feedback available, stop if the shaft lags.
MoveResult augerMove(float turns, float rpm, float* progressDeg = nullptr) {
  const long steps = lroundf(turns * STEPS_PER_REV);
  const long count = labs(steps);
  if (progressDeg) *progressDeg = 0;
  if (abortMove) return MOVE_ABORT;
  if (count == 0) return MOVE_OK;

  const bool forward = steps > 0;
  const bool watch = sensor.present && sensor.magnetOk && sensorUpdate();
  const float startAngle = sensor.totalDeg;
  const float maxRate = rpm * STEPS_PER_REV / 60.0f;
  MoveResult result = MOVE_OK;
  long sent = 0;

  digitalWrite(PIN_DIR, forward == DIR_FORWARD_HIGH ? HIGH : LOW);
  digitalWrite(PIN_EN, LOW);
  vTaskDelay(pdMS_TO_TICKS(2));
  uint32_t lastSample = millis();

  while (sent < count && !abortMove) {
    const long rampSteps = min(sent + 1, count - sent);
    const float rate = min(maxRate, sqrtf(2.0f * ACCEL_STEPS_S2 * rampSteps));
    const uint32_t periodUs = lroundf(1000000.0f / rate);
    const uint32_t startUs = micros();

    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(5);
    digitalWrite(PIN_STEP, LOW);
    ++sent;

    if (watch && millis() - lastSample >= SENSOR_SAMPLE_MS) {
      lastSample = millis();
      if (!sensorUpdate()) {
        result = MOVE_ABORT;
        break;
      }

      const float expected = sent * (360.0f / STEPS_PER_REV);
      const float actual = sensor.totalDeg - startAngle;
      if (!cfg.sensorSign && expected >= 90.0f && fabsf(actual) >= 45.0f) {
        cfg.sensorSign = (actual > 0) == forward ? 1 : -1;
      }
      const float travel = cfg.sensorSign
        ? cfg.sensorSign * actual * (forward ? 1.0f : -1.0f) : fabsf(actual);
      if (expected >= STALL_MIN_MOVE_DEG && expected - travel > STALL_LAG_DEG) {
        result = MOVE_STALL;
        break;
      }
    }

    // Yield while there is time left for another FreeRTOS tick.
    while (!abortMove) {
      const uint32_t elapsed = micros() - startUs;
      if (elapsed >= periodUs) break;
      const uint32_t left = periodUs - elapsed;
      if (left > 1500) vTaskDelay(1);
      else {
        delayMicroseconds(left);
        break;
      }
    }
  }

  digitalWrite(PIN_EN, HIGH);
  if (abortMove && result == MOVE_OK) result = MOVE_ABORT;
  if (progressDeg) {
    *progressDeg = watch && cfg.sensorSign
      ? cfg.sensorSign * (sensor.totalDeg - startAngle)
      : sent * (forward ? 360.0f : -360.0f) / STEPS_PER_REV;
  }
  return result;
}
