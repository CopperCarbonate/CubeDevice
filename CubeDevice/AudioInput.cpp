#include "AudioInput.h"
#include "Log.h"
#include <string.h>
bool AudioInput::init() {
  if (!Config::AUDIO_ENABLED) { Log::info("[AUDIO] DISABLED: assign non-conflicting MIC_SCK/WS/SD in Config.h"); return false; }
  i2s_chan_config_t channelConfig = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
  channelConfig.dma_desc_num = Config::AUDIO_DMA_BUFFERS;
  channelConfig.dma_frame_num = Config::AUDIO_READ_SAMPLES;
  esp_err_t error = i2s_new_channel(&channelConfig, nullptr, &channel_);
  if (error == ESP_OK) {
    i2s_std_config_t config = {};
    config.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(Config::SAMPLE_RATE);
    config.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
    config.slot_cfg.slot_mask = Config::AUDIO_LEFT_SLOT ? I2S_STD_SLOT_LEFT : I2S_STD_SLOT_RIGHT;
    config.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    config.gpio_cfg.bclk = static_cast<gpio_num_t>(Config::MIC_SCK);
    config.gpio_cfg.ws = static_cast<gpio_num_t>(Config::MIC_WS);
    config.gpio_cfg.dout = I2S_GPIO_UNUSED;
    config.gpio_cfg.din = static_cast<gpio_num_t>(Config::MIC_SD);
    error = i2s_channel_init_std_mode(channel_, &config);
  }
  if (error != ESP_OK) {
    if (channel_) i2s_del_channel(channel_);
    channel_ = nullptr;
  }
  Log::info("[AUDIO] init %s (%s); 32-bit Philips mono, TODO verify microphone format",
    ready() ? "READY" : "FAILED", esp_err_to_name(error)); return ready();
}
bool AudioInput::start(uint32_t now) {
  if (running_) return true;
  if (!channel_) return false;
  esp_err_t error = i2s_channel_enable(channel_);
  running_ = error == ESP_OK; filled_ = 0; frameReady_ = false; rawPeak_ = 0;
  startedAt_ = sampleAt_ = now;
  Log::info("[AUDIO] start %s", esp_err_to_name(error)); return running_;
}
void AudioInput::stop() {
  if (running_) {
    esp_err_t error = i2s_channel_disable(channel_);
    if (error != ESP_OK) { ++errors_; Log::info("[AUDIO] stop error=%s", esp_err_to_name(error)); }
  }
  running_ = frameReady_ = false; filled_ = 0;
}
void AudioInput::update(uint32_t now) {
  if (!running_ || frameReady_) return;
  size_t count = min(static_cast<size_t>(Config::AUDIO_READ_SAMPLES), Config::FFT_SIZE - filled_);
  size_t bytes = 0;
  // Zero wait: DMA reception runs in the driver, no readBytes/read-to-fill loop.
  esp_err_t error = i2s_channel_read(channel_, raw_, count * sizeof(int32_t), &bytes, 0);
  if (error != ESP_OK && error != ESP_ERR_TIMEOUT) { ++errors_; stop(); Log::info("[AUDIO] read FAILED %s", esp_err_to_name(error)); return; }
  if (bytes == 0) return;
  if (bytes % sizeof(int32_t)) { ++errors_; filled_ = 0; return; }
  sampleAt_ = now;
  if (uint32_t(now - startedAt_) < Config::AUDIO_WARMUP_MS) return; // Discard startup/old DMA data.
  if (filled_ == 0) rawPeak_ = 0;
  for (size_t i = 0; i < bytes / sizeof(int32_t); ++i) {
    int32_t value = raw_[i] >> Config::AUDIO_RIGHT_SHIFT;
    int32_t absolute = value < 0 ? -value : value;
    if (absolute > rawPeak_) rawPeak_ = absolute;
    samples_[filled_++] = value / Config::AUDIO_PCM_FULL_SCALE;
  }
  if (filled_ == Config::FFT_SIZE) { frameReady_ = true; ++frames_; }
}
bool AudioInput::takeFrame(float* destination) {
  if (!frameReady_) return false;
  memcpy(destination, samples_, sizeof(samples_)); filled_ = 0; frameReady_ = false; return true;
}
