#pragma once
// Stand-in for the ESP32 Wi-Fi library. Tests set WiFi.fakeStatus.
enum wl_status_t { WL_IDLE_STATUS = 0, WL_CONNECTED = 3, WL_DISCONNECTED = 6 };

struct FakeWiFi {
  wl_status_t fakeStatus = WL_CONNECTED;
  wl_status_t status() { return fakeStatus; }
};
inline FakeWiFi WiFi;
