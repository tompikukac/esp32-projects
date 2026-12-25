#pragma once
// Stand-in for the ESP32 storage. Values stay until a test clears fakePreferences.
#include <map>
#include <stdexcept>
#include "Arduino.h"

inline std::map<std::string, std::string> fakePreferences;

class Preferences {
public:
  bool begin(const char*, bool) { return true; }
  void end() {}
  bool isKey(const char* k) { return fakePreferences.count(k) > 0; }
  void putString(const char* k, const String& v) { put(k, v.c_str()); }
  void putULong(const char* k, unsigned long v) { put(k, std::to_string(v)); }
  void putBool(const char* k, bool v) { put(k, v ? "1" : "0"); }
  String getString(const char* k, const String& d) { return isKey(k) ? String(fakePreferences[k]) : d; }
  unsigned long getULong(const char* k, unsigned long d) { return isKey(k) ? std::stoul(fakePreferences[k]) : d; }
  bool getBool(const char* k, bool d) { return isKey(k) ? fakePreferences[k] == "1" : d; }

private:
  void put(const char* k, const std::string& v) {
    if (strlen(k) > 15) throw std::runtime_error("the ESP32 allows at most 15 characters in a key");
    fakePreferences[k] = v;
  }
};
