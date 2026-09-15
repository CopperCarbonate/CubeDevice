#include "WeatherService.h"
#include "Config.h"
#include "Credentials.h"
#include "Log.h"
#include <stdio.h>
void WeatherService::init() { Log::info("[WEATHER] MOCK READY; no HTTP request/API key used"); }
void WeatherService::setPaused(bool paused) {
  paused_ = paused;
  if (paused_ && pending_) { pending_ = false; requested_ = true; }
}
const char* WeatherService::status() const { return paused_ ? "PAUSED" : pending_ ? "FETCHING_MOCK" : lastFailed_ ? "FAILED_USING_CACHE" : "MOCK"; }
void WeatherService::update(uint32_t now, bool connected) {
  if (paused_) return;
  if (pending_) {
    if (uint32_t(now - requestAt_) < Config::WEATHER_MOCK_LATENCY_MS) return;
    pending_ = false;
    if (failNext_ || !connected) {
      failNext_ = false; lastFailed_ = true; Log::info("[WEATHER] request failed; preserve last success"); return;
    }
    WeatherData next;
    next.valid = true; next.mock = true; next.temperatureC = Config::WEATHER_MOCK_TEMP_C; next.updatedAt = now;
    snprintf(next.description, sizeof(next.description), "mock (synthetic)");
    snprintf(next.location, sizeof(next.location), "%s", WEATHER_LOCATION[0] ? WEATHER_LOCATION : "TODO location");
    data_ = next; lastFailed_ = false; Log::info("[WEATHER] mock updated"); return;
  }
  if (connected && (requested_ || !attempted_ || uint32_t(now - attemptAt_) >= Config::WEATHER_REFRESH_MS)) {
    requested_ = false; attempted_ = true; pending_ = true; requestAt_ = attemptAt_ = now;
  }
}
