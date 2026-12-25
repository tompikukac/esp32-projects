#pragma once
#include "fake_sensor_chip.h"
class Adafruit_BME280 {
public:
  enum sensor_mode { MODE_NORMAL };
  enum sensor_sampling { SAMPLING_X8 };
  enum sensor_filter { FILTER_X4 };
  enum standby_duration { STANDBY_MS_125 };
  bool begin(uint8_t addr, TwoWire*) { return fakeChip.begin(addr); }
  void setSampling(sensor_mode, sensor_sampling, sensor_sampling, sensor_sampling, sensor_filter, standby_duration) {}
  float readTemperature() { return fakeChip.readWorks ? fakeChip.temperature : NAN; }
  float readHumidity() { return fakeChip.readWorks ? fakeChip.humidity : NAN; }
  float readPressure() { return fakeChip.readWorks ? fakeChip.pressurePa : NAN; }
};
