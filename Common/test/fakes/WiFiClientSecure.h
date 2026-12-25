#pragma once
#include "WiFi.h"

inline unsigned long fakeHandshakeTimeoutSec = 120;  // the default of the real library
class WiFiClientSecure : public WiFiClient {
public:
  void setInsecure() {}
  void setHandshakeTimeout(unsigned long seconds) { fakeHandshakeTimeoutSec = seconds; }
};
