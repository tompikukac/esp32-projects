#pragma once
#include <Arduino.h>
#include <vector>
#include "config/config_data.h"
#include "influxdb_controller.h"
#include "stage_timer.h"
#include "temperature_sensor.h"

// The result of reading one sensor.
struct Measurement {
  String name;
  SensorType type;
  bool started;          // false if the sensor did not answer
  TemperatureData data;  // not valid if the sensor did not start or the reading failed
};

enum class SendResult { Ok, SensorNotStarted, ReadFailed, SendFailed };

// Reads every sensor and applies its offsets. Returns one result per sensor, also for failed ones.
std::vector<Measurement> readSensors(const std::vector<SensorConfig>& sensors, StageTimer& timer);

// Sends every reading, or a log message for a failed sensor. Needs Wi-Fi.
// A failure does not stop the others. Returns the first failure, or Ok.
SendResult sendMeasurements(const std::vector<Measurement>& measurements, const String& deviceName, InfluxController& influx);
