#pragma once
#include <Arduino.h>
#include "Config.h"

// Bounded queue: slow/disconnected Serial drops complete messages, never stalls UI.
class Log {
 public:
  static void info(const char* format, ...);
  static void update();
  static uint32_t dropped();
 private:
  static char buffer_[Config::LOG_CAPACITY];
  static size_t head_, tail_, used_;
  static uint32_t dropped_;
};
