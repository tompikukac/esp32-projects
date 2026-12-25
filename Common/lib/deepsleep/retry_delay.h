#pragma once
#include <stdint.h>

// Seconds to wait after a number of failures in a row: 10, 20, 40, ... up to maxSeconds.
// No Arduino or hardware code here, so it can be tested on a computer.
inline uint32_t retryDelaySec(uint32_t failures, uint32_t maxSeconds) {
  uint32_t seconds = 10;
  for (uint32_t i = 1; i < failures; i++) {
    if (seconds > maxSeconds / 2) return maxSeconds;
    seconds *= 2;
  }
  return seconds < maxSeconds ? seconds : maxSeconds;
}
