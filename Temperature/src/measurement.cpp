#include "measurement.h"
#include <Wire.h>
#include <esp_task_wdt.h>
#include "logger.h"
#include "sensor_factory.h"

static Measurement readSensor(const SensorConfig& config, StageTimer& timer) {
  Measurement result = {config.name, config.type, false, TemperatureData()};

  TemperatureSensor* sensor = createSensor(config.type, Wire);
  if (sensor) {
    sensor->setOffsets(config.offsets);
    result.started = sensor->begin();
  }
  timer.endStage("sensor start");

  if (result.started) {
    result.data = sensor->read();
    timer.endStage("sensor read");
  }
  delete sensor;

  logger.printf("%s: T: %.2f C, H: %.2f %%, P: %.2f hPa\n", result.name.c_str(),
                result.data.temperature, result.data.humidity, result.data.pressure);
  return result;
}

static SendResult sendMeasurement(const Measurement& measurement, const String& deviceName, InfluxController& influx) {
  if (!measurement.started) {
    influx.sendLog(measurement.name + ": sensor init failed!", deviceName);
    return SendResult::SensorNotStarted;
  }
  if (!measurement.data.isValid()) {
    influx.sendLog(measurement.name + ": " + SensorTypeHelper::sensorTypeToString(measurement.type) + " read failed", deviceName);
    return SendResult::ReadFailed;
  }
  if (!influx.send(measurement.data, measurement.name)) {
    logger.println("InfluxDB send failed");
    return SendResult::SendFailed;
  }
  return SendResult::Ok;
}

std::vector<Measurement> readSensors(const std::vector<SensorConfig>& sensors, StageTimer& timer) {
  std::vector<Measurement> results;
  for (const SensorConfig& sensor : sensors) {
    esp_task_wdt_reset();  // each sensor gets the full time
    results.push_back(readSensor(sensor, timer));
  }
  return results;
}

SendResult sendMeasurements(const std::vector<Measurement>& measurements, const String& deviceName, InfluxController& influx) {
  SendResult firstFailure = SendResult::Ok;
  for (const Measurement& measurement : measurements) {
    esp_task_wdt_reset();
    SendResult result = sendMeasurement(measurement, deviceName, influx);
    if (firstFailure == SendResult::Ok) firstFailure = result;
  }
  return firstFailure;
}
