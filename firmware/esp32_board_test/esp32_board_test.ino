// ESP32 board test: checks a bare board, with nothing connected to its pins
//
// Board:      "ESP32-WROOM-DA Module" (or "ESP32 Dev Module")
// Libraries:  none
// Serial Monitor: 115200 baud. Press the EN button on the board to run the tests again.
//
// What it does:
//  - Prints the chip, flash and memory details
//  - Blinks the small LED on GPIO 2, if the board has one
//  - Checks the pins the feeder uses, with the chip's own pull-up and pull-down
//  - Scans for nearby Wi-Fi networks
//  - Makes its own Wi-Fi network with a small page, to test a phone connection

#include <WiFi.h>
#include <WebServer.h>

const char* TEST_WIFI_NAME = "ESP32-Test";
const char* TEST_WIFI_PASS = "test12345";

const int LED_PIN = 2;
const int TEST_PINS[] = {13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33};
const int TEST_PIN_COUNT = sizeof(TEST_PINS) / sizeof(TEST_PINS[0]);

WebServer server(80);
int failures = 0;
unsigned long pageVisits = 0;

void printChipInfo() {
  Serial.println("--- Chip ---");
  Serial.printf("Model: %s, revision %d, %d cores, %lu MHz\n", ESP.getChipModel(), ESP.getChipRevision(),
                ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Flash: %lu MB\n", (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
  Serial.printf("Free memory: %lu KB\n", (unsigned long)(ESP.getFreeHeap() / 1024));
  Serial.printf("MAC address: %s\n", WiFi.macAddress().c_str());
}

void blinkLed() {
  Serial.println("--- LED ---");
  Serial.println("Watching GPIO 2: the small LED should blink 5 times, if the board has one.");
  pinMode(LED_PIN, OUTPUT);
  for (int i = 0; i < 5; i++) {
    digitalWrite(LED_PIN, HIGH); delay(250);
    digitalWrite(LED_PIN, LOW);  delay(250);
  }
  pinMode(LED_PIN, INPUT);   // a WROOM-DA module uses this pin to switch antennas, so let it go
}

// A pin that can't follow its own pull-up and pull-down is damaged or shorted to something.
void testPins() {
  Serial.println("--- Pins (nothing must be connected) ---");
  for (int i = 0; i < TEST_PIN_COUNT; i++) {
    int pin = TEST_PINS[i];
    pinMode(pin, INPUT_PULLUP);
    delay(5);
    bool high = digitalRead(pin) == HIGH;
    pinMode(pin, INPUT_PULLDOWN);
    delay(5);
    bool low = digitalRead(pin) == LOW;
    pinMode(pin, INPUT);
    Serial.printf("GPIO %2d: %s\n", pin, high && low ? "OK" : "FAIL");
    if (!(high && low)) failures++;
  }
}

void testWifiScan() {
  Serial.println("--- Wi-Fi scan ---");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  int found = WiFi.scanNetworks();
  if (found <= 0) {
    Serial.println("No networks found. Turn on a phone hotspot nearby and press EN to try again.");
    failures++;
    return;
  }
  Serial.printf("Found %d networks:\n", found);
  for (int i = 0; i < found && i < 8; i++)
    Serial.printf("  %-28s %d dBm\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i));
  WiFi.scanDelete();
}

void handleRoot() {
  pageVisits++;
  Serial.printf("Phone opened the test page (%lu)\n", pageVisits);
  server.send(200, "text/html",
              "<meta name=viewport content='width=device-width'>"
              "<h2>ESP32 is working</h2><p>Running for " + String(millis() / 1000) + " seconds.</p>");
}

void startTestNetwork() {
  Serial.println("--- Phone test ---");
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(TEST_WIFI_NAME, TEST_WIFI_PASS)) {
    Serial.println("Could not start the test network.");
    failures++;
    return;
  }
  server.on("/", handleRoot);
  server.begin();
  Serial.printf("On your phone, connect to Wi-Fi \"%s\", password \"%s\".\n", TEST_WIFI_NAME, TEST_WIFI_PASS);
  Serial.printf("Then open http://%s in the browser.\n", WiFi.softAPIP().toString().c_str());
}

void setup() {
  Serial.begin(115200);
  delay(2000);   // time to open the Serial Monitor
  Serial.println("\n===== ESP32 board test =====");
  printChipInfo();
  blinkLed();
  testPins();
  testWifiScan();
  startTestNetwork();
  Serial.println("--- Result ---");
  if (failures == 0) Serial.println("All automatic tests passed. Now do the phone test.");
  else Serial.printf("%d test(s) failed. See the lines above.\n", failures);
}

void loop() {
  server.handleClient();
  delay(2);
}
