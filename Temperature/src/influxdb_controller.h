#pragma once
#include <Arduino.h>
#include "sensor/temperature_sensor.h"

class InfluxController {
public:
  InfluxController(const char* host, const char* org, const char* bucket, const char* token);

  boolean send(const TemperatureData& data, const String& name);
  boolean sendLog(const String& message, const String& name);

private:
  const char* _host;
  const char* _org;
  const char* _bucket;
  const char* _token;

  String buildPayload(const TemperatureData& data, const String& name);
  String buildLogPayload(const String& message, const String& name);
};
