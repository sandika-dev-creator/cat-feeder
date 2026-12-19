// Bench test: ESP32 DevKit + A4988 + AS5600 + NEMA 17 auger.
// Arduino IDE board: ESP32 Dev Module. Serial Monitor: 115200 baud.
// Send 1 = one turn forward, 2 = one turn backward, 3 = feeder pattern.
// Live angle, measured speed and motion state print during each command.
// Send 0 while moving to stop; + and - adjust speed between tests.
// A4988 STEP=25, DIR=26, EN=27 (EN LOW enables the driver).
// AS5600 VCC=3V3, GND=GND, SDA=21, SCL=22; DIR=GND.
// Leave AS5600 OUT and PGO/GPO unconnected. Never put 12 V on the ESP32.

#include <Wire.h>

const int PIN_STEP = 25, PIN_DIR = 26, PIN_EN = 27;
const uint8_t AS5600_ADDR = 0x36;
const long STEPS_PER_REV = 200L * 16; // A4988 MS1, MS2, MS3 all HIGH
const float START_RPM = 10.0f;
const long RAMP_STEPS = (long)(0.15f * STEPS_PER_REV);
const bool DIR_FORWARD = true; // Flip if command 1 moves food backward.
float rpm = 40.0f;

struct Motion {
  long observedCounts = 0;   // signed AS5600 counts, unwrapped over turns
  long windowMovement = 0;  // absolute movement since last live report
  int angleNow = -1;
  unsigned long lastReportMs = 0;
  unsigned long phaseStartMs = 0;
  bool sensorValid = true;
  bool stopped = false;
};

int readReg(uint8_t reg, uint8_t bytes) {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(AS5600_ADDR, bytes) != bytes) return -1;
  int value = 0;
  while (Wire.available()) value = (value << 8) | Wire.read();
  return value;
}

int readAngle() {
  int angle = readReg(0x0C, 2); // RAW ANGLE: 0..4095
  return angle < 0 ? -1 : angle & 0x0FFF;
}

// Called several times per revolution, so passing 4095 -> 0 is counted.
void sampleAngle(Motion &motion, int &previous) {
  int current = readAngle();
  if (current < 0 || previous < 0) {
    motion.sensorValid = false;
  } else {
    int change = current - previous;
    if (change > 2048) change -= 4096;
    if (change < -2048) change += 4096;
    motion.observedCounts += change;
    motion.windowMovement += abs(change);
  }
  previous = current;
  motion.angleNow = current;
}

// Prints while STEP pulses are still being sent. A short reversing segment
// resets the speed window, so forward and reverse movement cannot cancel out.
void reportLive(Motion &motion, bool forward) {
  unsigned long now = millis();
  unsigned long duration = now - motion.lastReportMs;
  if (duration < 250) return;
  int status = readReg(0x0B, 1);
  if (status < 0 || !(status & 0x20)) motion.sensorValid = false;
  Serial.print(forward ? "FWD" : "BACK");
  Serial.print(" | angle: ");
  if (!motion.sensorValid || motion.angleNow < 0) {
    Serial.println("INVALID | check AS5600 and magnet");
  } else {
    float measuredRpm = motion.windowMovement * (60000.0f / 4096.0f) / duration;
    Serial.print(motion.angleNow * (360.0f / 4096.0f), 1);
    Serial.print(" deg | measured: ");
    Serial.print(measuredRpm, 1);
    Serial.print(" RPM | ");
    if (measuredRpm < 1.5f) Serial.println("STOPPED / no rotation detected");
    else if (now - motion.phaseStartMs < 750) Serial.println("ROTATING (ramping/reversing)");
    else if (measuredRpm < rpm * 0.55f) Serial.println("SLOWING (check auger)");
    else Serial.println("ROTATING");
  }
  motion.windowMovement = 0;
  motion.lastReportMs = now;
}

unsigned long stepInterval(float speed) {
  return (unsigned long)(60000000.0f / (speed * STEPS_PER_REV));
}

// Stop with '0', even during the multi-turn feeder test.
bool stopRequested() {
  while (Serial.available()) {
    if (Serial.read() == '0') return true;
  }
  return false;
}

void turn(float revolutions, bool forward, Motion &motion, int &previous) {
  long steps = lroundf(revolutions * STEPS_PER_REV);
  long ramp = min(RAMP_STEPS, steps / 2);
  unsigned long slow = stepInterval(START_RPM);
  unsigned long fast = stepInterval(rpm);
  digitalWrite(PIN_DIR, (forward == DIR_FORWARD) ? HIGH : LOW);
  delayMicroseconds(5);
  motion.windowMovement = 0;
  motion.lastReportMs = millis();
  motion.phaseStartMs = motion.lastReportMs;

  for (long i = 0; i < steps; i++) {
    if ((i % 32) == 0 && stopRequested()) {
      motion.stopped = true;
      return;
    }
    long edge = min(i, steps - 1 - i);
    unsigned long interval = (edge < ramp)
        ? slow - ((slow - fast) * edge / ramp) : fast;
    unsigned long started = micros();
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(4);
    digitalWrite(PIN_STEP, LOW);

    if ((i % 32) == 31) {
      sampleAngle(motion, previous);
      reportLive(motion, forward);
    }
    unsigned long elapsed = micros() - started;
    if (elapsed < interval) delayMicroseconds(interval - elapsed);
    if ((i & 511) == 0) yield();
  }
  sampleAngle(motion, previous); // Capture final position.
  reportLive(motion, forward);
}

void printHelp() {
  Serial.println("\nA4988 + AS5600 test ready (115200 baud)");
  Serial.println("1 = forward 1 revolution");
  Serial.println("2 = backward 1 revolution");
  Serial.println("3 = feeder pattern: 7 x (1 forward, 1/4 backward)");
  Serial.println("+ = 10 RPM faster; - = 10 RPM slower; 0 = stop");
  Serial.println("Live: angle (0..360), actual RPM and rotation state.");
  Serial.print("Motor speed: "); Serial.print(rpm, 0); Serial.println(" RPM");
  int status = readReg(0x0B, 1);
  if (status < 0) Serial.println("AS5600 not responding. Check I2C wiring.");
  else if (!(status & 0x20)) Serial.println("AS5600 responds, but no magnet is detected.");
  else Serial.println("AS5600 and magnet detected.");
}

void runTest(char command) {
  int status = readReg(0x0B, 1);
  int previous = readAngle();
  Motion motion;
  motion.sensorValid = (status >= 0 && (status & 0x20) && previous >= 0);
  motion.angleNow = previous;
  Serial.println(command == '1' ? "Forward 1 turn..." :
                 command == '2' ? "Backward 1 turn..." :
                 "Feeder pattern (5.25 net forward turns)...");
  digitalWrite(PIN_EN, LOW);
  delay(5);
  if (command == '1') turn(1.0f, true, motion, previous);
  else if (command == '2') turn(1.0f, false, motion, previous);
  else {
    for (int i = 0; i < 7 && !motion.stopped; ++i) {
      turn(1.0f, true, motion, previous);
      if (!motion.stopped) turn(0.25f, false, motion, previous);
    }
  }
  digitalWrite(PIN_EN, HIGH);
  status = readReg(0x0B, 1);
  if (status < 0 || !(status & 0x20)) motion.sensorValid = false;
  Serial.println(motion.stopped ? "Stopped by user." : "Motor test finished.");
  if (!motion.sensorValid) {
    Serial.println("Encoder measurement invalid: check magnet alignment and AS5600 wiring.");
  } else {
    Serial.print("Measured NET auger rotation: ");
    Serial.print(motion.observedCounts / 4096.0f, 2);
    Serial.println(" revolutions (sign depends on magnet/DIR orientation).");
    Serial.println("Check the magnitude: ~1 for 1/2; ~5.25 for 3.");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_EN, HIGH);
  Wire.begin(21, 22);
  Wire.setClock(100000);
  delay(500);
  printHelp();
}

void loop() {
  if (!Serial.available()) return;
  char command = Serial.read();
  if (command == '1' || command == '2' || command == '3') runTest(command);
  else if (command == '+') {
    rpm = min(rpm + 10.0f, 100.0f);
    printHelp();
  } else if (command == '-') {
    rpm = max(rpm - 10.0f, 10.0f);
    printHelp();
  } else if (command == '0') {
    digitalWrite(PIN_EN, HIGH);
    Serial.println("Motor off.");
  }
}
