#pragma once
// Stand-in for the ESP32 HTTP library. It records requests instead of sending them.
#include <map>
#include <string>
#include <vector>
#include "Arduino.h"

struct FakeRequest {
  std::string url;
  std::map<std::string, std::string> headers;
  std::string body;
};

struct FakeHttp {
  int responseCode = 204;          // what the next requests will answer; negative = no connection
  std::string responseBody;
  std::vector<FakeRequest> requests;
  int open = 0;                    // begin() calls without a matching end()
};
inline FakeHttp fakeHttp;

class HTTPClient {
public:
  bool begin(const String& url) { _r.url = url.c_str(); fakeHttp.open++; return true; }
  void addHeader(const String& name, const String& value) { _r.headers[name.c_str()] = value.c_str(); }
  int POST(const String& body) { _r.body = body.c_str(); fakeHttp.requests.push_back(_r); return fakeHttp.responseCode; }
  String getString() { return String(fakeHttp.responseBody); }
  static String errorToString(int) { return String("fake connection error"); }
  void end() { fakeHttp.open--; }

private:
  FakeRequest _r;
};
