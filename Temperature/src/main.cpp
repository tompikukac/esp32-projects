#include <Arduino.h>
#include "esp32_c3_zero_led.h"

#include "wifi_controller.h"
#include "deepsleep.h"
#include "config/config_data.h"
#include "config/config_controller.h"
#include "secrets.h"  // in the repo root
#include "network_settings.h"
#include "environment.h"
#include "influxdb_controller.h"
#include "logger.h"
#include "stage_timer.h"
#include <esp_task_wdt.h>
#include "oled_display.h"
#include "measurement.h"
#include <WiFi.h>
#include <vector>

#define CONFIG_ROOT "https://raw.githubusercontent.com/tompikukac/esp32-projects/main/Temperature/config/nodes/"

InfluxController influx(INFLUX_URL, "szlab", READINGS_BUCKET, INFLUX_TOKEN, LOGS_BUCKET);

Esp32C3ZeroLed statusLed(10,4);

WifiController wifi;
ConfigData config;
DeepSleep deepSleep;
StageTimer timer;

// Failed Wi-Fi connections not reported yet. Survives deep sleep, but not a reset or power loss.
RTC_DATA_ATTR static uint32_t unreportedWifiFailures = 0;

// True after a power-up or reset, until the config was downloaded. Survives deep sleep, so the
// download is not forgotten if Wi-Fi fails at power-up.
RTC_DATA_ATTR static bool downloadDue = true;
// BME280Sensor sensor(4, 5);

OledDisplay oled;

void goToDeepSleep(const LedColor* color, uint32_t sleepSeconds) {
  if (color == nullptr) {
    statusLed.off();
  } else {
    statusLed.setColor(*color);
  }
  wifi.disconnect();
  delay(500);

  timer.endStage("end");
  logger.println("Timing: " + timer.summary());
  deepSleep.sleepInSec(sleepSeconds);
}

// Waits longer after each failure in a row, up to the normal sleep time.
void sleepAfterFailure(const LedColor* color, uint32_t normalSleepSeconds) {
  goToDeepSleep(color, deepSleep.nextRetryDelaySec(normalSleepSeconds));
}
#define BOOT_BUTTON_GPIO 0

// The device ID is used until a config is loaded.
String logName() {
  return config.isComplete() ? config.deviceName : wifi.getDeviceId();
}

uint32_t normalSleepSec() {
  return FIXED_SLEEP_SEC > 0 ? FIXED_SLEEP_SEC : config.deepSleepTimeInSec;
}

// --- steps of a wake, in the order of setup() ---

// Restarts the device if it does not go to sleep, or reset the timer, within 60 seconds.
void startWatchdog() {
  esp_task_wdt_init(60, true);
  esp_task_wdt_add(NULL);
}

// The waits give VS Code time to upload new code before the device sleeps again (see TODO.md).
void waitForUploadAndSerial() {
  delay(200);
  statusLed.begin();
  statusLed.setColor(Colors::Magenta);

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  bool powerUp = cause == ESP_SLEEP_WAKEUP_UNDEFINED;
  if (powerUp) {
    uint32_t delayMs = esp_random() % 5000;
    delay(12000 + delayMs);
  } else {
    delay(2000);
  }
  timer.endStage("start");

  logger.begin(115200, 5000);
  timer.endStage("serial");

  statusLed.setColor(Colors::Green);
  logger.println("TEMPERATURE (" ENVIRONMENT_NAME ")");
  logger.printf("Wakeup cause: %d, power-up: %d\n", cause, powerUp);
}

// Returns false if there is no stored config.
bool loadStoredConfig() {
  ConfigData* stored = ConfigController(wifi.getDeviceId(), CONFIG_ROOT).load();
  if (stored == nullptr) {
    return false;
  }
  config = *stored;
  return true;
}

// Goes to sleep if there is no connection.
void connectWifi() {
  logger.println("WiFi connecting...");
  bool connected = wifi.connect(&config.ip);
  timer.endStage("wifi");
  if (!connected) {
    unreportedWifiFailures++;  // cannot be sent without Wi-Fi, so it is reported after the next connection
    logger.println("WiFi connection failed");
    sleepAfterFailure(&Colors::Blue, normalSleepSec());
  }
  delay(2000);
  timer.endStage("wifi wait");

  if (unreportedWifiFailures > 0 &&
      influx.sendLog("WiFi connection failed, times: " + String(unreportedWifiFailures), logName())) {
    unreportedWifiFailures = 0;  // kept if sending failed, so it is tried again on the next wake
  }
}

// Goes to sleep if there is no usable config.
void downloadConfig() {
  influx.sendLog("Force loading config", logName());
  config = ConfigController(wifi.getDeviceId(), CONFIG_ROOT).forceLoad();
  downloadDue = false;
  esp_task_wdt_reset();  // downloads can be slow, give the measurement its full time

  if (!config.isComplete()) {
    influx.sendLog("not able to load config for: " + wifi.getDeviceId(), "default-device");
    goToDeepSleep(&Colors::Yellow, 60);
  }
}

void startOled() {
  oled.begin();
  oled.setFont(u8g2_font_timB24_tf);
  logger.println("OLED initialized");
}

void showOnOled(const TemperatureData& data) {
  oled.setText(String(data.temperature, 2), 0, 30);
  oled.show();
}

// Needs only the config, not Wi-Fi. The OLED shows the first sensor.
std::vector<Measurement> measure() {
  logger.println("Config: " + config.toString());
  if (config.oled) startOled();
  timer.endStage("config");

  std::vector<Measurement> measurements = readSensors(config.sensors, timer);
  if (config.oled && measurements[0].data.isValid()) showOnOled(measurements[0].data);
  return measurements;
}

const LedColor* failureColor(SendResult result) {
  return result == SendResult::ReadFailed ? &Colors::Lime : &Colors::Red;
}

// Goes to sleep if a sensor or sending failed.
void send(const std::vector<Measurement>& measurements) {
  SendResult result = sendMeasurements(measurements, config.deviceName, influx);
  timer.endStage("send");

  if (result != SendResult::Ok) {
    sleepAfterFailure(failureColor(result), normalSleepSec());
  }
  deepSleep.clearFailures();
}

void blinkSuccess() {
  statusLed.setColor(Colors::Green);
  delay(200);
  statusLed.setColor(Colors::Black);
  delay(200);
  statusLed.setColor(Colors::Green);
  delay(200);
  statusLed.off();
  delay(100);
}

// One wake: read, send, sleep. Steps that fail go to sleep themselves, so the rest does not run.
void setup() {
  startWatchdog();
  waitForUploadAndSerial();

  std::vector<Measurement> measurements;
  bool hasConfig = loadStoredConfig();

  if (hasConfig && !downloadDue) {
    measurements = measure();  // before Wi-Fi warms the board
    connectWifi();
  } else {
    connectWifi();
    downloadConfig();         // tells us which sensors there are
    measurements = measure();
  }

  send(measurements);
  blinkSuccess();
  // delay(config.deepSleepTimeInSec * 1000);
  goToDeepSleep(nullptr, normalSleepSec());
}

void loop() {
    // Not used
}
