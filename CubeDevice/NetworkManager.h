#pragma once
#include <stdint.h>
// Arduino-ESP32 3.3 also defines a global NetworkManager. Keep our module scoped.
namespace cube {
class NetworkManager {
 public:
  enum class State { DISCONNECTED, DISCONNECTING, CONNECTING, CONNECTED, FAILED, NO_CREDENTIALS };
  void init();
  void requestConnect() { requested_ = true; }
  void update(uint32_t now);
  bool connected() const { return state_ == State::CONNECTED; }
  const char* status() const;
  int rssi() const;
 private:
  State state_ = State::DISCONNECTED;
  bool requested_ = false;
  bool initialized_ = false;
  uint32_t connectAt_ = 0;
};
}
