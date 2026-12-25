#include <unity.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <HTTPClient.h>
#include <Preferences.h>
#include "config/config_controller.h"

static const char* DEFAULTS = R"({"name":"default-device","deepSleepTimeInSec":300,"sensorType":"SHT40","Oled":false})";
static const char* DEVICE = R"({"name":"Kert","ip":"192.168.1.60","sensorType":"BME280"})";

// What the fake GitHub answers; an empty body means the download fails.
static std::string defaultFile, deviceFile;

void setUp() {
  fakePreferences.clear();
  defaultFile = DEFAULTS;
  deviceFile = DEVICE;
  fakeHttp = FakeHttp();
  fakeHttp.respond = [](const FakeRequest& r) {
    const std::string& body = r.url == "https://host/default.json" ? defaultFile : r.url == "https://host/ABC.json" ? deviceFile : "";
    return body.empty() ? FakeResponse{-1, ""} : FakeResponse{200, body};
  };
}
void tearDown() {}

static ConfigData download() { return ConfigController("ABC", "https://host/").forceLoad(); }

static void storeConfig() {
  ConfigData c;
  c.name = "Stored"; c.deepSleepTimeInSec = 120; c.ip = IPAddress(192, 168, 1, 99); c.sensorType = SensorType::SHT30; c.oled = true;
  ConfigStorage s;
  s.begin(); s.saveConfig(c); s.end();
}

static void assertConfig(const ConfigData& c, const char* name, unsigned long sleep, const char* ip, SensorType type, bool oled) {
  TEST_ASSERT_EQUAL_STRING(name, c.name.c_str());
  TEST_ASSERT_EQUAL_UINT32(sleep, c.deepSleepTimeInSec);
  TEST_ASSERT_EQUAL_STRING(ip, c.ip.toString().c_str());
  TEST_ASSERT_TRUE(type == c.sensorType);
  TEST_ASSERT_EQUAL(oled, c.oled);
}

// --- reading the JSON ---

void test_parse_all_settings() {
  ConfigData c;
  TEST_ASSERT_TRUE(c.parse(R"({"name":"Haloszoba ablak","deepSleepTimeInSec":60,"ip":"192.168.1.56","sensorType":"BME680","Oled":true})"));
  assertConfig(c, "Haloszoba ablak", 60, "192.168.1.56", SensorType::BME680, true);
}

void test_parse_keeps_settings_that_are_not_in_the_file() {
  ConfigData c;
  c.parse(DEFAULTS);
  c.parse(R"({"name":"PC"})");
  assertConfig(c, "PC", 300, "0.0.0.0", SensorType::SHT40, false);
  TEST_ASSERT_FALSE(c.hasStaticIP());
}

void test_parse_rejects_broken_json() {
  ConfigData c;
  c.parse(DEVICE);
  TEST_ASSERT_FALSE(c.parse("{\"name\":\"x\""));
  TEST_ASSERT_FALSE(c.parse("<html>error</html>"));
  TEST_ASSERT_EQUAL_STRING("Kert", c.name.c_str());
}

void test_real_device_files_are_valid() {
  int files = 0;
  for (auto& f : std::filesystem::directory_iterator("config/devices")) {
    if (f.path().extension() != ".json") continue;
    files++;
    std::stringstream text;
    text << std::ifstream(f.path()).rdbuf();
    std::string file = f.path().filename().string();
    ConfigData c;
    TEST_ASSERT_TRUE_MESSAGE(c.parse(String(text.str())), file.c_str());
    TEST_ASSERT_TRUE_MESSAGE(c.sensorType != SensorType::Unknown, file.c_str());
    TEST_ASSERT_GREATER_THAN_UINT32_MESSAGE(9, c.deepSleepTimeInSec, file.c_str());
    if (file != "default.json") {
      TEST_ASSERT_TRUE_MESSAGE(c.name != "default-device", file.c_str());
      TEST_ASSERT_TRUE_MESSAGE(c.hasStaticIP(), file.c_str());
      TEST_ASSERT_EQUAL_UINT_MESSAGE(12, f.path().stem().string().length(), file.c_str());
    }
  }
  TEST_ASSERT_GREATER_THAN_INT(1, files);
}

// --- storage ---

void test_storage_keeps_all_settings() {
  TEST_ASSERT_NULL(ConfigController("ABC", "https://host/").load());
  storeConfig();
  ConfigData* c = ConfigController("ABC", "https://host/").load();
  TEST_ASSERT_NOT_NULL(c);
  assertConfig(*c, "Stored", 120, "192.168.1.99", SensorType::SHT30, true);
}

// --- download with fallback ---

void test_download_combines_and_stores_both_files() {
  assertConfig(download(), "Kert", 300, "192.168.1.60", SensorType::BME280, false);
  assertConfig(*ConfigController("ABC", "https://host/").load(), "Kert", 300, "192.168.1.60", SensorType::BME280, false);
}

void test_download_replaces_the_stored_config() {
  storeConfig();
  assertConfig(download(), "Kert", 300, "192.168.1.60", SensorType::BME280, false);
}

void test_stored_config_is_used_when_github_is_unreachable() {
  storeConfig();
  defaultFile = deviceFile = "";
  assertConfig(download(), "Stored", 120, "192.168.1.99", SensorType::SHT30, true);
  TEST_ASSERT_EQUAL_UINT_MESSAGE(4, fakeHttp.requests.size(), "2 attempts per file");
}

void test_missing_defaults_come_from_the_stored_config() {
  storeConfig();
  defaultFile = "";
  assertConfig(download(), "Kert", 120, "192.168.1.60", SensorType::BME280, true);
}

void test_stored_config_is_used_when_the_device_file_fails() {
  for (const char* bad : {"", "{broken"}) {
    storeConfig();
    deviceFile = bad;
    assertConfig(download(), "Stored", 120, "192.168.1.99", SensorType::SHT30, true);
  }
}

void test_new_device_without_config_stores_nothing() {
  defaultFile = deviceFile = "";
  TEST_ASSERT_EQUAL_STRING("default-device", download().name.c_str());
  TEST_ASSERT_EQUAL_UINT_MESSAGE(10, fakeHttp.requests.size(), "5 attempts per file");
  TEST_ASSERT_TRUE(fakePreferences.empty());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parse_all_settings);
  RUN_TEST(test_parse_keeps_settings_that_are_not_in_the_file);
  RUN_TEST(test_parse_rejects_broken_json);
  RUN_TEST(test_real_device_files_are_valid);
  RUN_TEST(test_storage_keeps_all_settings);
  RUN_TEST(test_download_combines_and_stores_both_files);
  RUN_TEST(test_download_replaces_the_stored_config);
  RUN_TEST(test_stored_config_is_used_when_github_is_unreachable);
  RUN_TEST(test_missing_defaults_come_from_the_stored_config);
  RUN_TEST(test_stored_config_is_used_when_the_device_file_fails);
  RUN_TEST(test_new_device_without_config_stores_nothing);
  return UNITY_END();
}
