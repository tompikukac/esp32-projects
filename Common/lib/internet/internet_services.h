#pragma once
#include <Arduino.h>
#include <time.h>

class InternetServices {
public:
    struct tm getTime();

    // Returns nullptr if the download fails. The result is overwritten by the next call.
    // Resets the watchdog timer before each attempt. One attempt takes about 40 s at most.
    String* getConfig(const String& url, int attempts = 5);
};
