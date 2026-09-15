#include "ModeManager.h"
#include "Config.h"
AppMode ModeManager::mapFace(CubeFace face) {
  return face == CubeFace::UNKNOWN ? AppMode::UNKNOWN : Config::FACE_MODES[static_cast<unsigned>(face)];
}
void ModeManager::togglePower(CubeFace face) { powerSleep_ = !powerSleep_; sleepFace_ = face; }
void ModeManager::update(CubeFace face) {
  if (powerSleep_ && face != CubeFace::UNKNOWN && face != sleepFace_) powerSleep_ = false;
  const AppMode next = powerSleep_ ? AppMode::SLEEP : mapFace(face);
  if (next == current_) return;
  if (exit_) exit_(context_, current_);
  current_ = next;
  if (enter_) enter_(context_, current_);
}
