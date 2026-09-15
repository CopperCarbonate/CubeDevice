#pragma once
#include "Config.h"
#include <driver/i2s_std.h>
class AudioInput {
 public:
  bool init();
  bool start(uint32_t now);
  void stop();
  void update(uint32_t now);
  bool takeFrame(float* destination); // exactly FFT_SIZE normalized samples
  bool ready() const { return channel_ != nullptr; }
  bool running() const { return running_; }
  uint32_t frames() const { return frames_; }
  uint32_t errors() const { return errors_; }
  uint32_t lastSampleAt() const { return sampleAt_; }
  int32_t rawPeak() const { return rawPeak_; }
 private:
  i2s_chan_handle_t channel_ = nullptr;
  bool running_ = false, frameReady_ = false;
  size_t filled_ = 0;
  float samples_[Config::FFT_SIZE] = {};
  int32_t raw_[Config::AUDIO_READ_SAMPLES] = {};
  int32_t rawPeak_ = 0;
  uint32_t startedAt_ = 0, sampleAt_ = 0, frames_ = 0, errors_ = 0;
};
