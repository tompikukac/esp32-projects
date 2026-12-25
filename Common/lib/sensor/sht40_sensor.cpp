#include "sht40_sensor.h"
#include "i2c_pins.h"
#include "logger.h"

SHT40Sensor::SHT40Sensor(TwoWire& wire)
  : wire(wire) {}

bool SHT40Sensor::beginImpl() {
  wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  // safe retry connect
  int attempts = 0;
  bool ok = false;
  do {
      ok = sht.begin(&wire);
      if (ok) {
          break;
      }
      logger.println("Sensor init failed... retry");
      attempts++;
      delay(200);  // delay between retries (ms)

  } while (attempts < 5);

  if (!ok) {
      return false;
  }

  // if (!sht.begin(&wire)) {
  //   return false;
  // }

  sht.setPrecision(SHT4X_HIGH_PRECISION);
  sht.setHeater(SHT4X_NO_HEATER);

  return true;
}

TemperatureData SHT40Sensor::readImpl() {
  TemperatureData data;  // defaults to NaN

  sensors_event_t temp;
  sensors_event_t humidity;
  // dummy read
  sht.getEvent(&humidity, &temp);

  if (!sht.getEvent(&humidity, &temp)) {
    // measurement failed → return all-NaN
    return data;
  }

  if (!isnan(temp.temperature)) {
    data.temperature = temp.temperature;
  }

  if (!isnan(humidity.relative_humidity)) {
    data.humidity = humidity.relative_humidity;
  }

  return data;
}
