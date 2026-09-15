#include "TimeService.h"
#include "Config.h"
#include "Log.h"
#include <stdlib.h>
void TimeService::init() { setenv("TZ", Config::TIMEZONE, 1); tzset(); Log::info("[TIME] READY; waiting for WiFi/NTP tz=%s", Config::TIMEZONE); }
void TimeService::update(uint32_t now, bool connected) {
  if (connected && !wasConnected_) {
    configTzTime(Config::TIMEZONE, Config::NTP_SERVER); // SDK SNTP runs asynchronously.
    Log::info("[TIME] NTP requested");
  }
  wasConnected_ = connected;
  if (uint32_t(now - checkedAt_) < Config::NTP_CHECK_MS) return;
  checkedAt_ = now;
  const time_t epoch = time(nullptr);
  if (!synced_ && epoch >= Config::VALID_TIME_EPOCH) { synced_ = true; Log::info("[TIME] valid system time; maintained while offline until power loss"); }
}
bool TimeService::localTime(tm& value) const {
  const time_t epoch = time(nullptr);
  return epoch >= Config::VALID_TIME_EPOCH && localtime_r(&epoch, &value) != nullptr;
}
