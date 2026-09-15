#pragma once
#include "Config.h"
#include <arduinoFFT.h>
class AudioVisualizer {
 public:
  AudioVisualizer();
  float* frameBuffer() { return real_; }
  void process(uint32_t now, bool fftEnabled = true);
  void update(uint32_t now); // Time-based peak decay and missing-frame fade.
  void reset();
  const float* levels() const { return levels_; }
  const float* hues() const { return hues_; }
  float rms() const { return rms_; }
  float peak() const { return peak_; }
  int peakBand() const { return peakBand_; }
  float peakHz() const { return peakHz_; }
 private:
  float real_[Config::FFT_SIZE] = {}, imaginary_[Config::FFT_SIZE] = {};
  float levels_[Config::AUDIO_BANDS] = {}, hues_[Config::AUDIO_BANDS] = {};
  ArduinoFFT<float> fft_;
  float rms_ = 0, peak_ = 0, peakHz_ = 0;
  int peakBand_ = -1;
  uint32_t frameAt_ = 0, decayAt_ = 0;
};
