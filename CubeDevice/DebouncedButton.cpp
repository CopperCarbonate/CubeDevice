#include "InputManager.h"
#include "Config.h"
void DebouncedButton::init(bool down, uint32_t now) {
  raw_ = stable_ = down; armed_ = !down; changedAt_ = downAt_ = now;
  press_ = longPress_ = longSent_ = false;
}
void DebouncedButton::update(bool down, uint32_t now) {
  if (down != raw_) { raw_ = down; changedAt_ = now; }
  if (stable_ != raw_ && uint32_t(now - changedAt_) >= Config::BUTTON_DEBOUNCE_MS) {
    stable_ = raw_;
    if (!stable_) { armed_ = true; longSent_ = false; }
    else { downAt_ = now; if (armed_) press_ = true; }
  }
  if (stable_ && armed_ && !longSent_ && uint32_t(now - downAt_) >= Config::BUTTON_LONG_PRESS_MS) {
    longPress_ = true; longSent_ = true;
  }
}
bool DebouncedButton::takePress() { bool r = press_; press_ = false; return r; }
bool DebouncedButton::takeLongPress() { bool r = longPress_; longPress_ = false; return r; }
