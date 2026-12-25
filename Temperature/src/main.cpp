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
#include <esp_task_wdt.h>
#include "oled_display.h"
#include "temperature_sensor.h"
#include "sensor_factory.h"
#include <WiFi.h>

#define CONFIG_ROOT "https://raw.githubusercontent.com/tompikukac/esp32-projects/main/Temperature/config/devices/"

InfluxController influx(INFLUX_URL, "szlab", "esp32", INFLUX_TOKEN);

Esp32C3ZeroLed statusLed(10,4);

WifiController* wifi;
ConfigData config;
DeepSleep deepSleep;

// Failed Wi-Fi connections not reported yet. Survives deep sleep, but not a reset or power loss.
RTC_DATA_ATTR static uint32_t unreportedWifiFailures = 0;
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

  deepSleep.sleepInSec(sleepSeconds);
}

// Waits longer after each failure in a row, up to the normal sleep time.
void sleepAfterFailure(const LedColor* color, uint32_t normalSleepSeconds) {
  goToDeepSleep(color, deepSleep.nextRetryDelaySec(normalSleepSeconds));
}
#define BOOT_BUTTON_GPIO 0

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

  logger.begin(115200, 5000);
  statusLed.setColor(Colors::Green); 
  logger.println("TEMPERATURE");

  logger.printf("Wakeup cause: %d, forceLoad: %d\n", cause, forceLoad);
  
  wifi = new WifiController();  // needed for the device ID below

  logger.println("Getting configs...");
  ConfigController configCtrl(wifi->getDeviceId(), String(CONFIG_ROOT));
  ConfigData* cfg = configCtrl.load();
  String logName = cfg ? cfg->name : wifi->getDeviceId();  // until the config is loaded
  
  // WIFI
  logger.println("WiFi connecting...");
  if (!wifi->connect(cfg ? &cfg->ip : nullptr)) {
      unreportedWifiFailures++;  // cannot be sent without Wi-Fi, so it is reported after the next connection
      logger.println("WiFi connection failed");
      sleepAfterFailure(&Colors::Blue, cfg ? cfg->deepSleepTimeInSec : config.deepSleepTimeInSec);
  }
  delay(2000);  
  if (unreportedWifiFailures > 0 &&
      influx.sendLog("WiFi connection failed, times: " + String(unreportedWifiFailures), logName)) {
    unreportedWifiFailures = 0;  // kept if sending failed, so it is tried again on the next wake
  }
  if (cfg == nullptr || forceLoad) {
    influx.sendLog("Force loading config", logName);
    config = configCtrl.forceLoad();
    esp_task_wdt_reset();  // downloads can be slow, give the measurement its full time
  } else {
    config = *cfg;
  }

  if (config.name == "default-device") {
    influx.sendLog("not able to load config for: " + wifi->getDeviceId(), "default-device");
    goToDeepSleep(&Colors::Yellow, 60);
  }
  logger.println("Config: " + config.toString());
  delay(50); 


  logger.println("Config loaded");
  if (config.oled)
  {
    oled.begin();
    oled.setFont(u8g2_font_timB24_tf);
    logger.println("OLED initialized");
  }
  TemperatureSensor* sensor = createSensor(config.sensorType, Wire);
  
// TemperatureSensor* sensor = createSensor(SensorType::SHT40, Wire);

  // SENSOR
  if (!sensor || !sensor->begin()) {
  // if (!sensor.begin()) {
    influx.sendLog("sensor init failed!", config.name);
    sleepAfterFailure(&Colors::Red, config.deepSleepTimeInSec);
  }
  logger.println("Sensor ready");
 
  // Read sensor
  TemperatureData data = sensor->read();

  String tempStr = String(data.temperature, 2);
  String humidityStr = String(data.humidity, 0) + "%";
  logger.println("TEMP:" + tempStr + " HUM:" + humidityStr);

  if (!data.isValid()) {
    influx.sendLog(String(SensorTypeHelper::sensorTypeToString(config.sensorType)) + " read failed", config.name);
    sleepAfterFailure(&Colors::Lime, config.deepSleepTimeInSec);
  }
  logger.printf("T: %.2f C, H: %.2f %%, P: %.2f hPa\n", data.temperature, data.humidity, data.pressure);

  if (config.oled)
  {
    String tempStr = String(data.temperature, 2);
    oled.setText(tempStr, 0, 30);
    oled.show();
  }

  // Send to InfluxDB
  if(! influx.send(data, config.name)) {
    logger.println("InfluxDB send failed");
    sleepAfterFailure(&Colors::Red, config.deepSleepTimeInSec);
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
