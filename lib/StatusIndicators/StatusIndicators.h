#pragma once

#ifdef ESP32

#include <stdint.h>
#include <esp_timer.h>
#include "IndicatorLogic.h"

// Drives the three front lights of carrier board v5 from a timer, so they keep
// updating while setup() or a long RF operation blocks the main loop.
class StatusIndicators {
 public:
  void setEnabled(bool enabled);  // enabling runs a short lamp test
  void setPhase(Indicators::Phase phase) { this->phase = phase; }
  void setMqtt(bool configured, bool connected) { mqttConfigured = configured; mqttConnected = connected; }
  void onRfPacket();

  static bool usesPin(uint8_t pin);

 private:
  static void onTimer(void* self);
  void update();

  bool enabled = false;
  esp_timer_handle_t timer = nullptr;
  uint32_t startedAt = 0;
  volatile Indicators::Phase phase = Indicators::Phase::STARTING;
  volatile bool mqttConfigured = false;
  volatile bool mqttConnected = false;
  volatile bool rfSeen = false;
  volatile uint32_t lastRfAt = 0;
};

#endif
