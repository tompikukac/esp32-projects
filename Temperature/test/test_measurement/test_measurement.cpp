#include <unity.h>
#include <HTTPClient.h>
#include <esp_task_wdt.h>
#include "fake_sensor_chip.h"
#include "measurement.h"

static InfluxController influx("http://influx:8086", "org", "esp32", "token");
static StageTimer timer;

void setUp() { fakeChip = FakeChip(); fakeHttp = FakeHttp(); WiFi = FakeWiFi(); fakeWatchdogResets = 0; timer = StageTimer(); }
void tearDown() {}

static SensorConfig sensor(const char* name, SensorType type, TemperatureData offsets = TemperatureData(0, 0, 0)) {
  SensorConfig s;
  s.name = name; s.type = type; s.offsets = offsets;
  return s;
}

static const std::vector<SensorConfig> TWO = {sensor("A", SensorType::SHT40), sensor("B", SensorType::BME280)};

static SendResult readAndSend(const std::vector<SensorConfig>& sensors) {
  return sendMeasurements(readSensors(sensors, timer), "ESP 1", influx);
}

static void assertRequest(size_t i, const char* bucket, const char* body) {
  TEST_ASSERT_TRUE_MESSAGE(i < fakeHttp.requests.size(), body);
  TEST_ASSERT_TRUE_MESSAGE(fakeHttp.requests[i].url.find(std::string("bucket=") + bucket + "&") != std::string::npos, body);
  TEST_ASSERT_EQUAL_STRING_LEN(body, fakeHttp.requests[i].body.c_str(), strlen(body));
}

void test_every_sensor_is_sent_under_its_own_name() {
  TEST_ASSERT_TRUE(SendResult::Ok == readAndSend(TWO));
  TEST_ASSERT_EQUAL_UINT(2, fakeHttp.requests.size());
  assertRequest(0, "esp32", "environment,name=A temperature=21.50,humidity=45.00");
  assertRequest(1, "esp32", "environment,name=B temperature=21.50,humidity=45.00,pressure=");
}

void test_each_sensor_has_its_own_offsets() {
  auto results = readSensors({sensor("A", SensorType::SHT40, TemperatureData(-0.5, 2, 0)), sensor("B", SensorType::BME280)}, timer);
  TEST_ASSERT_FLOAT_WITHIN(0.001, 21, results[0].data.temperature);
  TEST_ASSERT_FLOAT_WITHIN(0.001, 47, results[0].data.humidity);
  TEST_ASSERT_FLOAT_WITHIN(0.001, 21.5, results[1].data.temperature);
}

void test_a_sensor_that_does_not_start_does_not_stop_the_others() {
  fakeChip.beginFailures = 5;  // all tries of the first sensor
  TEST_ASSERT_TRUE(SendResult::SensorNotStarted == readAndSend(TWO));
  TEST_ASSERT_EQUAL_UINT(2, fakeHttp.requests.size());
  assertRequest(0, "esp32logs", "logs,name=ESP\\ 1 message=\"A: sensor init failed!\"");
  assertRequest(1, "esp32", "environment,name=B ");
}

void test_a_failed_reading_is_logged_and_not_sent() {
  fakeChip.readWorks = false;
  TEST_ASSERT_TRUE(SendResult::ReadFailed == readAndSend({sensor("A", SensorType::SHT40)}));
  TEST_ASSERT_EQUAL_UINT(1, fakeHttp.requests.size());
  assertRequest(0, "esp32logs", "logs,name=ESP\\ 1 message=\"A: SHT40 read failed\"");
}

void test_failed_sending_is_reported_and_the_rest_is_still_sent() {
  fakeHttp.respond = [](const FakeRequest&) { return FakeResponse{fakeHttp.requests.size() == 1 ? 500 : 204, ""}; };
  TEST_ASSERT_TRUE(SendResult::SendFailed == readAndSend(TWO));
  TEST_ASSERT_EQUAL_UINT(2, fakeHttp.requests.size());
}

void test_the_first_failure_is_returned() {
  auto results = readSensors(TWO, timer);
  results[0].data = TemperatureData();
  results[1].started = false;
  TEST_ASSERT_TRUE(SendResult::ReadFailed == sendMeasurements(results, "ESP 1", influx));
}

void test_reading_does_not_need_wifi() {
  WiFi.fakeStatus = WL_DISCONNECTED;
  auto results = readSensors(TWO, timer);
  TEST_ASSERT_TRUE(results[0].data.isValid() && results[1].data.isValid());
  TEST_ASSERT_EQUAL_UINT(0, fakeHttp.requests.size());
}

void test_each_sensor_gets_the_full_watchdog_time() {
  readSensors(TWO, timer);
  TEST_ASSERT_EQUAL_INT(2, fakeWatchdogResets);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_every_sensor_is_sent_under_its_own_name);
  RUN_TEST(test_each_sensor_has_its_own_offsets);
  RUN_TEST(test_a_sensor_that_does_not_start_does_not_stop_the_others);
  RUN_TEST(test_a_failed_reading_is_logged_and_not_sent);
  RUN_TEST(test_failed_sending_is_reported_and_the_rest_is_still_sent);
  RUN_TEST(test_the_first_failure_is_returned);
  RUN_TEST(test_reading_does_not_need_wifi);
  RUN_TEST(test_each_sensor_gets_the_full_watchdog_time);
  return UNITY_END();
}
