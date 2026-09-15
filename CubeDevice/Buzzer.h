#pragma once
#include <stdint.h>
class Buzzer {
 public:
  bool init();
  void beep(uint16_t frequency, uint32_t duration);
  void stop();
  void update(uint32_t now);
  bool ready() const { return ready_; }
  bool active() const { return active_; }
 private:
  bool ready_ = false, active_ = false;
  uint32_t startedAt_ = 0, duration_ = 0;
};
