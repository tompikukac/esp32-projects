#pragma once

#include <stdint.h>

class DeepSleep {
public:
    DeepSleep();
    void sleepInSec(uint32_t seconds = 0); 
    void lightSleepInSec(uint32_t seconds = 0);
    void sleep(uint32_t minutes = 10, uint32_t seconds = 0); 
    // void sleep(uint32_t minutes, uint32_t seconds);

    // Counts a failure and returns how long to sleep before the next try.
    // The count survives deep sleep, but not a reset or power loss.
    uint32_t nextRetryDelaySec(uint32_t maxSeconds);
    // Call after success, so the next failure starts with a short delay again.
    void clearFailures();
};
