#include <unity.h>
#include <Arduino.h>
#include "clock.h"

static Clock at(int h, int m, int s) {
  struct tm t = {};
  t.tm_year = 126; t.tm_mon = 11; t.tm_mday = 25;
  t.tm_hour = h; t.tm_min = m; t.tm_sec = s;
  Clock c;
  c.setTime(t);
  return c;
}

void setUp() {}
void tearDown() {}

void test_formats_with_leading_zeros() {
  Clock c = at(7, 5, 9);
  TEST_ASSERT_EQUAL_STRING("07:05:09", c.toStringHMS().c_str());
  TEST_ASSERT_EQUAL_STRING("07:05", c.toStringHM().c_str());
  TEST_ASSERT_EQUAL_STRING("07 05", c.toStringHM(' ').c_str());
}

void test_time_moves_on() {
  Clock c = at(12, 59, 58);
  delay(1999);
  TEST_ASSERT_EQUAL_STRING("12:59:59", c.toStringHMS().c_str());
  delay(1);
  TEST_ASSERT_EQUAL_STRING("13:00:00", c.toStringHMS().c_str());
}

void test_passes_midnight() {
  Clock c = at(23, 59, 59);
  delay(1000);
  TEST_ASSERT_EQUAL_STRING("00:00:00", c.toStringHMS().c_str());
  TEST_ASSERT_EQUAL_INT(26, c.getTime().tm_mday);
}

void test_needs_update_until_set_and_when_old() {
  TEST_ASSERT_TRUE(Clock().needsUpdate(1000));
  Clock c = at(12, 0, 0);
  delay(999);
  TEST_ASSERT_FALSE(c.needsUpdate(1000));
  delay(1);
  TEST_ASSERT_TRUE(c.needsUpdate(1000));
  c = at(12, 0, 1);
  TEST_ASSERT_FALSE(c.needsUpdate(1000));
}

// On the ESP32, millis() starts again from 0 after about 49.7 days.
void test_time_is_right_when_millis_restarts() {
  fakeMillis() = 4294967295UL - 999;
  Clock c = at(12, 0, 0);
  fakeMillis() = 1000;
  TEST_ASSERT_EQUAL_STRING("12:00:02", c.toStringHMS().c_str());
  TEST_ASSERT_FALSE(c.needsUpdate(3000));
}

int main() {
  setenv("TZ", "UTC0", 1);
  tzset();
  UNITY_BEGIN();
  RUN_TEST(test_formats_with_leading_zeros);
  RUN_TEST(test_time_moves_on);
  RUN_TEST(test_passes_midnight);
  RUN_TEST(test_needs_update_until_set_and_when_old);
  RUN_TEST(test_time_is_right_when_millis_restarts);
  return UNITY_END();
}
