// ============================================================================
//  clock_ds1302.h  -  keeps the time without Wi-Fi.
//
//  How time works in this feeder:
//   - The DS1302 module (with its coin battery) keeps LOCAL time (Sri Lanka time) even when the power is off.
//   - At start-up the ESP32 reads it and sets its own clock from it.
//   - Whenever Wi-Fi is on and the internet is reachable, the time comes from the internet (NTP)
//     and is written back into the DS1302, so it never drifts much.
//   - On the feeder's own hotspot (no internet) the web page sends your phone's time instead.
//  No library is needed: the DS1302 uses a simple 3-wire protocol, written out below.
// ============================================================================
#pragma once
#include <time.h>
#include <sys/time.h>

static uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

static void dsWriteByte(uint8_t v) {
  pinMode(PIN_RTC_DAT, OUTPUT);
  for (int i = 0; i < 8; i++) {          // least significant bit first
    digitalWrite(PIN_RTC_DAT, v & 1);
    delayMicroseconds(2);
    digitalWrite(PIN_RTC_CLK, HIGH);     // the DS1302 reads the bit on the rising edge
    delayMicroseconds(2);
    digitalWrite(PIN_RTC_CLK, LOW);
    v >>= 1;
  }
}

static uint8_t dsReadByte() {
  uint8_t v = 0;
  pinMode(PIN_RTC_DAT, INPUT);
  for (int i = 0; i < 8; i++) {          // each bit is ready after the previous falling edge
    delayMicroseconds(2);
    if (digitalRead(PIN_RTC_DAT)) v |= (1 << i);
    digitalWrite(PIN_RTC_CLK, HIGH);
    delayMicroseconds(2);
    digitalWrite(PIN_RTC_CLK, LOW);
  }
  return v;
}

static void dsBegin() { digitalWrite(PIN_RTC_CLK, LOW); digitalWrite(PIN_RTC_RST, HIGH); delayMicroseconds(4); }
static void dsEnd()   { digitalWrite(PIN_RTC_RST, LOW); delayMicroseconds(4); }

void rtcInit() {
  pinMode(PIN_RTC_CLK, OUTPUT);
  pinMode(PIN_RTC_RST, OUTPUT);
  digitalWrite(PIN_RTC_RST, LOW);
  digitalWrite(PIN_RTC_CLK, LOW);
}

// Reads the DS1302. Returns false if the module is missing or was never set (time looks impossible).
bool rtcRead(struct tm& t) {
  uint8_t b[8];
  dsBegin();
  dsWriteByte(0xBF);                     // "burst read" of the 8 clock registers
  for (int i = 0; i < 8; i++) b[i] = dsReadByte();
  dsEnd();
  if (b[0] & 0x80) return false;         // clock-halt bit set: the battery ran out or it was never started
  t = {};
  t.tm_sec  = bcd2dec(b[0] & 0x7F);
  t.tm_min  = bcd2dec(b[1] & 0x7F);
  t.tm_hour = bcd2dec(b[2] & 0x3F);      // 24-hour mode
  t.tm_mday = bcd2dec(b[3] & 0x3F);
  t.tm_mon  = bcd2dec(b[4] & 0x1F) - 1;
  t.tm_year = bcd2dec(b[6]) + 100;       // years since 1900 (the DS1302 stores 00..99 = 2000..2099)
  t.tm_isdst = 0;
  bool sane = t.tm_year >= 124 && t.tm_mon >= 0 && t.tm_mon < 12 && t.tm_mday >= 1 && t.tm_mday <= 31 &&
              t.tm_hour < 24 && t.tm_min < 60 && t.tm_sec < 60;
  return sane;
}

void rtcWrite(const struct tm& t) {
  dsBegin(); dsWriteByte(0x8E); dsWriteByte(0x00); dsEnd();   // switch off write protection
  dsBegin();
  dsWriteByte(0xBE);                                           // "burst write"
  dsWriteByte(dec2bcd(t.tm_sec) & 0x7F);                       // clock-halt bit 0 = clock runs
  dsWriteByte(dec2bcd(t.tm_min));
  dsWriteByte(dec2bcd(t.tm_hour));                             // bit 7 = 0: 24-hour mode
  dsWriteByte(dec2bcd(t.tm_mday));
  dsWriteByte(dec2bcd(t.tm_mon + 1));
  dsWriteByte(dec2bcd(t.tm_wday == 0 ? 7 : t.tm_wday));
  dsWriteByte(dec2bcd(t.tm_year % 100));
  dsWriteByte(0x80);                                           // write protection back on
  dsEnd();
}

// ---------- the ESP32's own clock ----------
bool clockValid() {
  time_t now = time(nullptr);
  return now > 1704067200;               // after 1 Jan 2024 = it has been set
}

bool localNow(struct tm& t) {
  if (!clockValid()) return false;
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return true;
}

// Sets the ESP32 clock from a LOCAL time (as the DS1302 and the phone give it).
void setClockLocal(struct tm t) {
  t.tm_isdst = 0;
  time_t epoch = mktime(&t);             // mktime uses TIMEZONE (set in setup)
  struct timeval tv = { epoch, 0 };
  settimeofday(&tv, nullptr);
}

// Called at start-up and every few hours: take the time from the DS1302.
bool clockFromRtc() {
  struct tm t;
  if (!rtcRead(t)) return false;
  setClockLocal(t);
  return true;
}

// Called after an internet time sync or a time set from the phone: store it in the DS1302.
void rtcFromClock() {
  struct tm t;
  if (localNow(t)) rtcWrite(t);
}

String timeText(const char* fmt = "%H:%M") {
  struct tm t;
  if (!localNow(t)) return "--:--";
  char buf[24];
  strftime(buf, sizeof(buf), fmt, &t);
  return buf;
}
