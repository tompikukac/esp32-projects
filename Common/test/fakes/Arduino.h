#pragma once
// Minimal stand-in for the Arduino and ESP32 core, for tests that run on a computer.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

using std::isnan;
typedef bool boolean;
#define RTC_DATA_ATTR

class String {
public:
  String(const char* s = "") : _s(s ? s : "") {}
  String(const std::string& s) : _s(s) {}
  explicit String(int v) : _s(std::to_string(v)) {}
  explicit String(unsigned long v) : _s(std::to_string(v)) {}
  explicit String(double v, int decimals = 2) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%.*f", decimals, v);
    _s = buf;
  }

  const char* c_str() const { return _s.c_str(); }
  size_t length() const { return _s.length(); }  // unsigned int on the ESP32, which is the same there
  bool startsWith(const String& p) const { return _s.compare(0, p._s.length(), p._s) == 0; }
  void toUpperCase() { std::transform(_s.begin(), _s.end(), _s.begin(), [](unsigned char c) { return std::toupper(c); }); }

  void replace(const String& from, const String& to) {
    if (from._s.empty()) return;
    for (size_t i = 0; (i = _s.find(from._s, i)) != std::string::npos; i += to._s.length()) {
      _s.replace(i, from._s.length(), to._s);
    }
  }

  bool concat(const char* s) { _s += s; return true; }
  String& operator+=(const String& o) { _s += o._s; return *this; }
  bool operator==(const String& o) const { return _s == o._s; }
  bool operator!=(const String& o) const { return _s != o._s; }
  friend String operator+(const String& a, const String& b) { return String(a._s + b._s); }

private:
  std::string _s;
};
class StringSumHelper : public String { using String::String; };  // ArduinoJson looks for this name

// Time only moves when the code under test calls delay().
inline unsigned long& fakeMillis() { static unsigned long ms = 0; return ms; }
inline unsigned long millis() { return fakeMillis(); }
inline void delay(unsigned long ms) { fakeMillis() += ms; }
inline void yield() {}

struct FakeSerial {
  bool connected = false;  // is a computer listening?
  std::string output;
  void begin(unsigned long) {}
  void print(const String& s) { output += s.c_str(); }
  void println(const String& s) { output += s.c_str(); output += "\n"; }
  int availableForWrite() { return 128; }
  void flush() {}
  operator bool() const { return connected; }
};
inline FakeSerial Serial;

// Network time
struct FakeNtp {
  int failures = 0;  // how many times getLocalTime() fails first; -1 = always
  int calls = 0;
  struct tm time = {};
};
inline FakeNtp fakeNtp;
inline void configTime(long, int, const char*) {}
inline bool getLocalTime(struct tm* t) {
  fakeNtp.calls++;
  if (fakeNtp.failures < 0 || fakeNtp.calls <= fakeNtp.failures) return false;
  *t = fakeNtp.time;
  return true;
}

// Sleep
struct FakeSleep {
  uint64_t timerUs = 0;
  int deepSleeps = 0;
  int lightSleeps = 0;
};
inline FakeSleep fakeSleep;
enum { ESP_SLEEP_WAKEUP_ALL };
inline void esp_sleep_disable_wakeup_source(int) { fakeSleep.timerUs = 0; }
inline void esp_sleep_enable_timer_wakeup(uint64_t us) { fakeSleep.timerUs = us; }
inline void esp_deep_sleep_start() { fakeSleep.deepSleeps++; }
inline void esp_light_sleep_start() { fakeSleep.lightSleeps++; }
