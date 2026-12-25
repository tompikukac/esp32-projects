#include <unity.h>
#include <Arduino.h>
#include "deepsleep.h"
#include "retry_delay.h"

static DeepSleep deepSleep;

void setUp() { fakeSleep = FakeSleep(); deepSleep.clearFailures(); }
void tearDown() {}

void test_retry_delay_doubles_up_to_the_limit() {
  const uint32_t expected[] = {10, 20, 40, 80, 160, 300, 300};
  for (int i = 0; i < 7; i++) TEST_ASSERT_EQUAL_UINT32(expected[i], retryDelaySec(i + 1, 300));
}

void test_retry_delay_limits() {
  TEST_ASSERT_EQUAL_UINT32(300, retryDelaySec(1000, 300));
  TEST_ASSERT_EQUAL_UINT32(5, retryDelaySec(1, 5));
  TEST_ASSERT_EQUAL_UINT32(4294967295u, retryDelaySec(100, 4294967295u));
}

void test_failures_are_counted_until_cleared() {
  TEST_ASSERT_EQUAL_UINT32(10, deepSleep.nextRetryDelaySec(300));
  TEST_ASSERT_EQUAL_UINT32(20, deepSleep.nextRetryDelaySec(300));
  deepSleep.clearFailures();
  TEST_ASSERT_EQUAL_UINT32(10, deepSleep.nextRetryDelaySec(300));
}

void test_deep_sleep_sets_the_timer() {
  deepSleep.sleepInSec(300);
  TEST_ASSERT_EQUAL_INT(1, fakeSleep.deepSleeps);
  TEST_ASSERT_EQUAL_UINT64(300000000ULL, fakeSleep.timerUs);
}

void test_long_sleep_does_not_overflow() {
  deepSleep.sleep(120, 5);
  TEST_ASSERT_EQUAL_UINT64(7205000000ULL, fakeSleep.timerUs);
}

void test_light_sleep_sets_the_timer() {
  deepSleep.lightSleepInSec(5000);
  TEST_ASSERT_EQUAL_INT(1, fakeSleep.lightSleeps);
  TEST_ASSERT_EQUAL_INT(0, fakeSleep.deepSleeps);
  TEST_ASSERT_EQUAL_UINT64(5000000000ULL, fakeSleep.timerUs);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_retry_delay_doubles_up_to_the_limit);
  RUN_TEST(test_retry_delay_limits);
  RUN_TEST(test_failures_are_counted_until_cleared);
  RUN_TEST(test_deep_sleep_sets_the_timer);
  RUN_TEST(test_long_sleep_does_not_overflow);
  RUN_TEST(test_light_sleep_sets_the_timer);
  return UNITY_END();
}
