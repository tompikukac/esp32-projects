#include <Arduino.h>
#include "esp32_c3_zero_led.h"

#include "wifi_controller.h"
#include "deepsleep.h"
#include "config/config_data.h"
#include "config/config_controller.h"
#include "secrets.h"  // in the repo root
#include "network_settings.h"
#include "influxdb_controller.h"
#include "logger.h"
#include "stage_timer.h"
#include <esp_task_wdt.h>
#include "oled_display.h"
#include "temperature_sensor.h"
#include "sensor_factory.h"
#include <WiFi.h>
#include <vector>

#define CONFIG_ROOT "https://raw.githubusercontent.com/tompikukac/esp32-projects/main/Temperature/config/nodes/"

InfluxController influx(INFLUX_URL, "szlab", "esp32", INFLUX_TOKEN);

Esp32C3ZeroLed statusLed(10,4);

WifiController* wifi;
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
  wifi->disconnect();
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

struct Measurement {
  String name;
  SensorType type;
  bool started;
  TemperatureData data;
};

// Needs only the config, not Wi-Fi. The OLED shows the first sensor.
std::vector<Measurement> readSensors() {
  std::vector<Measurement> results;

  logger.println("Config: " + config.toString());
  if (config.oled) {
    oled.begin();
    oled.setFont(u8g2_font_timB24_tf);
    logger.println("OLED initialized");
  }
  timer.endStage("config");

  for (const SensorConfig& sensorConfig : config.sensors) {
    esp_task_wdt_reset();  // each sensor gets the full time
    Measurement result = {sensorConfig.name, sensorConfig.type, false, TemperatureData()};

    TemperatureSensor* sensor = createSensor(sensorConfig.type, Wire);
    if (sensor) {
      sensor->setOffsets(sensorConfig.offsets);
      result.started = sensor->begin();
    }
    timer.endStage("sensor start");

    if (result.started) {
      result.data = sensor->read();
      timer.endStage("sensor read");
    }
    logger.printf("%s: T: %.2f C, H: %.2f %%, P: %.2f hPa\n", result.name.c_str(),
                  result.data.temperature, result.data.humidity, result.data.pressure);

    if (config.oled && results.empty() && result.data.isValid()) {
      oled.setText(String(result.data.temperature, 2), 0, 30);
      oled.show();
    }
    results.push_back(result);
  }
  return results;
}

// Sends a reading, or a log message if there is none. Needs Wi-Fi.
// Returns nullptr if all went well, or the LED color of the failure.
const LedColor* sendResult(const Measurement& result) {
  if (!result.started) {
    influx.sendLog(result.name + ": sensor init failed!", config.deviceName);
    return &Colors::Red;
  }
  if (!result.data.isValid()) {
    influx.sendLog(result.name + ": " + SensorTypeHelper::sensorTypeToString(result.type) + " read failed", config.deviceName);
    return &Colors::Lime;
  }
  if (!influx.send(result.data, result.name)) {
    logger.println("InfluxDB send failed");
    return &Colors::Red;
  }
  return nullptr;
}

void setup() {
  // 1. Start the Watchdog immediately
  // If we don't reach the deep_sleep_start within X, REBOOT
  esp_task_wdt_init(60, true); 
  esp_task_wdt_add(NULL);

  delay(200);
  statusLed.begin();
  statusLed.setColor(Colors::Magenta);
 
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  bool forceLoad = (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_UNDEFINED);

  if (forceLoad) {
    uint32_t delayMs = esp_random() % 5000;
    delay(12000 + delayMs);
  } else {
    delay(2000);
  }

  timer.endStage("start");
  logger.begin(115200, 5000);
  timer.endStage("serial");
  statusLed.setColor(Colors::Green); 
  logger.println("TEMPERATURE");

  logger.printf("Wakeup cause: %d, forceLoad: %d\n", cause, forceLoad);
  
  wifi = new WifiController();  // needed for the device ID below

  logger.println("Getting configs...");
  ConfigController configCtrl(wifi->getDeviceId(), String(CONFIG_ROOT));
  ConfigData* cfg = configCtrl.load();
  String logName = cfg ? cfg->deviceName : wifi->getDeviceId();  // until the config is loaded
  
  // Without a stored config we do not know the sensors yet, so Wi-Fi and the download come first.
  // Otherwise read the sensors first, before Wi-Fi warms the board.
  bool needsDownload = cfg == nullptr || downloadDue;
  std::vector<Measurement> results;
  if (!needsDownload) {
    config = *cfg;
    results = readSensors();
  }

  // WIFI
  logger.println("WiFi connecting...");
  bool connected = wifi->connect(cfg ? &cfg->ip : nullptr);
  timer.endStage("wifi");
  if (!connected) {
      unreportedWifiFailures++;  // cannot be sent without Wi-Fi, so it is reported after the next connection
      logger.println("WiFi connection failed");
      sleepAfterFailure(&Colors::Blue, cfg ? cfg->deepSleepTimeInSec : config.deepSleepTimeInSec);
  }
  delay(2000);  
  timer.endStage("wifi wait");
  if (unreportedWifiFailures > 0 &&
      influx.sendLog("WiFi connection failed, times: " + String(unreportedWifiFailures), logName)) {
    unreportedWifiFailures = 0;  // kept if sending failed, so it is tried again on the next wake
  }
  if (needsDownload) {
    influx.sendLog("Force loading config", logName);
    config = configCtrl.forceLoad();
    downloadDue = false;
    esp_task_wdt_reset();  // downloads can be slow, give the measurement its full time

    if (!config.isComplete()) {
      influx.sendLog("not able to load config for: " + wifi->getDeviceId(), "default-device");
      goToDeepSleep(&Colors::Yellow, 60);
    }
    results = readSensors();
  }

  // A failed sensor does not stop the others.
  const LedColor* failure = nullptr;
  for (const Measurement& result : results) {
    esp_task_wdt_reset();
    const LedColor* color = sendResult(result);
    if (failure == nullptr) failure = color;
  }
  timer.endStage("send");
  if (failure != nullptr) {
    sleepAfterFailure(failure, config.deepSleepTimeInSec);
  }

  deepSleep.clearFailures();

  statusLed.setColor(Colors::Green);
  delay(200); 
  statusLed.setColor(Colors::Black);
  delay(200); 
  statusLed.setColor(Colors::Green);
  delay(200); 
  statusLed.off();
  delay(100); 

  // delay(config.deepSleepTimeInSec * 1000);
  goToDeepSleep(nullptr, config.deepSleepTimeInSec);
}

void loop() {
    // Not used
}
