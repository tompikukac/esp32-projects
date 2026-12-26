#pragma once
#include <ArduinoJson.h>
#include <IPAddress.h>
#include <vector>
#include "sensor_type.h"
#include "temperature_sensor.h"

struct SensorConfig {
    String name;  // the name of its readings in InfluxDB
    SensorType type = SensorType::Unknown;
    TemperatureData offsets = TemperatureData(0, 0, 0);  // added to its readings, so that all sensors agree
};

class ConfigData {
public:
    String deviceName;  // used for log messages
    unsigned long deepSleepTimeInSec;
    IPAddress ip;
    bool oled;
    std::vector<SensorConfig> sensors;

    ConfigData();

    // Settings that are not in the JSON keep their value; "sensors" replaces the whole list.
    // Returns false and changes nothing if the JSON or one of the sensors is wrong.
    bool parse(const String& jsonStr);
    String toJson() const;
    String toString() const;
    bool hasStaticIP() const;
    // A device cannot work without a name and at least one sensor.
    bool isComplete() const;

private:
    static bool parseSensors(JsonVariantConst list, std::vector<SensorConfig>& result);
};
