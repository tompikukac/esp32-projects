#include "internet_services.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_task_wdt.h>
#include "logger.h"

struct tm InternetServices::getTime() {
    // Set timezone and NTP server
    configTime(0, 0, "pool.ntp.org");  
    // For CET/CEST (Hungary):
    setenv("TZ", "CET-1CEST,M3.5.0/2,M10.5.0/3", 1);
    tzset();

    // Wait for time to be set
    struct tm timeinfo;
    int retries = 0;
    const int maxRetries = 20;

    while (!getLocalTime(&timeinfo)) {
        logger.println("Waiting for time...");
        delay(500);
        retries++;

        if (retries >= maxRetries) {
            logger.println("Failed to get time after attempts, exiting.");
            break;   // or return; depending on your design
        }
    }

    logger.println(&timeinfo, "Time: %Y-%m-%d %H:%M:%S");
    return timeinfo;
}

String* InternetServices::getConfig(const String& url, int attempts) {
    static String payload;
    logger.println("Fetching config from: " + url);
    for (int i = 0; i < attempts; i++) {
        esp_task_wdt_reset();

        WiFiClientSecure secureClient;  // must outlive http
        secureClient.setInsecure();     // the server certificate is not checked
        secureClient.setHandshakeTimeout(10);  // seconds; the default of 120 is longer than the watchdog allows

        HTTPClient http;
        bool started = url.startsWith("https") ? http.begin(secureClient, url) : http.begin(url);
        if (!started) {
            delay(2000);
            continue;
        }

        int httpCode = http.GET();
        if (httpCode == HTTP_CODE_OK) {
            payload = http.getString();
            http.end();

            if (payload.length() > 0) {
                return &payload;
            }
        } else {
            http.end();
        }

        delay(2000);
    }
    return nullptr;
}
