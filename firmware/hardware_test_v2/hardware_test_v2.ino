// ============================================================================
//  HARDWARE TEST for the Veroboard v8  -  test every part ONE BY ONE before the feeder program.
//  Open the Serial Monitor at 115200 baud, line ending "Newline", and type a number:
//
//    1  I2C scan            finds the AS5600 (0x36), the OLED (0x3C or 0x3D) and the DS3231 clock (0x68)
//    2  AS5600 angle        shows the auger angle 10 x a second for 10 s: turn the auger by hand
//    3  motor forward       1 auger turn forward, slowly, and compares it with the AS5600
//    4  motor back          1 auger turn back
//    5  HX711               shows the raw load cell number for 10 s: press on the plate, it must change
//    6  clock read          reads the DS3231
//    7  clock set           then type the time like:  2026-12-19 17:30:00
//    8  OLED                draws a test picture
//    9  button              shows the button state for 10 s
//
//  Needs only: Adafruit SSD1306 + Adafruit GFX (for test 8). No other libraries.
// ============================================================================
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define PIN_STEP 18
#define PIN_DIR   5
#define PIN_EN   23
#define PIN_SDA  16
#define PIN_SCL  17
#define PIN_HX_DT  4
#define PIN_HX_SCK 15
#define PIN_BUTTON 13
#define STEPS_PER_REV 800    // 200 x 1/4 microstepping (A4988)

Adafruit_SSD1306 oled(128, 64, &Wire, -1);

int readAngleRaw() {
  Wire.beginTransmission(0x36); Wire.write(0x0C);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom((uint8_t)0x36, (uint8_t)2) != 2) return -1;
  return ((Wire.read() << 8) | Wire.read()) & 0x0FFF;
}
int readMagnetStatus() {
  Wire.beginTransmission(0x36); Wire.write(0x0B);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom((uint8_t)0x36, (uint8_t)1) != 1) return -1;
  return Wire.read();
}

void i2cScan() {
  Serial.println("I2C scan (SDA 16, SCL 17):");
  int n = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  found 0x%02X %s\n", a, a == 0x36 ? "= AS5600" : (a == 0x3C || a == 0x3D) ? "= OLED" : a == 0x68 ? "= DS3231 clock" : a == 0x57 ? "= memory chip on the clock board (not used)" : "");
      n++;
    }
  }
  if (!n) Serial.println("  nothing found: check 3V3, GND, SDA, SCL wires");
}

void angleTest() {
  int st = readMagnetStatus();
  if (st < 0) { Serial.println("AS5600 not answering"); return; }
  Serial.printf("Magnet: %s%s%s\n", (st & 0x20) ? "detected" : "NOT detected",
                (st & 0x10) ? ", TOO WEAK (magnet too far)" : "", (st & 0x08) ? ", TOO STRONG (magnet too close)" : "");
  for (int i = 0; i < 100; i++) {
    int r = readAngleRaw();
    Serial.printf("angle %6.1f deg\n", r * 360.0 / 4096);
    delay(100);
  }
}

// Turns one auger turn with simple step pulses (no library) and tracks the AS5600 at the same time.
void motorTest(bool forward) {
  digitalWrite(PIN_DIR, forward ? HIGH : LOW);
  digitalWrite(PIN_EN, LOW);                  // driver ON
  delay(5);
  int last = readAngleRaw(); float total = 0;
  for (int i = 0; i < STEPS_PER_REV; i++) {
    digitalWrite(PIN_STEP, HIGH); delayMicroseconds(5);
    digitalWrite(PIN_STEP, LOW);  delayMicroseconds(1800);   // about 20 rpm
    if (i % 16 == 0) {
      int r = readAngleRaw();
      if (r >= 0 && last >= 0) { int d = r - last; if (d > 2048) d -= 4096; if (d < -2048) d += 4096; total += d * 360.0 / 4096; }
      last = r;
    }
  }
  delay(200);
  digitalWrite(PIN_EN, HIGH);                 // driver OFF
  Serial.printf("Motor: 360 deg %s. Sensor saw: %.0f deg.\n", forward ? "forward" : "back", total);
  Serial.println("  About +360 or -360 = good (the sign only shows the sensor's direction).");
  Serial.println("  Near 0 = the auger did not turn (stuck, coupling loose) or the magnet is not seen.");
}

void hxTest() {
  pinMode(PIN_HX_DT, INPUT); pinMode(PIN_HX_SCK, OUTPUT); digitalWrite(PIN_HX_SCK, LOW);
  for (int i = 0; i < 50; i++) {
    uint32_t t0 = millis();
    while (digitalRead(PIN_HX_DT) && millis() - t0 < 500) delay(1);
    if (digitalRead(PIN_HX_DT)) { Serial.println("HX711 not ready: check DT 4, SCK 15, 3V3, GND"); return; }
    long v = 0;
    for (int b = 0; b < 24; b++) {
      digitalWrite(PIN_HX_SCK, HIGH); delayMicroseconds(1);
      v = (v << 1) | digitalRead(PIN_HX_DT);
      digitalWrite(PIN_HX_SCK, LOW); delayMicroseconds(1);
    }
    digitalWrite(PIN_HX_SCK, HIGH); delayMicroseconds(1); digitalWrite(PIN_HX_SCK, LOW);   // gain 128
    if (v & 0x800000) v |= 0xFF000000;
    Serial.printf("HX711 raw %ld\n", v);
    delay(200);
  }
}

// ---- DS3231 clock (I2C, address 0x68, same code as the feeder) ----
uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

void clockRead() {
  uint8_t b[7], st = 0;
  Wire.beginTransmission(0x68); Wire.write(0x00);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)0x68, (uint8_t)7) != 7) { Serial.println("DS3231 not found (check SDA/SCL/VCC/GND)"); return; }
  for (int i = 0; i < 7; i++) b[i] = Wire.read();
  Wire.beginTransmission(0x68); Wire.write(0x0F); Wire.endTransmission(false);
  if (Wire.requestFrom((uint8_t)0x68, (uint8_t)1) == 1) st = Wire.read();
  Serial.printf("DS3231: 20%02d-%02d-%02d %02d:%02d:%02d %s\n", bcd2dec(b[6]), bcd2dec(b[5] & 0x1F), bcd2dec(b[4] & 0x3F),
                bcd2dec(b[2] & 0x3F), bcd2dec(b[1] & 0x7F), bcd2dec(b[0] & 0x7F), (st & 0x80) ? "(NOT VALID: never set or battery flat)" : "");
}
void clockSet(const String& s) {   // "2026-12-19 17:30:00"
  int Y, M, D, h, m, sec;
  if (sscanf(s.c_str(), "%d-%d-%d %d:%d:%d", &Y, &M, &D, &h, &m, &sec) != 6) { Serial.println("Format: 2026-12-19 17:30:00"); return; }
  Wire.beginTransmission(0x68); Wire.write(0x00);
  Wire.write(dec2bcd(sec)); Wire.write(dec2bcd(m)); Wire.write(dec2bcd(h)); Wire.write(1);
  Wire.write(dec2bcd(D)); Wire.write(dec2bcd(M)); Wire.write(dec2bcd(Y % 100));
  Wire.endTransmission();
  Wire.beginTransmission(0x68); Wire.write(0x0F); Wire.write(0x00); Wire.endTransmission();   // mark the time as valid
  clockRead();
}

void oledTest() {
  bool ok = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C) || oled.begin(SSD1306_SWITCHCAPVCC, 0x3D);
  if (!ok) { Serial.println("OLED not found"); return; }
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(2); oled.setCursor(0, 0); oled.print("OLED OK");
  oled.drawRect(0, 24, 128, 40, SSD1306_WHITE); oled.fillCircle(64, 44, 12, SSD1306_WHITE);
  oled.display();
  Serial.println("OLED: you should see 'OLED OK' and a circle");
}

void buttonTest() {
  for (int i = 0; i < 100; i++) { Serial.println(digitalRead(PIN_BUTTON) == LOW ? "button PRESSED" : "button up"); delay(100); }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_STEP, OUTPUT); pinMode(PIN_DIR, OUTPUT); pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_EN, HIGH); digitalWrite(PIN_STEP, LOW);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  delay(500);
  Serial.println("\nHardware test. Type 1-9 (see the top of the sketch).");
}

bool waitingTime = false;
void loop() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n'); line.trim();
  if (waitingTime) { waitingTime = false; clockSet(line); return; }
  switch (line.toInt()) {
    case 1: i2cScan(); break;
    case 2: angleTest(); break;
    case 3: motorTest(true); break;
    case 4: motorTest(false); break;
    case 5: hxTest(); break;
    case 6: clockRead(); break;
    case 7: Serial.println("Type the time: 2026-12-19 17:30:00"); waitingTime = true; break;
    case 8: oledTest(); break;
    case 9: buttonTest(); break;
    default: Serial.println("Type 1-9");
  }
}
