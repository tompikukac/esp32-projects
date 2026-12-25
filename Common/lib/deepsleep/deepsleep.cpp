#include <Arduino.h>
#include "deepsleep.h"
#include "esp_wifi.h"
#include "logger.h"
#include "retry_delay.h"

RTC_DATA_ATTR static uint32_t failuresInARow = 0;

DeepSleep::DeepSleep() {

}
void DeepSleep::sleepInSec(uint32_t seconds) {
    uint64_t sleepTimeUs = (uint64_t)seconds * 1000000ULL;
 
    if (Serial) {
        logger.printf("Entering deep sleep for %u seconds...\n", seconds);
        logger.println("Closing Serial...");
        logger.end();
        delay(50); 
        
    }
    esp_wifi_stop();
    delay(200); // Short buffer for power stabilization
    
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    esp_sleep_enable_timer_wakeup(sleepTimeUs);
    delay(100);
    esp_deep_sleep_start();
}

void DeepSleep::sleep(uint32_t minutes, uint32_t seconds) {
    const uint32_t totalSeconds = minutes * 60 + seconds;
    sleepInSec(totalSeconds);
}

void DeepSleep::lightSleepInSec(uint32_t seconds) {
    uint64_t sleepTimeUs = static_cast<uint64_t>(seconds) * 1000000ULL;

    logger.printf("Entering light sleep for %u seconds...\n", seconds);
    logger.end();
    delay(100);

    esp_sleep_enable_timer_wakeup(sleepTimeUs);

    esp_light_sleep_start();

    logger.println("Woke up from light sleep!");
}

uint32_t DeepSleep::nextRetryDelaySec(uint32_t maxSeconds) {
    failuresInARow++;
    uint32_t seconds = retryDelaySec(failuresInARow, maxSeconds);
    logger.printf("Failure %u in a row, next try in %u seconds\n", failuresInARow, seconds);
    return seconds;
}

void DeepSleep::clearFailures() {
    failuresInARow = 0;
}
