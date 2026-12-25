#pragma once
#include "fake_sensor_chip.h"
enum { BME680_OS_1X, BME680_OS_2X, BME680_OS_4X, BME680_OS_8X, BME680_FILTER_SIZE_0, BME680_FILTER_SIZE_3 };
class Adafruit_BME680 {
public:
  float temperature = 0, humidity = 0, pressure = 0, gas_resistance = 0;
  bool begin(uint8_t addr, TwoWire*) { return fakeChip.begin(addr); }
  void setTemperatureOversampling(int) {}
  void setHumidityOversampling(int) {}
  void setPressureOversampling(int) {}
  void setIIRFilterSize(int) {}
  void setGasHeater(int, int) {}
  bool performReading() {
    fakeChip.measurements++;
    if (!fakeChip.readWorks) return false;
    temperature = fakeChip.temperature; humidity = fakeChip.humidity; pressure = fakeChip.pressurePa;
    return true;
  }
  float readPressure() { performReading(); return pressure; }  // measures again, like the real library
};
