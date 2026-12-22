#ifdef ESP32

#include "StatusIndicators.h"
#include <Arduino.h>
#include <WiFi.h>

namespace {

// Order matches writeLevels(). Common-anode LEDs, so every pin is active low.
const uint8_t PINS[] = {25, 33, 32, 26, 16};  // state red, green, blue, link, RF
const size_t NUM_PINS = sizeof(PINS) / sizeof(PINS[0]);
const uint8_t PWM_BITS = 8;
const uint32_t PWM_HZ = 5000;
const uint64_t UPDATE_US = 20000;

void writeLevels(const Indicators::Levels& levels) {
  const uint8_t values[NUM_PINS] = {
    levels.stateRed, levels.stateGreen, levels.stateBlue, levels.link, levels.rf
  };
  for (size_t i = 0; i < NUM_PINS; i++) {
    ledcWrite(i, 255 - values[i]);
  }
}

}

bool StatusIndicators::usesPin(uint8_t pin) {
  for (uint8_t p : PINS) {
    if (p == pin) return true;
  }
  return false;
}

void StatusIndicators::setEnabled(bool enable) {
  if (enable == enabled) return;

  if (enable) {
    for (size_t i = 0; i < NUM_PINS; i++) {
      ledcSetup(i, PWM_HZ, PWM_BITS);
      ledcWrite(i, 255);  // off before the pin is attached
      ledcAttachPin(PINS[i], i);
    }
    startedAt = millis();
    if (timer == nullptr) {
      esp_timer_create_args_t args = {};
      args.callback = &StatusIndicators::onTimer;
      args.arg = this;
      args.name = "indicators";
      if (esp_timer_create(&args, &timer) != ESP_OK) {
        Serial.println(F("Failed to create status indicator timer"));
        return;
      }
    }
    esp_timer_start_periodic(timer, UPDATE_US);
  } else {
    esp_timer_stop(timer);
    for (uint8_t pin : PINS) {
      ledcDetachPin(pin);
      pinMode(pin, INPUT);  // floating is off
    }
  }
  enabled = enable;
}

void StatusIndicators::onRfPacket() {
  const uint32_t now = millis();
  // Let a flicker finish before restarting it, or a steady stream of packets
  // would hold the light on.
  if (!rfSeen || now - lastRfAt >= Indicators::RF_HOLD_MS) {
    lastRfAt = now;
    rfSeen = true;
  }
}

void StatusIndicators::onTimer(void* self) {
  static_cast<StatusIndicators*>(self)->update();
}

void StatusIndicators::update() {
  const uint32_t now = millis();
  Indicators::Inputs in;
  in.phase = phase;
  in.wifiConnected = WiFi.status() == WL_CONNECTED;
  in.mqttConfigured = mqttConfigured;
  in.mqttConnected = mqttConnected;
  in.rfSeen = rfSeen;
  in.sinceRfMs = now - lastRfAt;
  in.sinceStartMs = now - startedAt;
  in.nowMs = now;
  writeLevels(Indicators::compute(in));
}

#endif
