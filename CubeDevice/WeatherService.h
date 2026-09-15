#pragma once
#include <stdint.h>
struct WeatherData {
  bool valid = false, mock = true;
  float temperatureC = 0;
  char description[48] = "unavailable";
  char location[64] = "unset";
  uint32_t updatedAt = 0;
};
// v1 mock with async-shaped request/poll contract. A real provider must use a
// bounded background request or incremental transport, never HTTPClient::GET in loop.
class WeatherService {
 public:
  void init();
  void setPaused(bool paused);
  void update(uint32_t now, bool connected);
  void requestRefresh() { requested_ = true; }
  void failNext() { failNext_ = true; requested_ = true; }
  const WeatherData& data() const { return data_; }
  const char* status() const;
 private:
  WeatherData data_;
  bool paused_ = false, pending_ = false, requested_ = true, failNext_ = false;
  bool attempted_ = false, lastFailed_ = false;
  uint32_t requestAt_ = 0, attemptAt_ = 0;
};
