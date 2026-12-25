#pragma once
// Stand-in for the ESP32 HTTP library. It records requests instead of sending them.
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "Arduino.h"
#include "WiFi.h"

#define HTTP_CODE_OK 200

struct FakeRequest {
  std::string method;
  std::string url;
  std::map<std::string, std::string> headers;
  std::string body;
  bool secureClient = false;
};

struct FakeResponse {
  int code;                        // negative = no connection
  std::string body;
};

struct FakeHttp {
  int responseCode = 204;          // the answer to every request, unless respond is set
  std::string responseBody;
  std::function<FakeResponse(const FakeRequest&)> respond;
  bool beginWorks = true;
  std::vector<FakeRequest> requests;
  int beginCalls = 0;
  int open = 0;                    // begin() calls without a matching end()
};
inline FakeHttp fakeHttp;

class HTTPClient {
public:
  bool begin(const String& url) { return start(url, false); }
  bool begin(WiFiClient&, const String& url) { return start(url, true); }
  void addHeader(const String& name, const String& value) { _r.headers[name.c_str()] = value.c_str(); }
  int GET() { return send("GET", ""); }
  int POST(const String& body) { return send("POST", body.c_str()); }
  String getString() { return String(_answer.body); }
  static String errorToString(int) { return String("fake connection error"); }
  void end() { fakeHttp.open--; }

private:
  bool start(const String& url, bool secure) {
    fakeHttp.beginCalls++;
    if (!fakeHttp.beginWorks) return false;
    _r.url = url.c_str();
    _r.secureClient = secure;
    fakeHttp.open++;
    return true;
  }
  int send(const char* method, const std::string& body) {
    _r.method = method;
    _r.body = body;
    fakeHttp.requests.push_back(_r);
    _answer = fakeHttp.respond ? fakeHttp.respond(_r) : FakeResponse{fakeHttp.responseCode, fakeHttp.responseBody};
    return _answer.code;
  }
  FakeRequest _r;
  FakeResponse _answer{0, ""};
};
