#include <unity.h>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <HTTPClient.h>
#include <Preferences.h>
#include "config/config_controller.h"

static const char* DEFAULTS = R"({"deepSleepTimeInSec":300,"oled":false})";
static const char* DEVICE = R"({"deviceName":"ESP Kert","ip":"192.168.1.60","sensors":[{"name":"Kert","type":"BME280"}]})";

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

static ConfigData* loadStored() { return ConfigController("ABC", "https://host/").load(); }

static SensorConfig sensor(const char* name, SensorType type, TemperatureData offsets = TemperatureData(0, 0, 0)) {
  SensorConfig s;
  s.name = name; s.type = type; s.offsets = offsets;
  return s;
}

static void storeConfig() {
  ConfigData c;
  c.deviceName = "Stored"; c.deepSleepTimeInSec = 120; c.ip = IPAddress(192, 168, 1, 99); c.oled = true;
  c.sensors = {sensor("A", SensorType::SHT30, TemperatureData(0.4, -2, 1.5)), sensor("B", SensorType::BME280)};
  ConfigStorage s;
  s.begin(); s.saveConfig(c); s.end();
}

static void assertDevice(const ConfigData& c, const char* name, unsigned long sleep, const char* ip, bool oled) {
  TEST_ASSERT_EQUAL_STRING(name, c.deviceName.c_str());
  TEST_ASSERT_EQUAL_UINT32(sleep, c.deepSleepTimeInSec);
  TEST_ASSERT_EQUAL_STRING(ip, c.ip.toString().c_str());
  TEST_ASSERT_EQUAL(oled, c.oled);
}

static void assertSensor(const SensorConfig& s, const char* name, SensorType type, float temperature, float humidity, float pressure) {
  TEST_ASSERT_EQUAL_STRING(name, s.name.c_str());
  TEST_ASSERT_TRUE(type == s.type);
  TEST_ASSERT_FLOAT_WITHIN(0.001, temperature, s.offsets.temperature);
  TEST_ASSERT_FLOAT_WITHIN(0.001, humidity, s.offsets.humidity);
  TEST_ASSERT_FLOAT_WITHIN(0.001, pressure, s.offsets.pressure);
}

static void assertStored(const ConfigData& c) {
  assertDevice(c, "Stored", 120, "192.168.1.99", true);
  TEST_ASSERT_EQUAL_UINT(2, c.sensors.size());
  assertSensor(c.sensors[0], "A", SensorType::SHT30, 0.4, -2, 1.5);
  assertSensor(c.sensors[1], "B", SensorType::BME280, 0, 0, 0);
}

static void assertKert(const ConfigData& c, unsigned long sleep = 300, bool oled = false) {
  assertDevice(c, "ESP Kert", sleep, "192.168.1.60", oled);
  TEST_ASSERT_EQUAL_UINT(1, c.sensors.size());
  assertSensor(c.sensors[0], "Kert", SensorType::BME280, 0, 0, 0);
}

// --- reading the JSON ---

void test_parse_all_settings() {
  ConfigData c;
  TEST_ASSERT_TRUE(c.parse(R"({"deviceName":"ESP 1","deepSleepTimeInSec":60,"ip":"192.168.1.56","oled":true,"sensors":[
    {"name":"Haloszoba ablak","type":"SHT40","temperatureOffset":-0.35,"humidityOffset":2},
    {"name":"Ajto","type":"BME680","pressureOffset":-0.5}]})"));
  assertDevice(c, "ESP 1", 60, "192.168.1.56", true);
  TEST_ASSERT_EQUAL_UINT(2, c.sensors.size());
  assertSensor(c.sensors[0], "Haloszoba ablak", SensorType::SHT40, -0.35, 2, 0);
  assertSensor(c.sensors[1], "Ajto", SensorType::BME680, 0, 0, -0.5);
  TEST_ASSERT_TRUE(c.isComplete());
}

void test_parse_keeps_settings_that_are_not_in_the_file() {
  ConfigData c;
  TEST_ASSERT_TRUE(c.parse(DEFAULTS));
  TEST_ASSERT_FALSE(c.isComplete());
  TEST_ASSERT_TRUE(c.parse(R"({"deviceName":"PC"})"));
  TEST_ASSERT_FALSE_MESSAGE(c.isComplete(), "no sensors yet");
  assertDevice(c, "PC", 300, "0.0.0.0", false);
  TEST_ASSERT_FALSE(c.hasStaticIP());
}

void test_parse_rejects_mistakes_and_changes_nothing() {
  for (const char* bad : {
         "{\"deviceName\":\"x\"",
         "<html>error</html>",
         R"({"deviceName":"x","sensors":[]})",
         R"({"deviceName":"x","sensors":"SHT40"})",
         R"({"deviceName":"x","sensors":[{"type":"SHT40"}]})",
         R"({"deviceName":"x","sensors":[{"name":"a"}]})",
         R"({"deviceName":"x","sensors":[{"name":"a","type":"sht40"}]})",
         R"({"deviceName":"x","sensors":[{"name":"a","type":"SHT40"},{"name":"a","type":"BME280"}]})",
         R"({"deviceName":"x","sensors":[{"name":"a","type":"SHT40"},{"name":"b","type":"SHT40"}]})",
         R"({"deviceName":"x","sensors":[{"name":"a","type":"SHT40"},{"name":"b","type":"SHT30"}]})"}) {
    ConfigData c;
    c.parse(DEFAULTS);
    c.parse(DEVICE);
    TEST_ASSERT_FALSE_MESSAGE(c.parse(bad), bad);
    assertKert(c);
  }
}

void test_real_device_files_are_valid() {
  int files = 0;
  std::set<std::string> names, addresses;
  for (auto& f : std::filesystem::directory_iterator("config/nodes")) {
    if (f.path().extension() != ".json") continue;
    files++;
    std::stringstream text;
    text << std::ifstream(f.path()).rdbuf();
    std::string file = f.path().filename().string();
    ConfigData c;
    TEST_ASSERT_TRUE_MESSAGE(c.parse(String(text.str())), file.c_str());
    TEST_ASSERT_GREATER_THAN_UINT32_MESSAGE(9, c.deepSleepTimeInSec, file.c_str());
    if (file == "default.json") continue;

    TEST_ASSERT_TRUE_MESSAGE(c.isComplete(), file.c_str());
    TEST_ASSERT_TRUE_MESSAGE(c.hasStaticIP(), file.c_str());
    TEST_ASSERT_TRUE_MESSAGE(addresses.insert(c.ip.toString().c_str()).second, "two devices have the same IP address");
    TEST_ASSERT_EQUAL_UINT_MESSAGE(12, f.path().stem().string().length(), file.c_str());
    for (const SensorConfig& s : c.sensors) {
      TEST_ASSERT_TRUE_MESSAGE(names.insert(s.name.c_str()).second, "two sensors have the same name");
      // larger offsets are more likely a typing mistake or a broken sensor
      TEST_ASSERT_FLOAT_WITHIN_MESSAGE(3, 0, s.offsets.temperature, file.c_str());
      TEST_ASSERT_FLOAT_WITHIN_MESSAGE(15, 0, s.offsets.humidity, file.c_str());
      TEST_ASSERT_FLOAT_WITHIN_MESSAGE(10, 0, s.offsets.pressure, file.c_str());
    }
  }
  TEST_ASSERT_GREATER_THAN_INT(1, files);
}

// --- storage ---

void test_storage_keeps_all_settings() {
  TEST_ASSERT_NULL(loadStored());
  storeConfig();
  ConfigData* c = loadStored();
  TEST_ASSERT_NOT_NULL(c);
  assertStored(*c);
}

void test_config_stored_by_the_old_code_is_ignored() {
  fakePreferences["name"] = "Kert";
  fakePreferences["sensorType"] = "BME280";
  TEST_ASSERT_NULL(loadStored());
}

void test_broken_stored_config_is_ignored() {
  fakePreferences["nodeConfig"] = "{broken";
  TEST_ASSERT_NULL(loadStored());
}

// --- download with fallback ---

void test_download_combines_and_stores_both_files() {
  assertKert(download());
  assertKert(*loadStored());
}

void test_download_replaces_the_stored_config() {
  storeConfig();
  assertKert(download());
  assertKert(*loadStored());
}

void test_stored_config_is_used_when_github_is_unreachable() {
  storeConfig();
  defaultFile = deviceFile = "";
  assertStored(download());
  TEST_ASSERT_EQUAL_UINT_MESSAGE(4, fakeHttp.requests.size(), "2 attempts per file");
}

void test_missing_defaults_come_from_the_stored_config() {
  storeConfig();
  defaultFile = "";
  assertKert(download(), 120, true);
}

void test_stored_config_is_used_when_the_device_file_fails() {
  for (const char* bad : {"", "{broken", R"({"deviceName":"no sensors"})"}) {
    storeConfig();
    deviceFile = bad;
    assertStored(download());
  }
}

void test_new_device_without_config_stores_nothing() {
  defaultFile = deviceFile = "";
  TEST_ASSERT_FALSE(download().isComplete());
  TEST_ASSERT_EQUAL_UINT_MESSAGE(10, fakeHttp.requests.size(), "5 attempts per file");
  TEST_ASSERT_TRUE(fakePreferences.empty());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parse_all_settings);
  RUN_TEST(test_parse_keeps_settings_that_are_not_in_the_file);
  RUN_TEST(test_parse_rejects_mistakes_and_changes_nothing);
  RUN_TEST(test_real_device_files_are_valid);
  RUN_TEST(test_storage_keeps_all_settings);
  RUN_TEST(test_config_stored_by_the_old_code_is_ignored);
  RUN_TEST(test_broken_stored_config_is_ignored);
  RUN_TEST(test_download_combines_and_stores_both_files);
  RUN_TEST(test_download_replaces_the_stored_config);
  RUN_TEST(test_stored_config_is_used_when_github_is_unreachable);
  RUN_TEST(test_missing_defaults_come_from_the_stored_config);
  RUN_TEST(test_stored_config_is_used_when_the_device_file_fails);
  RUN_TEST(test_new_device_without_config_stores_nothing);
  return UNITY_END();
}
