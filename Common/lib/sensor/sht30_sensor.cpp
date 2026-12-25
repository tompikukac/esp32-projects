#include "sht30_sensor.h"
#include "i2c_pins.h"

SHT30Sensor::SHT30Sensor(TwoWire& wire, uint8_t address)
  : wire(wire), address(address) {}

bool SHT30Sensor::beginImpl() {
  wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(100000);
  if (!sht.begin(address)) {
    return false;
  }
  return true;
}

TemperatureData SHT30Sensor::readImpl() {
  TemperatureData data;

  sht.readTemperature();
  sht.readHumidity();
  delay(50);

  float t = sht.readTemperature();
  float h = sht.readHumidity();

  if (!isnan(t)) {
    data.temperature = t;
  }
  if (!isnan(h)) {
    data.humidity = h;
  }

  return data;
}
