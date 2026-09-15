#pragma once
#include <stdint.h>

enum class CubeFace : uint8_t { POS_X, NEG_X, POS_Y, NEG_Y, POS_Z, NEG_Z, UNKNOWN };
enum class AppMode : uint8_t { TIMER, CLOCK, AUDIO_VISUALIZER, IDLE_A, IDLE_B, SLEEP, UNKNOWN };
enum class TimerState : uint8_t { READY, RUNNING, PAUSED, FINISHED };
enum class Button : uint8_t { POWER, WIFI, A, B, COUNT };
struct ImuData { float ax = 0, ay = 0, az = 0, gx = 0, gy = 0, gz = 0; };
inline const char* name(CubeFace f) {
  const char* names[] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z", "UNKNOWN"};
  return names[static_cast<unsigned>(f)];
}
inline const char* name(AppMode m) {
  const char* names[] = {"TIMER", "CLOCK", "AUDIO_VISUALIZER", "IDLE_A", "IDLE_B", "SLEEP", "UNKNOWN"};
  return names[static_cast<unsigned>(m)];
}
inline const char* name(TimerState s) {
  const char* names[] = {"READY", "RUNNING", "PAUSED", "FINISHED"};
  return names[static_cast<unsigned>(s)];
}
