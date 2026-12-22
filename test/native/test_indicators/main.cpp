#include <unity.h>
#include "../../../lib/StatusIndicators/IndicatorLogic.h"

using namespace Indicators;

static Inputs healthy() {
  Inputs in;
  in.phase = Phase::RUNNING;
  in.wifiConnected = true;
  in.mqttConfigured = true;
  in.mqttConnected = true;
  in.rfSeen = false;
  in.sinceRfMs = 0;
  in.sinceStartMs = 60000;
  in.nowMs = 60000;
  return in;
}

static void assertState(bool r, bool g, bool b, const Levels& l) {
  TEST_ASSERT_EQUAL(r, l.stateRed > 0);
  TEST_ASSERT_EQUAL(g, l.stateGreen > 0);
  TEST_ASSERT_EQUAL(b, l.stateBlue > 0);
}

void test_healthy_is_green_with_solid_link() {
  Levels l = compute(healthy());
  assertState(false, true, false, l);
  TEST_ASSERT_EQUAL(255, l.link);
  TEST_ASSERT_EQUAL(0, l.rf);
}

void test_broker_down_is_amber_only_when_configured() {
  Inputs in = healthy();
  in.mqttConnected = false;
  assertState(true, true, false, compute(in));
  in.mqttConfigured = false;
  assertState(false, true, false, compute(in));
}

void test_wifi_lost_is_red_with_link_off() {
  Inputs in = healthy();
  in.wifiConnected = false;
  for (in.nowMs = 60000; in.nowMs < 61000; in.nowMs += 50) {
    Levels l = compute(in);
    assertState(true, false, false, l);
    TEST_ASSERT_EQUAL(0, l.link);
  }
}

void test_starting_is_blue_with_blinking_link() {
  Inputs in = healthy();
  in.phase = Phase::STARTING;
  in.wifiConnected = false;
  in.nowMs = 0;
  assertState(false, false, true, compute(in));
  TEST_ASSERT_EQUAL(255, compute(in).link);
  in.nowMs = LINK_BLINK_MS;
  TEST_ASSERT_EQUAL(0, compute(in).link);
}

void test_setup_portal_is_blue_with_link_off() {
  Inputs in = healthy();
  in.phase = Phase::SETUP_PORTAL;
  in.wifiConnected = false;
  in.nowMs = 0;
  assertState(false, false, true, compute(in));
  TEST_ASSERT_EQUAL(0, compute(in).link);
}

void test_rf_flickers_then_stops() {
  Inputs in = healthy();
  in.rfSeen = true;
  in.sinceRfMs = 0;
  TEST_ASSERT_EQUAL(255, compute(in).rf);
  in.sinceRfMs = RF_FLICKER_MS;
  TEST_ASSERT_EQUAL(0, compute(in).rf);
  in.sinceRfMs = RF_FLICKER_MS * 2;
  TEST_ASSERT_EQUAL(255, compute(in).rf);
  in.sinceRfMs = RF_HOLD_MS;
  TEST_ASSERT_EQUAL(0, compute(in).rf);
}

void test_lamp_test_lights_one_at_a_time() {
  Inputs in = healthy();
  for (uint32_t step = 0; step < TEST_STEPS; step++) {
    in.sinceStartMs = step * TEST_STEP_MS;
    Levels l = compute(in);
    const uint8_t values[] = {l.stateRed, l.stateGreen, l.stateBlue, l.link, l.rf};
    for (uint32_t i = 0; i < TEST_STEPS; i++) {
      TEST_ASSERT_EQUAL(i == step ? 255 : 0, values[i]);
    }
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_healthy_is_green_with_solid_link);
  RUN_TEST(test_broker_down_is_amber_only_when_configured);
  RUN_TEST(test_wifi_lost_is_red_with_link_off);
  RUN_TEST(test_starting_is_blue_with_blinking_link);
  RUN_TEST(test_setup_portal_is_blue_with_link_off);
  RUN_TEST(test_rf_flickers_then_stops);
  RUN_TEST(test_lamp_test_lights_one_at_a_time);
  return UNITY_END();
}
