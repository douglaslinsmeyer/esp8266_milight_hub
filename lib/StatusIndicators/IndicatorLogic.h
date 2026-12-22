#pragma once

#include <stdint.h>

// What the three front lights of carrier board v5 show. No hardware access, so
// it can be tested natively; StatusIndicators drives the pins.
namespace Indicators {

enum class Phase : uint8_t {
  STARTING,      // booting or making the first WiFi connection
  SETUP_PORTAL,  // serving the WiFi setup network
  RUNNING        // has been online at least once since boot
};

struct Inputs {
  Phase phase;
  bool wifiConnected;
  bool mqttConfigured;
  bool mqttConnected;
  bool rfSeen;            // any packet since boot
  uint32_t sinceRfMs;     // time since the last packet
  uint32_t sinceStartMs;  // time since the lights were switched on
  uint32_t nowMs;
};

// brightness per LED, 0 (off) to 255
struct Levels {
  uint8_t stateRed;
  uint8_t stateGreen;
  uint8_t stateBlue;
  uint8_t link;
  uint8_t rf;
};

static const uint32_t TEST_STEP_MS = 500;
static const uint32_t TEST_STEPS = 5;
static const uint32_t LINK_BLINK_MS = 250;
static const uint32_t RF_FLICKER_MS = 40;
static const uint32_t RF_HOLD_MS = 240;

inline Levels compute(const Inputs& in) {
  Levels out = {0, 0, 0, 0, 0};

  // lamp test: state red, green, blue, then link, then RF
  if (in.sinceStartMs < TEST_STEPS * TEST_STEP_MS) {
    switch (in.sinceStartMs / TEST_STEP_MS) {
      case 0: out.stateRed = 255; break;
      case 1: out.stateGreen = 255; break;
      case 2: out.stateBlue = 255; break;
      case 3: out.link = 255; break;
      default: out.rf = 255; break;
    }
    return out;
  }

  if (in.phase != Phase::RUNNING) {
    out.stateBlue = 255;
  } else if (!in.wifiConnected) {
    out.stateRed = 255;
  } else if (in.mqttConfigured && !in.mqttConnected) {
    out.stateRed = 255;
    out.stateGreen = 110;
  } else {
    out.stateGreen = 110;
  }

  if (in.wifiConnected) {
    out.link = 255;
  } else if (in.phase == Phase::STARTING) {
    out.link = (in.nowMs / LINK_BLINK_MS) % 2 == 0 ? 255 : 0;
  }

  if (in.rfSeen && in.sinceRfMs < RF_HOLD_MS) {
    out.rf = (in.sinceRfMs / RF_FLICKER_MS) % 2 == 0 ? 255 : 0;
  }
  return out;
}

}
