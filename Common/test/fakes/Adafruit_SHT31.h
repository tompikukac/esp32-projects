#pragma once
#include "fake_sensor_chip.h"
class Adafruit_SHT31 {
public:
  bool begin(uint8_t addr) { return fakeChip.begin(addr); }
  float readTemperature() { return fakeChip.readWorks ? fakeChip.temperature : NAN; }
  float readHumidity() { return fakeChip.readWorks ? fakeChip.humidity : NAN; }
};
