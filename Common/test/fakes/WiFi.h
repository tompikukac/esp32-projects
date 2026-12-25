#pragma once
// Stand-in for the ESP32 Wi-Fi library. Tests set the fake... values.
#include "Arduino.h"
#include "IPAddress.h"

enum wl_status_t { WL_IDLE_STATUS = 0, WL_CONNECTED = 3, WL_DISCONNECTED = 6 };
enum wifi_mode_t { WIFI_OFF, WIFI_STA };

struct FakeWiFi {
  wl_status_t fakeStatus = WL_CONNECTED;
  long fakeConnectAfterMs = -1;  // when set, begin() connects after this time
  std::string fakeMac = "10:00:3b:de:5e:90";

  std::string ssid, password;
  int configCalls = 0;
  IPAddress ip, gateway, subnet, dns;
  bool sleepEnabled = true;
  wifi_mode_t currentMode = WIFI_OFF;
  unsigned long beganAt = 0;

  wl_status_t status() {
    if (fakeConnectAfterMs >= 0) {
      return !ssid.empty() && millis() - beganAt >= (unsigned long)fakeConnectAfterMs ? WL_CONNECTED : WL_DISCONNECTED;
    }
    return fakeStatus;
  }
  void mode(wifi_mode_t m) { currentMode = m; }
  void disconnect(bool = false) {}
  void setSleep(bool on) { sleepEnabled = on; }
  bool config(IPAddress i, IPAddress g, IPAddress s, IPAddress d) { configCalls++; ip = i; gateway = g; subnet = s; dns = d; return true; }
  void begin(const char* s, const char* p) { ssid = s; password = p; beganAt = millis(); }
  IPAddress localIP() { return ip; }
  String macAddress() { return String(fakeMac); }
};
inline FakeWiFi WiFi;
class WiFiClient {};
