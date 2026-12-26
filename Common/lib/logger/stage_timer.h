#pragma once
#include <Arduino.h>

// Measures how long each part of a program takes. Call endStage() at the end of each part:
//   timer.endStage("wifi");
//   logger.println(timer.summary());  // "start 2210 ms, wifi 1840 ms, total 4050 ms"
class StageTimer {
public:
  // The first stage starts when the device starts.
  void endStage(const char* name) {
    uint32_t now = millis();
    _stages += String(name) + " " + String((unsigned long)(uint32_t)(now - _lastMs)) + " ms, ";
    _lastMs = now;
  }

  // The total ends with the last endStage().
  String summary() const {
    return _stages + "total " + String((unsigned long)_lastMs) + " ms";
  }

private:
  String _stages;
  uint32_t _lastMs = 0;
};
