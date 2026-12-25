#pragma once
// Minimal stand-in for the Arduino library, for tests that run on a computer.
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

typedef bool boolean;

class String {
public:
  String(const char* s = "") : _s(s ? s : "") {}
  String(const std::string& s) : _s(s) {}
  explicit String(int v) : _s(std::to_string(v)) {}

  const char* c_str() const { return _s.c_str(); }
  unsigned int length() const { return _s.length(); }

  void replace(const String& from, const String& to) {
    if (from._s.empty()) return;
    for (size_t i = 0; (i = _s.find(from._s, i)) != std::string::npos; i += to._s.length()) {
      _s.replace(i, from._s.length(), to._s);
    }
  }

  String& operator+=(const String& o) { _s += o._s; return *this; }
  bool operator==(const String& o) const { return _s == o._s; }
  friend String operator+(const String& a, const String& b) { return String(a._s + b._s); }

private:
  std::string _s;
};

// Time only moves when the code under test calls delay().
inline unsigned long& fakeMillis() { static unsigned long ms = 0; return ms; }
inline unsigned long millis() { return fakeMillis(); }
inline void delay(unsigned long ms) { fakeMillis() += ms; }

struct FakeSerial {
  void begin(unsigned long) {}
  void print(const String&) {}
  void println(const String&) {}
  int availableForWrite() { return 128; }
  void flush() {}
  operator bool() const { return false; }  // no computer listening
};
inline FakeSerial Serial;
