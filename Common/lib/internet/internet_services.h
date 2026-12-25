#pragma once
#include <Arduino.h>
#include <time.h>

class InternetServices {
public:
    struct tm getTime();

    // Returns nullptr if the download fails. The result is overwritten by the next call.
    String* getConfig(const String& url);
};
