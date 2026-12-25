#pragma once
#include <Arduino.h>
#include <time.h>

class Clock {
public:
    Clock() : _baseTime(0), _setAtMillis(0), _isSet(false) {}

    void setTime(const struct tm& t) {
        _baseTime = mktime((struct tm*)&t);   // convert to epoch seconds
        _setAtMillis = millis();
        _isSet = true;
    }

    // True if the time was never set, or was set at least maxAgeMs ago.
    // Set the time again at least every 49 days: ageMs() starts again from 0 after about 49.7 days.
    bool needsUpdate(uint32_t maxAgeMs) const {
        return !_isSet || ageMs() >= maxAgeMs;
    }

    struct tm getTime() const {
        time_t now = _baseTime + ageMs() / 1000;
        struct tm result;
        localtime_r(&now, &result);
        return result;
    }

    String toStringHMS() const {
        struct tm now = getTime();
        char buf[9];  // "HH:MM:SS"
        sprintf(buf, "%02d:%02d:%02d", now.tm_hour, now.tm_min, now.tm_sec);
        return String(buf);
    }

    String toStringHM(char sep = ':') const {
        struct tm now = getTime();
        char buf[6];
        sprintf(buf, "%02d%c%02d", now.tm_hour, sep, now.tm_min);
        return String(buf);
    }

private:
    time_t _baseTime;        // stored as epoch seconds
    uint32_t _setAtMillis;
    bool _isSet;

    // 32 bits, so the result is also right when millis() starts again from 0.
    uint32_t ageMs() const {
        return (uint32_t)millis() - _setAtMillis;
    }
};
