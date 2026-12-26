#pragma once
#include <WiFi.h>

class WifiController {
public:
    WifiController();
    bool connect(const IPAddress* ip =nullptr);
    void disconnect();
    bool isConnected() const;
    String getDeviceId();  // also works while Wi-Fi is off
};
