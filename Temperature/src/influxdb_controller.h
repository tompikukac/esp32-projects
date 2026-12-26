#pragma once
#include <Arduino.h>
#include "influx_client.h"
#include "temperature_sensor.h"

// Sends temperature readings. Logging comes from InfluxClient.
class InfluxController : public InfluxClient {
public:
  InfluxController(const char* host, const char* org, const char* bucket, const char* token,
                   const char* logBucket = "esp32logs");

  boolean send(const TemperatureData& data, const String& name);

private:
  const char* _bucket;

  String buildPayload(const TemperatureData& data, const String& name);
};
