#pragma once
#include <Adafruit_NeoPixel.h>
#include <esp32-hal-rmt.h>
#include "Config.h"
class LedRing {
 public:
  LedRing();
  bool init();
  void clear();
  void setBrightness(uint8_t brightness);
  void setPixel(uint16_t index, uint8_t r, uint8_t g, uint8_t b);
  void breathing(uint32_t now, float hue);
  void progress(float fraction);
  void audioVisualization(const float* levels, const float* hues, unsigned count);
  void update(uint32_t now);
  bool ready() const { return ready_; }
 private:
  void hsvPixel(unsigned index, float hue, float value);
  Adafruit_NeoPixel pixels_;
  // Stable storage for an in-flight transmission. Business code only changes pixels_.
  rmt_data_t symbols_[Config::LED_COUNT * 24] = {};
  bool ready_ = false, dirty_ = false;
  bool transmitting_ = false;
  uint32_t shownAt_ = 0, completedUs_ = 0;
};
