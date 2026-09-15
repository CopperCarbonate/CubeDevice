#pragma once
#include "Types.h"
class ModeManager {
 public:
  using Hook = void (*)(void* context, AppMode mode);
  void init(void* context, Hook exit, Hook enter) { context_ = context; exit_ = exit; enter_ = enter; }
  void update(CubeFace face);
  void togglePower(CubeFace face);
  AppMode current() const { return current_; }
  bool powerSleeping() const { return powerSleep_; }
  static AppMode mapFace(CubeFace face);
 private:
  AppMode current_ = AppMode::UNKNOWN;
  CubeFace sleepFace_ = CubeFace::UNKNOWN;
  bool powerSleep_ = false;
  void* context_ = nullptr;
  Hook exit_ = nullptr, enter_ = nullptr;
};
