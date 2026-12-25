#pragma once
#include "Arduino.h"

class IPAddress {
public:
  IPAddress(uint8_t a = 0, uint8_t b = 0, uint8_t c = 0, uint8_t d = 0) : _b{a, b, c, d} {}
  bool fromString(const char* s) {
    int p[4]; char extra;
    if (sscanf(s, "%d.%d.%d.%d%c", &p[0], &p[1], &p[2], &p[3], &extra) != 4) return false;
    for (int v : p) if (v < 0 || v > 255) return false;
    for (int i = 0; i < 4; i++) _b[i] = p[i];
    return true;
  }
  bool fromString(const String& s) { return fromString(s.c_str()); }
  String toString() const {
    char buf[16];
    snprintf(buf, sizeof(buf), "%d.%d.%d.%d", _b[0], _b[1], _b[2], _b[3]);
    return String(buf);
  }
  bool operator==(const IPAddress& o) const { return memcmp(_b, o._b, 4) == 0; }
  bool operator!=(const IPAddress& o) const { return !(*this == o); }

private:
  uint8_t _b[4];
};
