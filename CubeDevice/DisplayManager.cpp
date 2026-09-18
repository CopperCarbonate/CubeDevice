#include "DisplayManager.h"
#include "Config.h"
#include "Log.h"
bool DisplayManager::init() { Log::info("[DISPLAY] Serial MOCK READY; no LCD pins/registers/timings configured"); return true; }
void DisplayManager::setBacklight(bool enabled) {
  if (enabled == backlight_) return;
  backlight_ = enabled; dirty_ = true; Log::info("[DISPLAY] mock backlight=%s", enabled ? "ON" : "OFF");
}
void DisplayManager::update(uint32_t now, const DisplayModel& m) {
  if (!Config::DISPLAY_MOCK_LOG_ENABLED) return;
  uint32_t interval = m.mode == AppMode::SLEEP ? Config::SLEEP_DISPLAY_REFRESH_MS : Config::DISPLAY_REFRESH_MS;
  if (!dirty_ && uint32_t(now - renderedAt_) < interval) return;
  renderedAt_ = now; dirty_ = false; render(m);
}
void DisplayManager::render(const DisplayModel& m) {
  switch (m.mode) {
    case AppMode::TIMER: {
      uint32_t seconds = (m.remainingMs + 999) / 1000; // Ceil: don't show 00:00 early.
      Log::info("[LCD MOCK] MODE: TIMER STATE: %s SET: %lu:%02lu TIME: %lu:%02lu FACE: %s IMU:%s",
        name(m.timerState), (unsigned long)(m.durationSeconds / 60), (unsigned long)(m.durationSeconds % 60),
        (unsigned long)(seconds / 60), (unsigned long)(seconds % 60), name(m.face), m.imuValid ? (m.moving ? "MOVING" : "OK") : "FAULT"); break;
    }
    case AppMode::CLOCK: {
      char clock[64] = "UNSYNCED";
      if (m.timeValid) strftime(clock, sizeof(clock), "%H:%M:%S %Y-%m-%d %a", &m.clock);
      Log::info("[LCD MOCK] MODE: CLOCK %s WIFI:%s WEATHER:%s LOCATION:%s TEMP:%s%.1fC FACE:%s",
        clock, m.wifiConnected ? "ON" : "OFF", m.weather.description, m.weather.location,
        m.weather.valid ? "" : "UNAVAILABLE/placeholder ", m.weather.temperatureC, name(m.face)); break;
    }
    case AppMode::AUDIO_VISUALIZER:
      Log::info("[LCD MOCK] MODE: AUDIO INPUT:%s RMS:%.5f PEAK BAND:%d HZ:%.1f FACE:%s",
        m.audioRunning ? "RUNNING" : "DISABLED/FAULT", m.rms, m.peakBand, m.peakHz, name(m.face)); break;
    case AppMode::IDLE_A: case AppMode::IDLE_B:
      Log::info("[LCD MOCK] MODE:%s %s animation FACE:%s", name(m.mode), name(m.mode), name(m.face)); break;
    case AppMode::SLEEP: Log::info("[LCD MOCK] MODE:SLEEP BACKLIGHT:OFF FACE:%s IMU:%s", name(m.face), m.imuValid ? "OK" : "FAULT"); break;
    default: Log::info("[LCD MOCK] MODE:UNKNOWN waiting for stable IMU FACE:%s", name(m.face)); break;
  }
}
