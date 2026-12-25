#include <unity.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_task_wdt.h>
#include "internet_services.h"

static InternetServices net;

void setUp() {
  fakeHttp = FakeHttp();
  fakeNtp = FakeNtp();
  fakeWatchdogResets = 0;
  fakeHandshakeTimeoutSec = 120;
}
void tearDown() { TEST_ASSERT_EQUAL_INT_MESSAGE(0, fakeHttp.open, "every connection must be closed"); }

void test_download_returns_the_file() {
  fakeHttp.responseCode = 200;
  fakeHttp.responseBody = "{\"name\":\"PC\"}";
  String* r = net.getConfig("https://host/a.json");
  TEST_ASSERT_NOT_NULL(r);
  TEST_ASSERT_EQUAL_STRING("{\"name\":\"PC\"}", r->c_str());
  TEST_ASSERT_EQUAL_UINT(1, fakeHttp.requests.size());
  TEST_ASSERT_EQUAL_STRING("https://host/a.json", fakeHttp.requests[0].url.c_str());
}

void test_download_tries_again_after_failures() {
  fakeHttp.respond = [](const FakeRequest&) {
    return fakeHttp.requests.size() < 3 ? FakeResponse{-1, ""} : FakeResponse{200, "ok"};
  };
  TEST_ASSERT_NOT_NULL(net.getConfig("https://host/a.json"));
  TEST_ASSERT_EQUAL_UINT(3, fakeHttp.requests.size());
}

void test_download_gives_up_after_the_given_attempts() {
  for (int code : {-1, 404, 500}) {
    setUp();
    fakeHttp.responseCode = code;
    TEST_ASSERT_NULL(net.getConfig("https://host/a.json", 2));
    TEST_ASSERT_EQUAL_UINT(2, fakeHttp.requests.size());
  }
  setUp();
  fakeHttp.responseCode = 404;
  net.getConfig("https://host/a.json");
  TEST_ASSERT_EQUAL_UINT_MESSAGE(5, fakeHttp.requests.size(), "default number of attempts");
}

void test_empty_file_is_a_failure() {
  fakeHttp.responseCode = 200;
  TEST_ASSERT_NULL(net.getConfig("https://host/a.json", 2));
}

void test_download_that_cannot_start_is_a_failure() {
  fakeHttp.beginWorks = false;
  TEST_ASSERT_NULL(net.getConfig("https://host/a.json", 3));
  TEST_ASSERT_EQUAL_INT(3, fakeHttp.beginCalls);
}

void test_watchdog_is_reset_before_each_attempt() {
  fakeHttp.responseCode = -1;
  net.getConfig("https://host/a.json", 4);
  TEST_ASSERT_EQUAL_INT(4, fakeWatchdogResets);
}

void test_stalled_secure_connection_ends_before_the_watchdog() {
  fakeHttp.responseCode = 200;
  fakeHttp.responseBody = "ok";
  net.getConfig("https://host/a.json");
  TEST_ASSERT_TRUE(fakeHttp.requests[0].secureClient);
  TEST_ASSERT_LESS_THAN_UINT32(30, fakeHandshakeTimeoutSec);
  net.getConfig("http://host/a.json");
  TEST_ASSERT_FALSE(fakeHttp.requests[1].secureClient);
}

void test_time_waits_for_the_server() {
  fakeNtp.failures = 3;
  fakeNtp.time.tm_hour = 14;
  struct tm t = {};
  TEST_ASSERT_TRUE(net.getTime(t));
  TEST_ASSERT_EQUAL_INT(14, t.tm_hour);
  TEST_ASSERT_EQUAL_INT(4, fakeNtp.calls);
}

void test_time_gives_up_after_20_tries() {
  fakeNtp.failures = -1;
  struct tm t = {};
  t.tm_hour = 9;
  TEST_ASSERT_FALSE(net.getTime(t));
  TEST_ASSERT_EQUAL_INT(20, fakeNtp.calls);
  TEST_ASSERT_EQUAL_INT_MESSAGE(9, t.tm_hour, "the result must stay unchanged");
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_download_returns_the_file);
  RUN_TEST(test_download_tries_again_after_failures);
  RUN_TEST(test_download_gives_up_after_the_given_attempts);
  RUN_TEST(test_empty_file_is_a_failure);
  RUN_TEST(test_download_that_cannot_start_is_a_failure);
  RUN_TEST(test_watchdog_is_reset_before_each_attempt);
  RUN_TEST(test_stalled_secure_connection_ends_before_the_watchdog);
  RUN_TEST(test_time_waits_for_the_server);
  RUN_TEST(test_time_gives_up_after_20_tries);
  return UNITY_END();
}
