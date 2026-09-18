#pragma once
#include "Types.h"
#include <stddef.h>

namespace Config {
// TODO: All application tuning values are provisional prototype defaults, not
// frozen product parameters. Validate timing, gain, brightness and UX on hardware.
constexpr const char* VERSION = "0.1.0";
constexpr const char* BOARD = "ESP32-S3-WROOM-2 / ESP32S3 Dev Module";
constexpr uint32_t SERIAL_BAUD = 115200;
// TODO: Freeze the complete pin map after the LCD adapter arrives.
// -1 means disabled: no pinMode/read/write/driver attachment is performed.
constexpr int IMU_SDA = 8, IMU_SCL = 9;
constexpr int LED_PIN = 4, BUZZER_PIN = 5;
constexpr int POWER_PIN = -1, WIFI_PIN = -1, BUTTON_A_PIN = -1, BUTTON_B_PIN = -1;
constexpr int ENCODER_A_PIN = -1, ENCODER_B_PIN = -1; // Abstract adapter only in v1.
constexpr int IMU_INT_PIN = -1; // Future motion-interrupt wake hook; unused in v1.
// INMP441 I2S microphone: L/R is tied to GND for the left channel.
constexpr int MIC_SCK = 12, MIC_WS = 13, MIC_SD = 14;
constexpr bool AUDIO_ENABLED = MIC_SCK >= 0 && MIC_WS >= 0 && MIC_SD >= 0;
constexpr int BUTTON_PINS[] = {POWER_PIN, WIFI_PIN, BUTTON_A_PIN, BUTTON_B_PIN};
constexpr int USED_PINS[] = {IMU_SDA, IMU_SCL, LED_PIN, BUZZER_PIN,
  POWER_PIN, WIFI_PIN, BUTTON_A_PIN, BUTTON_B_PIN, ENCODER_A_PIN, ENCODER_B_PIN,
  IMU_INT_PIN, MIC_SCK, MIC_WS, MIC_SD};
// Conservative prototype whitelist: preserve boot straps, USB, UART and WROOM-2
// flash/PSRAM pins. LCD allocation must revisit this against the actual board.
constexpr bool safePin(int p) {
  return p == -1 || (p >= 1 && p <= 21 && p != 3 && p != 19 && p != 20)
    || (p >= 38 && p <= 42) || p == 47 || p == 48;
}
constexpr bool validPins() {
  for (size_t i = 0; i < sizeof(USED_PINS) / sizeof(USED_PINS[0]); ++i) {
    if (!safePin(USED_PINS[i])) return false;
    for (size_t j = i + 1; j < sizeof(USED_PINS) / sizeof(USED_PINS[0]); ++j)
      if (USED_PINS[i] >= 0 && USED_PINS[i] == USED_PINS[j]) return false;
  }
  return true;
}
static_assert(validPins(), "Conflicting/reserved GPIO: review Config.h and actual board wiring");
static_assert(AUDIO_ENABLED || (MIC_SCK == -1 && MIC_WS == -1 && MIC_SD == -1), "Assign all three microphone pins");
static_assert((IMU_SDA >= 0 && IMU_SCL >= 0) || (IMU_SDA == -1 && IMU_SCL == -1), "Assign both I2C pins");

constexpr uint8_t IMU_ADDRESS = 0x68, IMU_EXPECTED_ID = 0x70;
constexpr uint32_t I2C_HZ = 400000, I2C_TIMEOUT_MS = 5;
constexpr uint32_t IMU_SAMPLE_MS = 10, IMU_STALE_MS = 100, IMU_RETRY_MS = 2000;
constexpr uint32_t IMU_RESET_MS = 100, IMU_WAKE_MS = 100;
// Prototype face-detection tuning (g, deg/s). The accelerometer is lightly
// filtered before selecting the gravity-dominant axis.
constexpr float ACCEL_BIAS[] = {0, 0, 0}, GYRO_BIAS[] = {0, 0, 0};
constexpr float GRAVITY_MIN_G = 0.80f, GRAVITY_MAX_G = 1.20f;
constexpr float ACCEL_FILTER_ALPHA = 0.25f; // New-sample weight at 100 Hz.
constexpr float FACE_ENTER_G = 0.70f, FACE_HOLD_G = 0.60f;
constexpr float AXIS_ENTER_MARGIN_G = 0.10f, AXIS_HOLD_MARGIN_G = 0.06f;
constexpr float MOTION_ENTER_DPS = 35.0f, MOTION_EXIT_DPS = 15.0f;
constexpr uint32_t ORIENTATION_STABLE_MS = 300;
static_assert(ACCEL_FILTER_ALPHA > 0 && ACCEL_FILTER_ALPHA <= 1, "Invalid accelerometer filter");
// TODO: PROVISIONAL mapping only. Change this table, never OrientationManager.
constexpr AppMode FACE_MODES[] = {AppMode::AUDIO_VISUALIZER, AppMode::CLOCK,
  AppMode::IDLE_A, AppMode::IDLE_B, AppMode::TIMER, AppMode::SLEEP};
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30, BUTTON_LONG_PRESS_MS = 800;
// TODO: Confirm 25-minute default, 1-second..24-hour range and 1-minute encoder step.
constexpr uint32_t TIMER_DEFAULT_SECONDS = 25 * 60, TIMER_MIN_SECONDS = 1;
constexpr uint32_t TIMER_MAX_SECONDS = 24 * 60 * 60, TIMER_ENCODER_STEP_SECONDS = 60;
constexpr int ENCODER_MAX_PENDING_DETENTS = 1000; // Bound serial adapter accumulation.
constexpr uint16_t UI_BEEP_HZ = 1800, ALARM_HZ = 2400;
constexpr uint32_t UI_BEEP_MS = 40, ALARM_ON_MS = 250, ALARM_PERIOD_MS = 1000;
constexpr uint8_t BUZZER_RESOLUTION = 10;
constexpr uint16_t LED_COUNT = 16;
constexpr uint8_t LED_BRIGHTNESS = 32; // TODO: Tune within measured power budget.
constexpr float LED_PROGRESS_HUE = 0.33f, LED_TEST_HUE = 0.55f; // green / cyan
constexpr uint32_t LED_REFRESH_MS = 25, BREATH_PERIOD_MS = 2400;
// Same pulse widths as Adafruit NeoPixel 1.15.5 ESP32 backend, sent asynchronously.
constexpr uint32_t LED_RMT_HZ = 10000000, LED_TX_TIMEOUT_MS = 20;
constexpr uint16_t LED_ZERO_HIGH_TICKS = 4, LED_ZERO_LOW_TICKS = 8;
constexpr uint16_t LED_ONE_HIGH_TICKS = 8, LED_ONE_LOW_TICKS = 4;
constexpr uint16_t LED_RESET_US = 300;
constexpr uint32_t SAMPLE_RATE = 16000;
constexpr uint16_t FFT_SIZE = 512, AUDIO_READ_SAMPLES = 128;
constexpr uint8_t AUDIO_BANDS = 16, AUDIO_DMA_BUFFERS = 6;
// TODO: Confirm mic model, Philips framing, left slot and sample bit alignment.
constexpr bool AUDIO_LEFT_SLOT = true;
constexpr uint8_t AUDIO_RIGHT_SHIFT = 8; // Typical 24 valid bits in 32-bit slot.
constexpr float AUDIO_PCM_FULL_SCALE = 8388608.0f;
constexpr uint32_t AUDIO_STALE_MS = 200, AUDIO_WARMUP_MS = 80;
// Normalized full-scale amplitude; smoothing is history weight per FFT frame.
constexpr float AUDIO_NOISE_FLOOR = 0.002f, AUDIO_GAIN = 35.0f;
constexpr float AUDIO_SMOOTHING = 0.45f, PEAK_DECAY = 3.0f; // intensity / second
constexpr float AUDIO_COMPRESSION = 4.0f, AUDIO_MIN_HZ = 62.5f, AUDIO_MAX_HZ = 7500.0f;
constexpr float AUDIO_HUE_LOW = 0.0f, AUDIO_HUE_HIGH = 0.80f; // red -> violet
static_assert(FFT_SIZE >= 128 && (FFT_SIZE & (FFT_SIZE - 1)) == 0, "FFT size must be a power of two");
static_assert(AUDIO_BANDS == LED_COUNT, "v1 uses one logarithmic band per LED");
static_assert(AUDIO_BANDS % 4 == 0, "Serial band display uses groups of four");
static_assert(AUDIO_SMOOTHING >= 0 && AUDIO_SMOOTHING < 1 && AUDIO_GAIN > 0 && PEAK_DECAY > 0, "Invalid audio response tuning");
static_assert(AUDIO_RIGHT_SHIFT > 0 && AUDIO_RIGHT_SHIFT < 32, "PCM alignment must leave sign/headroom");
constexpr uint32_t NETWORK_TIMEOUT_MS = 12000;
constexpr const char* NTP_SERVER = "pool.ntp.org";
constexpr const char* TIMEZONE = "CST-8"; // TODO: Confirm location; China UTC+8, no DST.
constexpr uint32_t NTP_CHECK_MS = 1000;
constexpr int64_t VALID_TIME_EPOCH = 1704067200; // 2024-01-01: reject unset epoch.
constexpr uint32_t WEATHER_REFRESH_MS = 15 * 60 * 1000, WEATHER_MOCK_LATENCY_MS = 80;
constexpr uint32_t WEATHER_HTTP_TIMEOUT_MS = 1500; // Future bounded async provider.
constexpr float WEATHER_MOCK_TEMP_C = 24.0f; // Clearly labelled synthetic data.
constexpr bool DISPLAY_MOCK_LOG_ENABLED = false;
constexpr uint32_t DISPLAY_REFRESH_MS = 500, SLEEP_DISPLAY_REFRESH_MS = 5000;
constexpr uint32_t DEBUG_STREAM_MS = 250, DEBUG_LED_DURATION_MS = 5000;
constexpr uint16_t LOG_CAPACITY = 4096, LOG_LINE_SIZE = 384, LOG_WRITE_BUDGET = 64;
constexpr uint16_t COMMAND_SIZE = 96, COMMAND_READ_BUDGET = 32;
}
