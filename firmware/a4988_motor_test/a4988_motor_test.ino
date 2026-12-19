// Simple motor test: ESP32 + A4988 + NEMA 17 (17HS4401)
// No Wi-Fi, no libraries. Board: "ESP32 Dev Module". Serial Monitor at 115200 baud.
//
// Type a key in the Serial Monitor and press Enter:
//   1  = 1 turn forward
//   2  = 1 turn backward
//   3  = feeder test: 5 turns using the real pattern (1 forward, 1/4 back)
//   +  = faster      -  = slower
//   0  = motor off (it also switches off by itself after every move)

const int PIN_STEP = 25;   // A4988 STEP
const int PIN_DIR  = 26;   // A4988 DIR
const int PIN_EN   = 27;   // A4988 ENABLE (LOW = on)

const long STEPS_PER_REV = 200L * 16;   // 1/16 microstepping (MS1, MS2, MS3 to 3.3 V)
const float START_RPM = 10;            // soft start speed
float rpm = 40;                        // normal speed, change with + and -

// Microseconds between steps at a given speed.
unsigned long stepInterval(float r) {
  return (unsigned long)(60.0e6 / (r * STEPS_PER_REV));
}

// Turns the motor with a soft start and stop.
void turn(float revs, bool forward) {
  long steps = lround(revs * STEPS_PER_REV);
  long ramp = min(STEPS_PER_REV / 8, steps / 2);
  unsigned long slow = stepInterval(START_RPM), fast = stepInterval(rpm);
  digitalWrite(PIN_DIR, forward ? HIGH : LOW);
  delayMicroseconds(5);
  for (long i = 0; i < steps; i++) {
    long edge = min(i, steps - 1 - i);
    unsigned long us = edge < ramp ? slow - (slow - fast) * edge / ramp : fast;
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(4);
    digitalWrite(PIN_STEP, LOW);
    delayMicroseconds(us - 4);
    if ((i & 511) == 0) yield();
  }
}

void motorOn()  { digitalWrite(PIN_EN, LOW);  delay(5); }
void motorOff() { digitalWrite(PIN_EN, HIGH); }

void printHelp() {
  Serial.println();
  Serial.println("Motor test ready. Type a key and press Enter:");
  Serial.println("  1 = 1 turn forward");
  Serial.println("  2 = 1 turn backward");
  Serial.println("  3 = feeder test (5 turns, 1 forward + 1/4 back)");
  Serial.println("  + = faster, - = slower");
  Serial.println("  0 = motor off");
  Serial.print("Speed now: "); Serial.print(rpm, 0); Serial.println(" RPM");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_STEP, LOW);
  motorOff();
  delay(500);
  printHelp();
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == '\n' || c == '\r' || c == ' ') return;

  switch (c) {
    case '1':
      Serial.println("Forward 1 turn...");
      motorOn(); turn(1.0, true); motorOff();
      Serial.println("Done");
      break;
    case '2':
      Serial.println("Backward 1 turn...");
      motorOn(); turn(1.0, false); motorOff();
      Serial.println("Done");
      break;
    case '3':
      Serial.println("Feeder test: 5 turns (1 forward, 1/4 back)...");
      motorOn();
      for (int i = 0; i < 7; i++) {          // 7 x (1 - 0.25) = 5.25 turns forward
        turn(1.0, true);
        turn(0.25, false);
      }
      motorOff();
      Serial.println("Done");
      break;
    case '+':
      rpm = min(rpm + 10, 100.0f);
      Serial.print("Speed: "); Serial.print(rpm, 0); Serial.println(" RPM");
      break;
    case '-':
      rpm = max(rpm - 10, 10.0f);
      Serial.print("Speed: "); Serial.print(rpm, 0); Serial.println(" RPM");
      break;
    case '0':
      motorOff();
      Serial.println("Motor off");
      break;
    default:
      printHelp();
  }
}
