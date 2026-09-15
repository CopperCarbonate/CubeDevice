#pragma once
#include "Types.h"
#include "WeatherService.h"
#include <time.h>
// Value-only boundary. A future LCD renderer consumes this model without owning services.
struct DisplayModel {
  AppMode mode = AppMode::UNKNOWN;
  CubeFace face = CubeFace::UNKNOWN;
  TimerState timerState = TimerState::READY;
  uint32_t durationSeconds = 0, remainingMs = 0;
  bool moving = false, imuValid = false, timeValid = false;
  bool wifiConnected = false, audioRunning = false;
  tm clock = {};
  WeatherData weather;
  float rms = 0, peakHz = 0;
  int peakBand = -1;
};
class DisplayManager {
 public:
  bool init();
  void setBacklight(bool enabled);
  void invalidate() { dirty_ = true; }
  void update(uint32_t now, const DisplayModel& model);
 private:
  void render(const DisplayModel& model);
  bool backlight_ = true, dirty_ = true;
  uint32_t renderedAt_ = 0;
};
