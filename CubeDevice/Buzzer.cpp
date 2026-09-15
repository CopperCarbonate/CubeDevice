#include "Buzzer.h"
#include "Config.h"
#include "Log.h"
#include <esp_arduino_version.h>
#if ESP_ARDUINO_VERSION_MAJOR < 3
#error "CubeDevice requires Arduino-ESP32 3.x (pin-based LEDC and IDF standard I2S)"
#endif
bool Buzzer::init() {
  if (Config::BUZZER_PIN < 0) { Log::info("[BUZZER] DISABLED"); return false; }
  ready_ = ledcAttach(Config::BUZZER_PIN, Config::UI_BEEP_HZ, Config::BUZZER_RESOLUTION);
  if (ready_) ledcWriteTone(Config::BUZZER_PIN, 0);
  Log::info("[BUZZER] %s", ready_ ? "READY" : "FAILED LEDC attach"); return ready_;
}
void Buzzer::beep(uint16_t frequency, uint32_t duration) {
  if (!ready_) return;
  if (!frequency || !duration) { stop(); return; }
  active_ = ledcWriteTone(Config::BUZZER_PIN, frequency) != 0;
  startedAt_ = millis(); duration_ = duration;
  if (!active_) Log::info("[BUZZER] FAILED tone");
}
void Buzzer::stop() { if (ready_ && active_) ledcWriteTone(Config::BUZZER_PIN, 0); active_ = false; }
void Buzzer::update(uint32_t now) { if (active_ && uint32_t(now - startedAt_) >= duration_) stop(); }
