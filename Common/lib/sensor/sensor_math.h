#pragma once
#include <cmath>

// Calculations for sensor readings. No Arduino or hardware code here, so it can be tested on a computer.

// Altitude of the sensors above sea level, in metres.
constexpr double SENSOR_ALTITUDE_M = 100.0;

// Converts measured air pressure in Pa to sea-level pressure in hPa.
inline float seaLevelPressureHpa(float pascal, double altitudeM = SENSOR_ALTITUDE_M) {
  return (pascal / std::pow(1.0 - altitudeM / 44330.0, 5.255)) / 100.0;
}
