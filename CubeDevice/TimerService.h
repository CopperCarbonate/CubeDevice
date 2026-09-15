#pragma once
#include "Types.h"
class TimerService {
 public:
  TimerService();
  bool setDuration(uint32_t seconds);
  bool start(uint32_t now);
  bool pause(uint32_t now);
  bool resume(uint32_t now);
  void reset();
  void update(uint32_t now);
  void buttonA(uint32_t now);
  bool takeFinishedEvent();
  TimerState state() const { return state_; }
  uint32_t durationSeconds() const { return durationMs_ / 1000; }
  uint32_t remainingMs() const { return remainingMs_; }
 private:
  TimerState state_ = TimerState::READY;
  uint32_t durationMs_, remainingMs_, lastAt_ = 0;
  bool finishedEvent_ = false;
};
