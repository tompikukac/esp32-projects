#include "influxdb_controller.h"
#include "logger.h"

InfluxController::InfluxController(const char* host, const char* org, const char* bucket, const char* token)
  : InfluxClient(host, org, token), _bucket(bucket) {}

boolean InfluxController::send(const TemperatureData& data, const String& name) {
    if (!isConnected()) {
        return false;
    }

    String payload = buildPayload(data, name);
    logger.println("Sending to InfluxDB: " + payload);
    return write(_bucket, payload);
}

String InfluxController::buildPayload(const TemperatureData& data, const String& name) {
    String safeName = name;
    safeName.replace(" ", "\\ ");
    String payload = "environment,name=" + safeName;
    bool firstField = true;

    if (!isnan(data.temperature)) {
        payload += (firstField ? " " : ",");
        payload += "temperature=" + String(data.temperature, 2);
        firstField = false;
    }

    if (!isnan(data.humidity)) {
        payload += (firstField ? " " : ",");
        payload += "humidity=" + String(data.humidity, 2);
        firstField = false;
    }

    if (!isnan(data.pressure)) {
        payload += (firstField ? " " : ",");
        payload += "pressure=" + String(data.pressure, 2);
        firstField = false;
    }

    if (!isnan(data.gas_resistance)) {
        payload += (firstField ? " " : ",");
        payload += "gas=" + String(data.gas_resistance, 2);
        firstField = false;
    }

    return payload;
}
