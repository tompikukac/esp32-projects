#pragma once
#include "Arduino.h"
class TwoWire {
public:
  int sda = -1, scl = -1;
  void begin(int a, int b) { sda = a; scl = b; }
  void setClock(uint32_t) {}
  void beginTransmission(int) {}
  void write(uint8_t) {}
  int endTransmission() { return 0; }
  int requestFrom(int, int) { return 1; }
  int read() { return 0; }
};
inline TwoWire Wire;
