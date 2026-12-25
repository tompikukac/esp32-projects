#include "temperature_sensor.h"
#include "sensor_math.h"
#include "logger.h"

bool TemperatureSensor::begin(int maxAttempts, uint32_t retryDelayMs) {
  started = false;
  for (int i = 1; i <= maxAttempts && !started; i++) {
    if (i > 1) delay(retryDelayMs);
    started = beginImpl();
    if (!started) logger.printf("Sensor start failed, try %d of %d\n", i, maxAttempts);
  }
  return started;
}

void TemperatureSensor::setOffsets(TemperatureData _offset) {
  this->offsetData = _offset;
}

bool TemperatureSensor::isStarted() const {
  return started;
}

bool TemperatureSensor::isPlausible(const TemperatureData& data) {
  return data.isValid()
      && missingOrInRange(data.temperature, -40, 85)
      && missingOrInRange(data.humidity, 0, 100)
      && missingOrInRange(data.pressure, 300, 1100);
}

TemperatureData TemperatureSensor::read() {
  if (!started) {
    return {};
  }

  float temperature[SAMPLE_COUNT], humidity[SAMPLE_COUNT], pressure[SAMPLE_COUNT], gas[SAMPLE_COUNT];
  int good = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {
    if (i > 0) delay(SAMPLE_DELAY_MS);

    TemperatureData sample = readImpl();
    if (!isPlausible(sample)) {
      logger.println("Sensor: bad sample dropped");
      continue;
    }
    temperature[good] = sample.temperature;
    humidity[good] = sample.humidity;
    pressure[good] = sample.pressure;
    gas[good] = sample.gas_resistance;
    good++;
  }

  if (good < MIN_GOOD_SAMPLES) {
    logger.printf("Sensor: only %d of %d samples were good\n", good, SAMPLE_COUNT);
    return {};
  }

  TemperatureData average(trimmedMean(temperature, good), trimmedMean(humidity, good),
                          trimmedMean(pressure, good), trimmedMean(gas, good));
  return average + offsetData;
}
