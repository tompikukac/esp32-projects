#pragma once
inline int fakeWatchdogResets = 0;
inline int esp_task_wdt_reset() { fakeWatchdogResets++; return 0; }
