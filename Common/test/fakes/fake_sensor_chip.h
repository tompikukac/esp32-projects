#pragma once
#include "Wire.h"
// One simulated sensor chip, used by all fake Adafruit libraries.
struct FakeChip {
  int beginFailures = 0;  // how many times begin() fails first; -1 = always
  bool readWorks = true;
  float temperature = 21.5f, humidity = 45, pressurePa = 98000;
  int beginCalls = 0, measurements = 0, address = 0;
  bool begin(int addr = 0) { address = addr; beginCalls++; return beginFailures >= 0 && beginCalls > beginFailures; }
};
inline FakeChip fakeChip;
