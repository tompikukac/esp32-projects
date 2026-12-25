#include <unity.h>
#include <HTTPClient.h>
#include "influxdb_controller.h"

static InfluxController influx("http://influx:8086", "org", "esp32", "token");

void setUp() { fakeHttp = FakeHttp(); WiFi = FakeWiFi(); }
void tearDown() {}

static const char* sent() {
  TEST_ASSERT_EQUAL_UINT(1, fakeHttp.requests.size());
  return fakeHttp.requests[0].body.c_str();
}

void test_message_with_all_values() {
  TEST_ASSERT_TRUE(influx.send(TemperatureData(21.456, 45, 1013.25, 12.5), "Haloszoba ablak"));
  TEST_ASSERT_EQUAL_STRING("environment,name=Haloszoba\\ ablak temperature=21.46,humidity=45.00,pressure=1013.25,gas=12.50", sent());
  TEST_ASSERT_EQUAL_STRING("http://influx:8086/api/v2/write?org=org&bucket=esp32&precision=s", fakeHttp.requests[0].url.c_str());
}

void test_missing_values_are_left_out() {
  influx.send(TemperatureData(-3.5, 45), "Kert");
  TEST_ASSERT_EQUAL_STRING("environment,name=Kert temperature=-3.50,humidity=45.00", sent());
}

void test_first_value_missing() {
  influx.send(TemperatureData(NAN, 45, 1013), "Kert");
  TEST_ASSERT_EQUAL_STRING("environment,name=Kert humidity=45.00,pressure=1013.00", sent());
}

void test_failures_are_reported() {
  fakeHttp.responseCode = 401;
  TEST_ASSERT_FALSE(influx.send(TemperatureData(20), "Kert"));
  setUp();
  WiFi.fakeStatus = WL_DISCONNECTED;
  TEST_ASSERT_FALSE(influx.send(TemperatureData(20), "Kert"));
  TEST_ASSERT_EQUAL_UINT(0, fakeHttp.requests.size());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_message_with_all_values);
  RUN_TEST(test_missing_values_are_left_out);
  RUN_TEST(test_first_value_missing);
  RUN_TEST(test_failures_are_reported);
  return UNITY_END();
}
