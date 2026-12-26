#include <unity.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "influx_client.h"

static InfluxClient client("http://influx:8086", "myorg", "mytoken");

void setUp() {
  fakeHttp = FakeHttp();
  WiFi.fakeStatus = WL_CONNECTED;
}

void tearDown() {
  TEST_ASSERT_EQUAL_INT_MESSAGE(0, fakeHttp.open, "every connection must be closed");
}

static std::string sentBody() {
  TEST_ASSERT_EQUAL_UINT(1, fakeHttp.requests.size());
  return fakeHttp.requests[0].body;
}

static void assertWriteResult(bool expected, int code) {
  fakeHttp.responseCode = code;
  char message[32];
  snprintf(message, sizeof(message), "HTTP code %d", code);
  TEST_ASSERT_EQUAL_MESSAGE(expected, client.write("b", "m v=1"), message);
}

// --- write ---

void test_write_sends_the_right_request() {
  TEST_ASSERT_TRUE(client.write("mybucket", "environment,name=PC temperature=21.50"));

  std::string body = sentBody();
  FakeRequest& r = fakeHttp.requests[0];
  TEST_ASSERT_EQUAL_STRING("http://influx:8086/api/v2/write?org=myorg&bucket=mybucket&precision=s", r.url.c_str());
  TEST_ASSERT_EQUAL_STRING("Token mytoken", r.headers["Authorization"].c_str());
  TEST_ASSERT_EQUAL_STRING("text/plain", r.headers["Content-Type"].c_str());
  TEST_ASSERT_EQUAL_STRING("environment,name=PC temperature=21.50", body.c_str());
}

void test_write_succeeds_only_when_confirmed() {
  assertWriteResult(true, 200);
  assertWriteResult(true, 204);
  assertWriteResult(true, 299);
}

void test_write_fails_when_rejected() {
  for (int code : {199, 300, 400, 401, 404, 422, 500, 503}) assertWriteResult(false, code);
}

void test_write_fails_without_connection_to_influx() {
  assertWriteResult(false, -1);
  assertWriteResult(false, -11);
}

void test_write_sends_nothing_without_wifi() {
  WiFi.fakeStatus = WL_DISCONNECTED;
  TEST_ASSERT_FALSE(client.write("b", "m v=1"));
  TEST_ASSERT_EQUAL_UINT(0, fakeHttp.requests.size());
}

// --- sendLog ---

void test_log_goes_to_the_log_bucket() {
  TEST_ASSERT_TRUE(client.sendLog("hello", "PC"));
  TEST_ASSERT_EQUAL_STRING("logs,name=PC message=\"hello\"", sentBody().c_str());
  TEST_ASSERT_EQUAL_STRING("http://influx:8086/api/v2/write?org=myorg&bucket=esp32logs&precision=s", fakeHttp.requests[0].url.c_str());
}

void test_log_escapes_spaces_in_the_name() {
  client.sendLog("hello", "Haloszoba ablak");
  TEST_ASSERT_EQUAL_STRING("logs,name=Haloszoba\\ ablak message=\"hello\"", sentBody().c_str());
}

void test_log_escapes_commas_and_equals_signs_in_the_name() {
  client.sendLog("hello", "a,b=c");
  TEST_ASSERT_EQUAL_STRING("logs,name=a\\,b\\=c message=\"hello\"", sentBody().c_str());
}

void test_log_escapes_quotes_in_the_message() {
  client.sendLog("say \"hi\" now", "PC");
  TEST_ASSERT_EQUAL_STRING("logs,name=PC message=\"say \\\"hi\\\" now\"", sentBody().c_str());
}

void test_log_reports_rejection() {
  fakeHttp.responseCode = 400;
  TEST_ASSERT_FALSE(client.sendLog("hello", "PC"));
}

void test_log_sends_nothing_without_wifi() {
  WiFi.fakeStatus = WL_DISCONNECTED;
  TEST_ASSERT_FALSE(client.sendLog("hello", "PC"));
  TEST_ASSERT_EQUAL_UINT(0, fakeHttp.requests.size());
}

void test_log_bucket_can_be_changed() {
  InfluxClient dev("http://influx:8086", "org", "token", "other");
  dev.sendLog("hello", "PC");
  TEST_ASSERT_EQUAL_STRING("http://influx:8086/api/v2/write?org=org&bucket=other&precision=s", fakeHttp.requests.back().url.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_write_sends_the_right_request);
  RUN_TEST(test_write_succeeds_only_when_confirmed);
  RUN_TEST(test_write_fails_when_rejected);
  RUN_TEST(test_write_fails_without_connection_to_influx);
  RUN_TEST(test_write_sends_nothing_without_wifi);
  RUN_TEST(test_log_goes_to_the_log_bucket);
  RUN_TEST(test_log_escapes_spaces_in_the_name);
  RUN_TEST(test_log_escapes_commas_and_equals_signs_in_the_name);
  RUN_TEST(test_log_escapes_quotes_in_the_message);
  RUN_TEST(test_log_reports_rejection);
  RUN_TEST(test_log_sends_nothing_without_wifi);
  RUN_TEST(test_log_bucket_can_be_changed);
  return UNITY_END();
}
