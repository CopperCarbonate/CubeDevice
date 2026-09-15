#include "InputManager.h"
#include "Config.h"
#include "Log.h"
void InputManager::init(uint32_t now) {
  for (unsigned i = 0; i < static_cast<unsigned>(Button::COUNT); ++i) {
    int pin = Config::BUTTON_PINS[i];
    if (pin >= 0) pinMode(pin, INPUT_PULLUP); // TODO: confirm active-low wiring.
    buttons_[i].init(pin >= 0 && digitalRead(pin) == LOW, now);
    Log::info("[INPUT] button=%u pin=%d %s", i, pin, pin < 0 ? "DISABLED (Serial injection available)" : "configured active LOW");
  }
}
void InputManager::update(uint32_t now) {
  for (unsigned i = 0; i < static_cast<unsigned>(Button::COUNT); ++i)
    if (Config::BUTTON_PINS[i] >= 0) buttons_[i].update(digitalRead(Config::BUTTON_PINS[i]) == LOW, now);
}
