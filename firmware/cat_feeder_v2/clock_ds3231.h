// ============================================================================
//  clock_ds3231.h  -  keeps the time without Wi-Fi.
//
//  How time works in this feeder:
//   - The DS3231 module (with its coin battery) keeps LOCAL time (Sri Lanka time) even when the power is off.
//   - At start-up the ESP32 reads it and sets its own clock from it.
//   - Whenever Wi-Fi is on and the internet is reachable, the time comes from the internet (NTP)
//     and is written back into the DS3231, so it never drifts much.
//   - On the feeder's own hotspot (no internet) the web page sends your phone's time instead.
//  The DS3231 sits on the same two I2C wires as the AS5600 and the OLED (address 0x68),
//  so it uses the same "one at a time" lock. No library is needed: it is a few register reads.
//  Its 32K and SQW pins are not used.
// ============================================================================
#pragma once
#include <time.h>
#include <sys/time.h>

#define DS3231_ADDR 0x68

static uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

bool rtcPresent = false;
bool rtcSyncFailed = false;
bool rtcStopped = false;
constexpr int RTC_ALERT_SECONDS = 300;

void rtcInit() {
  if (!i2cLock(500)) return;
  Wire.beginTransmission(DS3231_ADDR);
  rtcPresent = (Wire.endTransmission() == 0);
  i2cUnlock();
}

// Reads the DS3231. Returns false if the module is missing or its time is not valid
// (never set, or the coin battery ran out: the DS3231 then sets its "oscillator stopped" flag).
bool rtcRead(struct tm& t) {
  if (!rtcPresent || !i2cLock(200)) return false;
  uint8_t b[7], status = 0x80;
  bool ok = false;
  Wire.beginTransmission(DS3231_ADDR);
  Wire.write(0x00);                                  // start at the seconds register
  if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)DS3231_ADDR, (uint8_t)7) == 7) {
    for (int i = 0; i < 7; i++) b[i] = Wire.read();
    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(0x0F);                                // status register
    if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)DS3231_ADDR, (uint8_t)1) == 1) { status = Wire.read(); ok = true; }
  }
  i2cUnlock();
  rtcStopped = ok && (status & 0x80);
  if (!ok || rtcStopped) return false;          // bit 7 = oscillator stopped: time not valid
  t = {};
  t.tm_sec  = bcd2dec(b[0] & 0x7F);
  t.tm_min  = bcd2dec(b[1] & 0x7F);
  t.tm_hour = bcd2dec(b[2] & 0x3F);                  // 24-hour mode (we always write it that way)
  t.tm_mday = bcd2dec(b[4] & 0x3F);
  t.tm_mon  = bcd2dec(b[5] & 0x1F) - 1;
  t.tm_year = bcd2dec(b[6]) + 100;                   // years since 1900 (00..99 = 2000..2099)
  t.tm_isdst = 0;
  bool sane = t.tm_year >= 124 && t.tm_mon >= 0 && t.tm_mon < 12 && t.tm_mday >= 1 && t.tm_mday <= 31 &&
              t.tm_hour < 24 && t.tm_min < 60 && t.tm_sec < 60;
  if (!sane || (b[2] & 0x40)) return false;
  struct tm check = t;
  return mktime(&check) != (time_t)-1 && check.tm_mday == t.tm_mday &&
         check.tm_mon == t.tm_mon && check.tm_year == t.tm_year;
}

bool rtcWrite(const struct tm& t) {
  if (!rtcPresent) rtcInit();
  if (!rtcPresent || !i2cLock(200)) return false;

  Wire.beginTransmission(DS3231_ADDR);
  Wire.write(0x00);
  Wire.write(dec2bcd(t.tm_sec));
  Wire.write(dec2bcd(t.tm_min));
  Wire.write(dec2bcd(t.tm_hour));  // 24-hour mode
  Wire.write(dec2bcd(t.tm_wday == 0 ? 7 : t.tm_wday));
  Wire.write(dec2bcd(t.tm_mday));
  Wire.write(dec2bcd(t.tm_mon + 1));
  Wire.write(dec2bcd(t.tm_year % 100));
  bool ok = Wire.endTransmission() == 0;

  if (ok) {
    // Enable battery-backed oscillation and clear OSF while preserving other bits.
    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(0x0E);
    ok = Wire.endTransmission(false) == 0 &&
         Wire.requestFrom((uint8_t)DS3231_ADDR, (uint8_t)2) == 2;
    if (ok) {
      const uint8_t control = Wire.read();
      const uint8_t status = Wire.read();
      Wire.beginTransmission(DS3231_ADDR);
      Wire.write(0x0E);
      Wire.write(control & 0x7F);
      Wire.write(status & 0x7F);
      ok = Wire.endTransmission() == 0;
    }
  }

  i2cUnlock();
  return ok;
}

// ---------- the ESP32's own clock ----------
bool clockTrusted = false;
bool clockValid() {
  time_t now = time(nullptr);
  return clockTrusted && now >= 1704067200;               // after 1 Jan 2024 = it has been set
}

bool localNow(struct tm& t) {
  if (!clockValid()) return false;
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return true;
}

// Sets the ESP32 clock from a LOCAL time (as the DS3231 and the phone give it).
void setClockLocal(struct tm t) {
  t.tm_isdst = 0;
  time_t epoch = mktime(&t);             // mktime uses TIMEZONE (set in setup)
  struct timeval tv = { epoch, 0 };
  clockTrusted = settimeofday(&tv, nullptr) == 0;
}

// Called at start-up and every few hours: take the time from the DS3231.
bool clockFromRtc() {
  struct tm t;
  if (!rtcRead(t)) return false;
  setClockLocal(t);
  return clockValid();
}

// Called after an internet time sync or a time set from the phone: store it in the DS3231.
bool rtcFromClock() {
  struct tm t, stored;
  if (!localNow(t) || !rtcWrite(t) || !rtcRead(stored)) return false;
  const double difference = difftime(mktime(&stored), mktime(&t));
  return difference >= 0 && difference <= 2;
}

String timeText(const char* fmt = "%H:%M") {
  struct tm t;
  if (!localNow(t)) return "--:--";
  char buf[24];
  strftime(buf, sizeof(buf), fmt, &t);
  return buf;
}
