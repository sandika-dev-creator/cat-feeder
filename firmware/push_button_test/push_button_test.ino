#include <U8g2lib.h>

constexpr int BUTTON_PIN = 13;
constexpr int DRIVER_ENABLE_PIN = 23;  // HIGH keeps the A4988 disabled

U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(
  U8G2_R0, U8X8_PIN_NONE, 17, 16  // SCL, SDA
);

void setup() {
  pinMode(DRIVER_ENABLE_PIN, OUTPUT);
  digitalWrite(DRIVER_ENABLE_PIN, HIGH);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  oled.setI2CAddress(0x78);
  oled.setBusClock(100000);
  oled.begin();
}

void loop() {
  const bool pressed = digitalRead(BUTTON_PIN) == LOW;
  static int previous = -1;

  if (pressed != previous) {
    previous = pressed;

    oled.clearBuffer();
    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(0, 12, "BUTTON TEST - GPIO13");

    oled.setFont(u8g2_font_ncenB10_tr);
    oled.drawStr(0, 35, pressed ? "PRESSED" : "RELEASED");

    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(0, 54, pressed ? "GPIO13 = LOW" : "GPIO13 = HIGH");
    oled.sendBuffer();
  }

  delay(20);
}