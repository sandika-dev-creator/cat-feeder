#pragma once
#include <esp_sleep.h>
#include <driver/gpio.h>

// Only the idle loop enters light sleep. GPIO13 is active-low. The short timer
// keeps the scheduler and radio backoff running even without a button press.
bool idleSleep() {
  static bool ready = false, failed = false;
  if (!powerPlan.lightSleep || failed || (oledOk && screenOn) ||
      (wifiState != WIFI_IS_OFF && wifiState != WIFI_REST) ||
      relayActive.load() || motorOccupied() || feedStatus.alarm != ALARM_NONE ||
      digitalRead(PIN_BUTTON) == LOW || WiFi.getMode() != WIFI_OFF) return false;

  if (!ready) {
    ready = gpio_wakeup_enable((gpio_num_t)PIN_BUTTON, GPIO_INTR_LOW_LEVEL) == ESP_OK &&
            esp_sleep_enable_gpio_wakeup() == ESP_OK;
    if (!ready) {
      failed = true;
      logEvent("Button wake unavailable. Using normal idle.");
      return false;
    }
  }
  // The connected scale needs more frequent samples than the bare feeder.
  const uint64_t napUs = LOAD_CELL_CONNECTED ? 80000ULL : 500000ULL;
  if (esp_sleep_enable_timer_wakeup(napUs) != ESP_OK || esp_light_sleep_start() != ESP_OK) {
    if (digitalRead(PIN_BUTTON) == HIGH) {
      failed = true;
      logEvent("Light sleep unavailable. Using normal idle.");
    }
    return false;
  }
  return true;
}
