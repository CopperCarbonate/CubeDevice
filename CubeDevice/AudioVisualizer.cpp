#include "AudioVisualizer.h"
#include <math.h>
#include <string.h>
AudioVisualizer::AudioVisualizer() : fft_(real_, imaginary_, Config::FFT_SIZE, float(Config::SAMPLE_RATE)) {}
void AudioVisualizer::reset() {
  memset(levels_, 0, sizeof(levels_)); memset(hues_, 0, sizeof(hues_));
  rms_ = peak_ = peakHz_ = 0; peakBand_ = -1; frameAt_ = decayAt_ = 0;
}
void AudioVisualizer::process(uint32_t now, bool fftEnabled) {
  frameAt_ = now; decayAt_ = now;
  float mean = 0;
  for (unsigned i = 0; i < Config::FFT_SIZE; ++i) mean += real_[i];
  mean /= Config::FFT_SIZE;
  float squareSum = 0;
  for (unsigned i = 0; i < Config::FFT_SIZE; ++i) {
    real_[i] -= mean; squareSum += real_[i] * real_[i]; imaginary_[i] = 0;
  }
  rms_ = sqrtf(squareSum / Config::FFT_SIZE); // DC-free normalized PCM RMS before windowing.
  peak_ = fmaxf(peak_, rms_);
  if (!fftEnabled) { memset(levels_, 0, sizeof(levels_)); peakBand_ = -1; peakHz_ = 0; return; }
  bool quiet = rms_ <= Config::AUDIO_NOISE_FLOOR;
  if (!quiet) {
    fft_.windowing(FFTWindow::Hann, FFTDirection::Forward);
    fft_.compute(FFTDirection::Forward); fft_.complexToMagnitude();
  }
  float strongest = 0; peakBand_ = -1; peakHz_ = 0;
  const float ratio = Config::AUDIO_MAX_HZ / Config::AUDIO_MIN_HZ;
  const float binHz = float(Config::SAMPLE_RATE) / Config::FFT_SIZE;
  const float smoothing = Config::AUDIO_SMOOTHING;
  for (unsigned band = 0; band < Config::AUDIO_BANDS; ++band) {
    const float low = Config::AUDIO_MIN_HZ * powf(ratio, float(band) / Config::AUDIO_BANDS);
    const float high = Config::AUDIO_MIN_HZ * powf(ratio, float(band + 1) / Config::AUDIO_BANDS);
    float power = 0, weightedHz = 0;
    if (!quiet) for (unsigned k = 1; k < Config::FFT_SIZE / 2; ++k) {
      float hz = k * binHz;
      if (hz < low || hz >= high) continue;
      float amplitude = real_[k] * 4.0f / Config::FFT_SIZE; // Hann coherent gain approx 0.5; one-sided spectrum.
      power += amplitude * amplitude; weightedHz += hz * amplitude * amplitude;
    }
    float amplitude = sqrtf(power);
    float center = power > 0 ? weightedHz / power : sqrtf(low * high);
    float huePosition = logf(center / Config::AUDIO_MIN_HZ) / logf(ratio);
    hues_[band] = Config::AUDIO_HUE_LOW + huePosition * (Config::AUDIO_HUE_HIGH - Config::AUDIO_HUE_LOW);
    float gained = fmaxf(0, amplitude - Config::AUDIO_NOISE_FLOOR) * Config::AUDIO_GAIN;
    float target = fminf(1, log1pf(Config::AUDIO_COMPRESSION * gained) / log1pf(Config::AUDIO_COMPRESSION));
    levels_[band] = smoothing * levels_[band] + (1 - smoothing) * target;
    if (levels_[band] < 1.0f / 255.0f) levels_[band] = 0;
    // Pick the peak BEFORE display compression/clipping. Otherwise multiple loud
    // bands saturate to 1 and the first (lower-frequency) sidelobe wins incorrectly.
    if (amplitude > Config::AUDIO_NOISE_FLOOR && amplitude > strongest) {
      strongest = amplitude; peakBand_ = band; peakHz_ = center;
    }
  }
}
void AudioVisualizer::update(uint32_t now) {
  float elapsed = uint32_t(now - decayAt_) / 1000.0f; decayAt_ = now;
  peak_ = fmaxf(0, peak_ - Config::PEAK_DECAY * elapsed);
  if (uint32_t(now - frameAt_) <= Config::AUDIO_STALE_MS) return;
  rms_ = 0; peakBand_ = -1; peakHz_ = 0;
  for (float& level : levels_) level = fmaxf(0, level - Config::PEAK_DECAY * elapsed);
}
