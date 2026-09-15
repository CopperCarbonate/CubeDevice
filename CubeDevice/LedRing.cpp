#include "LedRing.h"
#include "Log.h"
#include <math.h>
LedRing::LedRing() : pixels_(Config::LED_COUNT, Config::LED_PIN, NEO_GRB + NEO_KHZ800) {}
bool LedRing::init() {
  if (Config::LED_PIN < 0) { Log::info("[LED] DISABLED"); return false; }
  ready_ = pixels_.begin() && pixels_.getPixels() != nullptr;
  if (ready_) ready_ = rmtInit(Config::LED_PIN, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, Config::LED_RMT_HZ);
  if (ready_) ready_ = rmtSetEOT(Config::LED_PIN, LOW);
  if (ready_) { setBrightness(Config::LED_BRIGHTNESS); clear(); }
  Log::info("[LED] %s (software allocation; physical output requires visual test)", ready_ ? "READY" : "FAILED");
  return ready_;
}
void LedRing::clear() { if (ready_) { pixels_.clear(); dirty_ = true; } }
void LedRing::setBrightness(uint8_t b) { if (ready_) { pixels_.setBrightness(b); dirty_ = true; } }
void LedRing::setPixel(uint16_t i, uint8_t r, uint8_t g, uint8_t b) {
  if (ready_ && i < Config::LED_COUNT) { pixels_.setPixelColor(i, r, g, b); dirty_ = true; }
}
void LedRing::hsvPixel(unsigned i, float h, float v) {
  if (!ready_ || i >= Config::LED_COUNT) return;
  pixels_.setPixelColor(i, pixels_.ColorHSV(uint16_t(constrain(h, 0.0f, 1.0f) * 65535), 255,
    uint8_t(constrain(v, 0.0f, 1.0f) * 255))); dirty_ = true;
}
void LedRing::breathing(uint32_t now, float hue) {
  float value = (1.0f - cosf(2.0f * PI * (now % Config::BREATH_PERIOD_MS) / Config::BREATH_PERIOD_MS)) * 0.5f;
  for (unsigned i = 0; i < Config::LED_COUNT; ++i) hsvPixel(i, hue, value);
}
void LedRing::progress(float fraction) {
  float amount = constrain(fraction, 0.0f, 1.0f) * Config::LED_COUNT;
  for (unsigned i = 0; i < Config::LED_COUNT; ++i) hsvPixel(i, Config::LED_PROGRESS_HUE, constrain(amount - i, 0.0f, 1.0f));
}
void LedRing::audioVisualization(const float* levels, const float* hues, unsigned count) {
  for (unsigned i = 0; i < Config::LED_COUNT; ++i) hsvPixel(i, i < count ? hues[i] : 0, i < count ? levels[i] : 0);
}
void LedRing::update(uint32_t now) {
  if (!ready_) return;
  if (transmitting_) {
    if (rmtTransmitCompleted(Config::LED_PIN)) { transmitting_ = false; completedUs_ = micros(); }
    else {
      if (uint32_t(now - shownAt_) >= Config::LED_TX_TIMEOUT_MS) {
        // Do not overwrite an in-flight buffer or wait forever on failed hardware.
        // Leave the stable buffer intact; a reboot retries driver initialization.
        ready_ = false; Log::info("[LED] FAILED RMT completion timeout; reboot to retry");
      }
      return;
    }
  }
  if (!dirty_ || uint32_t(now - shownAt_) < Config::LED_REFRESH_MS ||
      uint32_t(micros() - completedUs_) < Config::LED_RESET_US) return;
  const uint8_t* bytes = pixels_.getPixels(); // NeoPixel owns GRB ordering and brightness.
  for (unsigned bit = 0; bit < Config::LED_COUNT * 24; ++bit) {
    const bool one = bytes[bit / 8] & (0x80 >> (bit % 8));
    symbols_[bit].level0 = 1; symbols_[bit].level1 = 0;
    symbols_[bit].duration0 = one ? Config::LED_ONE_HIGH_TICKS : Config::LED_ZERO_HIGH_TICKS;
    symbols_[bit].duration1 = one ? Config::LED_ONE_LOW_TICKS : Config::LED_ZERO_LOW_TICKS;
  }
  // Unlike NeoPixel.show(), this never waits for completion. Next loop polls it.
  if (!rmtWriteAsync(Config::LED_PIN, symbols_, Config::LED_COUNT * 24)) {
    ready_ = false; Log::info("[LED] FAILED RMT submit"); return;
  }
  transmitting_ = true; shownAt_ = now; dirty_ = false;
}
