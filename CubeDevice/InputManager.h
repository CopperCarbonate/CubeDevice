#pragma once
#include "Types.h"
// Hardware-independent debouncer also used by deterministic tests.
class DebouncedButton {
 public:
  void init(bool down, uint32_t now);
  void update(bool down, uint32_t now);
  bool takePress();
  bool takeLongPress();
  void injectPress() { press_ = true; }
 private:
  bool raw_ = false, stable_ = false, armed_ = true;
  bool press_ = false, longPress_ = false, longSent_ = false;
  uint32_t changedAt_ = 0, downAt_ = 0;
};
class InputManager {
 public:
  void init(uint32_t now);
  void update(uint32_t now);
  bool takePress(Button b) { return buttons_[static_cast<unsigned>(b)].takePress(); }
  bool takeLongPress(Button b) { return buttons_[static_cast<unsigned>(b)].takeLongPress(); }
  void injectPress(Button b) { buttons_[static_cast<unsigned>(b)].injectPress(); }
 private:
  DebouncedButton buttons_[static_cast<unsigned>(Button::COUNT)];
};
