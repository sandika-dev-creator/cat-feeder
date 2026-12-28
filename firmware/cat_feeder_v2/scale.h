// ============================================================================
//  scale.h  -  the load cell under the bowl (HX711 amplifier).
//
//  THE IDEA
//  The HX711 gives a raw number ("counts") about 10 times a second. Two numbers turn counts into grams:
//      grams = (counts - scaleOffset) / scaleFactor
//   - scaleOffset = counts with the EMPTY bowl on the plate     -> set by "Tare" (button on the web page)
//   - scaleFactor = counts per gram                               -> set once by "Calibrate" with a known weight
//  The weight is read here, in the main loop, all the time, and smoothed (a running average),
//  so the feeding code just looks at `bowlG`. While the motor runs, the vibration makes the
//  number jump, so the feeding code waits for a short calm moment before it trusts it.
// ============================================================================
#pragma once
struct Scale {
  bool   present = false;    // HX711 answers
  long   raw = 0;            // last raw reading
  float  bowlG = 0;          // smoothed weight in grams (0 = empty bowl after tare)
  float  fastG = 0;          // lightly smoothed (reacts quicker)
  uint32_t lastReadMs = 0;
} scale;

#if LOAD_CELL_CONNECTED
#include <HX711.h>
HX711 hx;

void scaleInit() {
  hx.begin(PIN_HX_DT, PIN_HX_SCK);
  pinMode(PIN_HX_DT, INPUT_PULLUP);
  uint32_t t0 = millis();
  while (!hx.is_ready() && millis() - t0 < 1000) delay(10);
  scale.present = hx.is_ready();
}

// Call from loop(): reads a new value when the HX711 has one (never waits).
void scaleUpdate() {
  if (!hx.is_ready()) {
    if (millis() - scale.lastReadMs > 2000) scale.present = false;   // no answer for 2 s: unplugged?
    return;
  }
  scale.raw = hx.read();
  scale.lastReadMs = millis();
  scale.present = true;
  float g = (scale.raw - cfg.scaleOffset) / cfg.scaleFactor;
  scale.fastG = scale.fastG * 0.5f + g * 0.5f;
  scale.bowlG = scale.bowlG * 0.8f + g * 0.2f;
  if (fabsf(g - scale.bowlG) > 20) scale.bowlG = g;                 // big jump (bowl put down): follow at once
}

bool scaleUsable() { return cfg.useScale && scale.present; }

// Averages `n` fresh readings (blocking, about n/10 s). Used for tare and calibration.
long scaleAverageRaw(int n) {
  long long sum = 0; int got = 0;
  uint32_t t0 = millis();
  while (got < n && millis() - t0 < (uint32_t)n * 200 + 500) {
    if (hx.is_ready()) { sum += hx.read(); got++; }
    else vTaskDelay(pdMS_TO_TICKS(5));
  }
  return got ? (long)(sum / got) : 0;
}

// Empty bowl on the plate -> this becomes 0 g.
bool scaleTare() {
  if (!scale.present) return false;
  cfg.scaleOffset = scaleAverageRaw(15);
  scale.bowlG = scale.fastG = 0;
  saveSettings();
  return true;
}

// Put a known weight (e.g. 100 g) in the empty, tared bowl and give its weight here.
bool scaleCalibrate(float knownG) {
  if (!scale.present || knownG < 5) return false;
  long r = scaleAverageRaw(15);
  float f = (r - cfg.scaleOffset) / knownG;
  if (fabsf(f) < 1) return false;            // nothing changed: weight not on the plate, or wires loose
  cfg.scaleFactor = f;
  scale.bowlG = scale.fastG = knownG;
  saveSettings();
  return true;
}

// Waits until the weight is calm (two readings 300 ms apart within 0.5 g), at most `maxMs`.
float scaleSettled(uint32_t maxMs) {
  uint32_t t0 = millis();
  float last = scale.fastG;
  while (millis() - t0 < maxMs) {
    vTaskDelay(pdMS_TO_TICKS(300));
    if (fabsf(scale.fastG - last) < 0.5f) break;
    last = scale.fastG;
  }
  return scale.fastG;
}

#else
void scaleInit() {}
void scaleUpdate() {}
bool scaleUsable() { return false; }
bool scaleTare() { return false; }
bool scaleCalibrate(float) { return false; }
float scaleSettled(uint32_t) { return 0.0f; }
#endif
