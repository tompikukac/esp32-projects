#pragma once
#include "fake_sensor_chip.h"
enum { SHT4X_HIGH_PRECISION, SHT4X_NO_HEATER };
struct sensors_event_t { float temperature = 0; float relative_humidity = 0; };
class Adafruit_SHT4x {
public:
  bool begin(TwoWire*) { return fakeChip.begin(); }
  void setPrecision(int) {}
  void setHeater(int) {}
  bool getEvent(sensors_event_t* h, sensors_event_t* t) {
    if (!fakeChip.readWorks) return false;
    h->relative_humidity = fakeChip.humidity; t->temperature = fakeChip.temperature;
    return true;
  }
};
