#pragma once
#include <stdint.h>
#include <time.h>
class TimeService {
 public:
  void init();
  void update(uint32_t now, bool connected);
  bool localTime(tm& value) const;
  bool synced() const { return synced_; }
 private:
  bool wasConnected_ = false, synced_ = false;
  uint32_t checkedAt_ = 0;
};
