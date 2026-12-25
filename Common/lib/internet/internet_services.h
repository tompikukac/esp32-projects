#pragma once
#include <Arduino.h>
#include <time.h>

class InternetServices {
public:
    // Returns false, and leaves result unchanged, if the network time cannot be loaded.
    // The first call can wait almost 2 minutes. After a success the ESP32 keeps its own clock in
    // sync in the background, so later calls return at once.
    bool getTime(struct tm& result);

    // Returns nullptr if the download fails. The result is overwritten by the next call.
    // Resets the watchdog timer before each attempt. One attempt takes about 40 s at most.
    String* getConfig(const String& url, int attempts = 5);
};
