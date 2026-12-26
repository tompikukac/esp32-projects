#include <unity.h>
#include "wifi_controller.h"

void setUp() { WiFi = FakeWiFi(); WiFi.fakeConnectAfterMs = 1000; }
void tearDown() {}

void test_connects_with_the_configured_network() {
  WifiController wifi;
  TEST_ASSERT_TRUE(wifi.connect());
  TEST_ASSERT_TRUE(wifi.isConnected());
  TEST_ASSERT_EQUAL_STRING("test-network", WiFi.ssid.c_str());
  TEST_ASSERT_EQUAL_STRING("test-password", WiFi.password.c_str());
  TEST_ASSERT_FALSE_MESSAGE(WiFi.sleepEnabled, "Wi-Fi sleep makes the connection unstable");
}

void test_uses_the_fixed_address() {
  IPAddress ip(192, 168, 1, 57);
  TEST_ASSERT_TRUE(WifiController().connect(&ip));
  TEST_ASSERT_EQUAL_INT(1, WiFi.configCalls);
  TEST_ASSERT_EQUAL_STRING("192.168.1.57", WiFi.ip.toString().c_str());
  TEST_ASSERT_EQUAL_STRING("192.168.1.1", WiFi.gateway.toString().c_str());
  TEST_ASSERT_EQUAL_STRING("255.255.255.0", WiFi.subnet.toString().c_str());
}

void test_uses_an_automatic_address_otherwise() {
  IPAddress none(0, 0, 0, 0);
  WifiController().connect(nullptr);
  WifiController().connect(&none);
  TEST_ASSERT_EQUAL_INT(0, WiFi.configCalls);
}

void test_gives_up_after_15_seconds() {
  WiFi.fakeConnectAfterMs = 60000;
  unsigned long start = millis();
  TEST_ASSERT_FALSE(WifiController().connect());
  TEST_ASSERT_UINT32_WITHIN(1000, 15500, millis() - start);
}

void test_slow_connection_still_works() {
  WiFi.fakeConnectAfterMs = 14000;
  TEST_ASSERT_TRUE(WifiController().connect());
}

void test_disconnect_turns_wifi_off() {
  WifiController wifi;
  wifi.connect();
  wifi.disconnect();
  TEST_ASSERT_EQUAL_INT(WIFI_OFF, WiFi.currentMode);
}

void test_device_id_matches_the_config_file_names() {
  TEST_ASSERT_EQUAL_STRING("10003BDE5E90", WifiController().getDeviceId().c_str());
}

void test_wifi_stays_off_until_connect() {
  WifiController wifi;
  wifi.getDeviceId();
  TEST_ASSERT_EQUAL_INT(WIFI_OFF, WiFi.currentMode);
  wifi.connect();
  TEST_ASSERT_EQUAL_INT(WIFI_STA, WiFi.currentMode);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_connects_with_the_configured_network);
  RUN_TEST(test_uses_the_fixed_address);
  RUN_TEST(test_uses_an_automatic_address_otherwise);
  RUN_TEST(test_gives_up_after_15_seconds);
  RUN_TEST(test_slow_connection_still_works);
  RUN_TEST(test_disconnect_turns_wifi_off);
  RUN_TEST(test_device_id_matches_the_config_file_names);
  RUN_TEST(test_wifi_stays_off_until_connect);
  return UNITY_END();
}
