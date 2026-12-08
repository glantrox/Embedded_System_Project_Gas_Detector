// Host-side unit tests for lib/GasAlarm. Run with: pio test -e native

#include <unity.h>

#include "AlarmPolicy.h"
#include "GasClassifier.h"
#include "Hysteresis.h"
#include "Timing.h"

using namespace gasalarm;

namespace {

const GasThresholds kThresholds{1500, 2500, 150};
const BuzzerPatterns kBeeps{{2000, 150}, {400, 200}};

}  // namespace

void setUp() {}
void tearDown() {}

// ---- GasClassifier --------------------------------------------------------

void test_classifier_levels_rising() {
  GasClassifier c(kThresholds);
  TEST_ASSERT_EQUAL(GasLevel::Normal, c.update(800));
  TEST_ASSERT_EQUAL(GasLevel::Normal, c.update(1499));
  TEST_ASSERT_EQUAL(GasLevel::Warn, c.update(1500));
  TEST_ASSERT_EQUAL(GasLevel::Warn, c.update(2499));
  TEST_ASSERT_EQUAL(GasLevel::Danger, c.update(2500));
}

void test_classifier_jumps_straight_to_danger() {
  GasClassifier c(kThresholds);
  TEST_ASSERT_EQUAL(GasLevel::Danger, c.update(4000));
}

void test_classifier_danger_hysteresis() {
  GasClassifier c(kThresholds);
  c.update(2600);
  TEST_ASSERT_EQUAL(GasLevel::Danger, c.update(2400));  // inside the band
  TEST_ASSERT_EQUAL(GasLevel::Danger, c.update(2350));  // band edge
  TEST_ASSERT_EQUAL(GasLevel::Warn, c.update(2349));    // below the band
}

void test_classifier_warn_hysteresis() {
  GasClassifier c(kThresholds);
  c.update(1600);
  TEST_ASSERT_EQUAL(GasLevel::Warn, c.update(1400));
  TEST_ASSERT_EQUAL(GasLevel::Warn, c.update(1350));
  TEST_ASSERT_EQUAL(GasLevel::Normal, c.update(1349));
}

void test_classifier_band_does_not_raise_level() {
  // A reading inside the warn band only holds Warn; it can't enter it from Normal.
  GasClassifier c(kThresholds);
  TEST_ASSERT_EQUAL(GasLevel::Normal, c.update(1400));
}

void test_classifier_danger_drops_to_normal() {
  GasClassifier c(kThresholds);
  c.update(3000);
  TEST_ASSERT_EQUAL(GasLevel::Normal, c.update(500));
}

void test_classifier_reset() {
  GasClassifier c(kThresholds);
  c.update(3000);
  c.reset();
  TEST_ASSERT_EQUAL(GasLevel::Normal, c.level());
}

// ---- HysteresisSwitch -----------------------------------------------------

void test_temperature_switch() {
  HysteresisSwitch s(32.0f, 30.0f);
  TEST_ASSERT_FALSE(s.update(29.0f));
  TEST_ASSERT_FALSE(s.update(31.9f));
  TEST_ASSERT_TRUE(s.update(32.0f));
  TEST_ASSERT_TRUE(s.update(31.0f));   // dead band keeps it on
  TEST_ASSERT_FALSE(s.update(30.0f));
  TEST_ASSERT_FALSE(s.update(31.0f));  // dead band keeps it off
  s.update(35.0f);
  s.reset();
  TEST_ASSERT_FALSE(s.isOn());
}

// ---- Fan / buzzer policy --------------------------------------------------

void test_fan_policy() {
  TEST_ASSERT_FALSE(fanShouldRun(GasLevel::Normal, false, false));
  TEST_ASSERT_TRUE(fanShouldRun(GasLevel::Warn, false, false));
  TEST_ASSERT_TRUE(fanShouldRun(GasLevel::Danger, false, false));
  TEST_ASSERT_TRUE(fanShouldRun(GasLevel::Normal, true, false));
  TEST_ASSERT_TRUE(fanShouldRun(GasLevel::Normal, false, true));
}

void test_buzzer_silent_when_normal() {
  for (uint32_t t = 0; t < 4000; t += 50) {
    TEST_ASSERT_FALSE(buzzerShouldSound(GasLevel::Normal, false, t, kBeeps));
  }
}

void test_buzzer_warn_pattern() {
  TEST_ASSERT_TRUE(buzzerShouldSound(GasLevel::Warn, false, 0, kBeeps));
  TEST_ASSERT_TRUE(buzzerShouldSound(GasLevel::Warn, false, 149, kBeeps));
  TEST_ASSERT_FALSE(buzzerShouldSound(GasLevel::Warn, false, 150, kBeeps));
  TEST_ASSERT_FALSE(buzzerShouldSound(GasLevel::Warn, false, 1999, kBeeps));
  TEST_ASSERT_TRUE(buzzerShouldSound(GasLevel::Warn, false, 2000, kBeeps));
}

void test_buzzer_danger_pattern() {
  TEST_ASSERT_TRUE(buzzerShouldSound(GasLevel::Danger, false, 100, kBeeps));
  TEST_ASSERT_FALSE(buzzerShouldSound(GasLevel::Danger, false, 300, kBeeps));
  TEST_ASSERT_TRUE(buzzerShouldSound(GasLevel::Danger, false, 400, kBeeps));
}

void test_buzzer_muted() {
  TEST_ASSERT_FALSE(buzzerShouldSound(GasLevel::Danger, true, 100, kBeeps));
}

void test_buzzer_zero_period_is_silent() {
  const BuzzerPatterns none{{0, 0}, {0, 0}};
  TEST_ASSERT_FALSE(buzzerShouldSound(GasLevel::Danger, false, 0, none));
}

// ---- MuteLatch ------------------------------------------------------------

void test_mute_ignored_when_normal() {
  MuteLatch m;
  TEST_ASSERT_FALSE(m.request(GasLevel::Normal));
  TEST_ASSERT_FALSE(m.muted());
}

void test_mute_holds_until_normal() {
  MuteLatch m;
  TEST_ASSERT_TRUE(m.request(GasLevel::Warn));
  m.update(GasLevel::Danger);  // escalation keeps the mute
  TEST_ASSERT_TRUE(m.muted());
  m.update(GasLevel::Normal);  // re-arms
  TEST_ASSERT_FALSE(m.muted());
}

// ---- Timing ---------------------------------------------------------------

void test_periodic_timer() {
  PeriodicTimer t(1000);
  t.start(0);
  TEST_ASSERT_FALSE(t.due(999));
  TEST_ASSERT_TRUE(t.due(1000));
  TEST_ASSERT_FALSE(t.due(1500));
  TEST_ASSERT_TRUE(t.due(2000));
}

void test_periodic_timer_millis_wraparound() {
  PeriodicTimer t(1000);
  t.start(0xFFFFFF00u);                   // 256 ms before wrap
  TEST_ASSERT_FALSE(t.due(0x00000100u));  // 512 ms later
  TEST_ASSERT_TRUE(t.due(0x000002E8u));   // 1000 ms later
}

void test_warmup() {
  Warmup w(60000);
  w.start(1000);
  TEST_ASSERT_FALSE(w.update(30000));
  TEST_ASSERT_EQUAL_UINT32(31000, w.remainingMs(30000));
  TEST_ASSERT_TRUE(w.update(61000));
  TEST_ASSERT_EQUAL_UINT32(0, w.remainingMs(61000));
  TEST_ASSERT_TRUE(w.update(500));  // stays done even if millis() wraps
}

void test_warmup_zero_duration() {
  Warmup w(0);
  w.start(1234);
  TEST_ASSERT_TRUE(w.done());
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_classifier_levels_rising);
  RUN_TEST(test_classifier_jumps_straight_to_danger);
  RUN_TEST(test_classifier_danger_hysteresis);
  RUN_TEST(test_classifier_warn_hysteresis);
  RUN_TEST(test_classifier_band_does_not_raise_level);
  RUN_TEST(test_classifier_danger_drops_to_normal);
  RUN_TEST(test_classifier_reset);
  RUN_TEST(test_temperature_switch);
  RUN_TEST(test_fan_policy);
  RUN_TEST(test_buzzer_silent_when_normal);
  RUN_TEST(test_buzzer_warn_pattern);
  RUN_TEST(test_buzzer_danger_pattern);
  RUN_TEST(test_buzzer_muted);
  RUN_TEST(test_buzzer_zero_period_is_silent);
  RUN_TEST(test_mute_ignored_when_normal);
  RUN_TEST(test_mute_holds_until_normal);
  RUN_TEST(test_periodic_timer);
  RUN_TEST(test_periodic_timer_millis_wraparound);
  RUN_TEST(test_warmup);
  RUN_TEST(test_warmup_zero_duration);
  return UNITY_END();
}
