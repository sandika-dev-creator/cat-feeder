#define BUTTON_PIN 13

int lastState = HIGH;

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Serial.println("Push button test ready");
}

void loop() {
  int currentState = digitalRead(BUTTON_PIN);

  if (currentState != lastState) {
    delay(30);  // Debounce

    if (digitalRead(BUTTON_PIN) == currentState) {
      lastState = currentState;

      if (currentState == LOW) {
        Serial.println("BUTTON PRESSED");
      } else {
        Serial.println("BUTTON RELEASED");
      }
    }
  }
}