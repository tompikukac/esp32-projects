#include <unity.h>
#include "logger.h"
#include "stage_timer.h"

void setUp() { Serial = FakeSerial(); logger = Logger(); fakeMillis() = 0; }
void tearDown() {}

void test_prints_when_a_computer_listens() {
  Serial.connected = true;
  logger.begin(115200, 5000);
  logger.println("hello");
  logger.printf("%d %s", 42, std::string(300, 'x').c_str());
  TEST_ASSERT_EQUAL_STRING(("hello\n42 " + std::string(300, 'x')).c_str(), Serial.output.c_str());
  TEST_ASSERT_LESS_THAN_UINT32(100, millis());
}

void test_silent_and_limited_wait_when_nobody_listens() {
  logger.begin(115200, 5000);
  logger.println("hello");
  logger.printf("%d", 42);
  TEST_ASSERT_FALSE(logger.enabled());
  TEST_ASSERT_EQUAL_STRING("", Serial.output.c_str());
  TEST_ASSERT_UINT32_WITHIN(50, 5000, millis());
}

void test_silent_after_end() {
  Serial.connected = true;
  logger.begin();
  logger.end();
  logger.println("hello");
  TEST_ASSERT_EQUAL_STRING("", Serial.output.c_str());
}

void test_stage_timer() {
  fakeMillis() = 0;
  StageTimer timer;
  delay(2200);
  timer.endStage("start");
  delay(1500);
  timer.endStage("wifi");
  timer.endStage("send");
  delay(100);  // after the last stage, not counted
  TEST_ASSERT_EQUAL_STRING("start 2200 ms, wifi 1500 ms, send 0 ms, total 3700 ms", timer.summary().c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_prints_when_a_computer_listens);
  RUN_TEST(test_silent_and_limited_wait_when_nobody_listens);
  RUN_TEST(test_silent_after_end);
  RUN_TEST(test_stage_timer);
  return UNITY_END();
}
