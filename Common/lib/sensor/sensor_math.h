#pragma once
#include <cmath>

// Calculations for sensor readings. No Arduino or hardware code here, so it can be tested on a computer.

// Altitude of the sensors above sea level, in metres.
constexpr double SENSOR_ALTITUDE_M = 100.0;

// Converts measured air pressure in Pa to sea-level pressure in hPa.
inline float seaLevelPressureHpa(float pascal, double altitudeM = SENSOR_ALTITUDE_M) {
  return (pascal / std::pow(1.0 - altitudeM / 44330.0, 5.255)) / 100.0;
}

// True if the value is missing (NaN) or inside the limits.
inline bool missingOrInRange(float value, float low, float high) {
  return std::isnan(value) || (value >= low && value <= high);
}

// Average without the highest and lowest value. Missing values (NaN) are ignored.
// With fewer than 3 values it is a plain average, with none it is NaN.
inline float trimmedMean(const float* values, int count) {
  float sum = 0, lowest = 0, highest = 0;
  int used = 0;

  for (int i = 0; i < count; i++) {
    float v = values[i];
    if (std::isnan(v)) continue;
    if (used == 0 || v < lowest) lowest = v;
    if (used == 0 || v > highest) highest = v;
    sum += v;
    used++;
  }

  if (used == 0) return NAN;
  if (used < 3) return sum / used;
  return (sum - lowest - highest) / (used - 2);
}
