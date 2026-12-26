#include "config_data.h"
#include "logger.h"

static const size_t JSON_BUFFER_SIZE = 4096;

ConfigData::ConfigData()
    : deviceName(""), deepSleepTimeInSec(599), ip(0, 0, 0, 0), oled(false) {}

bool ConfigData::parse(const String& jsonStr) {
    DynamicJsonDocument doc(JSON_BUFFER_SIZE);
    DeserializationError error = deserializeJson(doc, jsonStr);
    if (error) {
        logger.printf("Config: cannot read the JSON: %s\n", error.c_str());
        return false;
    }

    if (doc.containsKey("sensors")) {
        std::vector<SensorConfig> list;
        if (!parseSensors(doc["sensors"], list)) {
            return false;
        }
        sensors = list;
    }

    if (doc.containsKey("deviceName")) {
        deviceName = String(doc["deviceName"] | "");
    }

    if (doc.containsKey("deepSleepTimeInSec")) {
        deepSleepTimeInSec = doc["deepSleepTimeInSec"].as<unsigned long>();
    }

    if (doc.containsKey("ip")) {
        ip.fromString(doc["ip"] | "");
    }

    if (doc.containsKey("oled")) {
        oled = doc["oled"].as<bool>();
    }

    return true;
}

bool ConfigData::parseSensors(JsonVariantConst list, std::vector<SensorConfig>& result) {
    for (JsonVariantConst item : list.as<JsonArrayConst>()) {
        SensorConfig sensor;
        sensor.name = String(item["name"] | "");
        sensor.type = SensorTypeHelper::sensorTypeFromString(item["type"] | "");
        sensor.offsets.temperature = item["temperatureOffset"] | 0.0f;
        sensor.offsets.humidity = item["humidityOffset"] | 0.0f;
        sensor.offsets.pressure = item["pressureOffset"] | 0.0f;

        if (sensor.name.length() == 0 || sensor.type == SensorType::Unknown) {
            logger.println("Config: every sensor needs a name and a known type");
            return false;
        }
        for (const SensorConfig& other : result) {
            if (other.name == sensor.name) {
                logger.println("Config: two sensors have the name " + sensor.name);
                return false;
            }
            if (SensorTypeHelper::i2cAddress(other.type) == SensorTypeHelper::i2cAddress(sensor.type)) {
                logger.println("Config: " + other.name + " and " + sensor.name + " have the same I2C address");
                return false;
            }
        }
        result.push_back(sensor);
    }

    if (result.empty()) {
        logger.println("Config: the sensor list is empty");
        return false;
    }
    return true;
}

String ConfigData::toJson() const {
    DynamicJsonDocument doc(JSON_BUFFER_SIZE);
    doc["deviceName"] = deviceName;
    doc["deepSleepTimeInSec"] = deepSleepTimeInSec;
    doc["ip"] = ip.toString();
    doc["oled"] = oled;
    JsonArray list = doc.createNestedArray("sensors");
    for (const SensorConfig& sensor : sensors) {
        JsonObject item = list.createNestedObject();
        item["name"] = sensor.name;
        item["type"] = SensorTypeHelper::sensorTypeToString(sensor.type);
        item["temperatureOffset"] = sensor.offsets.temperature;
        item["humidityOffset"] = sensor.offsets.humidity;
        item["pressureOffset"] = sensor.offsets.pressure;
    }

    String json;
    serializeJson(doc, json);
    return json;
}

String ConfigData::toString() const {
    return toJson();
}

bool ConfigData::hasStaticIP() const {
    return ip != IPAddress(0,0,0,0);
}

bool ConfigData::isComplete() const {
    return deviceName.length() > 0 && !sensors.empty();
}
