#pragma once
#include "temperature_sensor.h"

// Offsets for one sensor chip, found by its unique ID. All values are missing (NaN) if the chip is not in the table.
TemperatureData getCalibration(uint32_t id);
