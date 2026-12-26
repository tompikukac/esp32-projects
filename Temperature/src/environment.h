#pragma once

// The dev build is for testing on a board: same code, but its data stays apart from the real data.
// Choose it with the PlatformIO environment "dev", see platformio.ini.
// Do not compare or calibrate sensors with it: waking every 30 s keeps the board warmer than normal.
#ifdef DEV_BUILD
  #define ENVIRONMENT_NAME "DEV"
  constexpr char READINGS_BUCKET[] = "esp32-dev";
  constexpr char LOGS_BUCKET[] = "esp32-dev";
  constexpr unsigned long FIXED_SLEEP_SEC = 30;  // used instead of the config, to see many wakes quickly
#else
  #define ENVIRONMENT_NAME "PROD"
  constexpr char READINGS_BUCKET[] = "esp32";
  constexpr char LOGS_BUCKET[] = "esp32logs";
  constexpr unsigned long FIXED_SLEEP_SEC = 0;   // 0 = use the config
#endif
