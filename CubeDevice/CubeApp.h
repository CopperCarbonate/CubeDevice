#pragma once
#include "IMU.h"
#include "OrientationManager.h"
#include "ModeManager.h"
#include "InputManager.h"
#include "EncoderInput.h"
#include "TimerService.h"
#include "Buzzer.h"
#include "LedRing.h"
#include "AudioInput.h"
#include "AudioVisualizer.h"
#include "NetworkManager.h"
#include "TimeService.h"
#include "WeatherService.h"
#include "DisplayManager.h"

// Single composition root. Modules never call one another; App wires events/lifecycle.
class CubeApp {
 public:
  void setup();
  void update();
 private:
  static void onExit(void* context, AppMode mode);
  static void onEnter(void* context, AppMode mode);
  void exitMode(AppMode mode);
  void enterMode(AppMode mode);
  void handleInputs(uint32_t now);
  void readCommands();
  void command(char* line);
  void printStatus();
  void printImu();
  void printFace();
  void printTimer();
  void printAudio();
  void printPins();
  DisplayModel displayModel(uint32_t now) const;
  IMU imu_;
  OrientationManager orientation_;
  ModeManager mode_;
  InputManager input_;
  EncoderInput encoder_;
  TimerService timer_;
  Buzzer buzzer_;
  LedRing leds_;
  AudioInput audio_;
  AudioVisualizer visualizer_;
  cube::NetworkManager network_;
  TimeService time_;
  WeatherService weather_;
  DisplayManager display_;
  enum class AudioTest { AUTO, RMS, FFT };
  AudioTest audioTest_ = AudioTest::AUTO;
  bool alarm_ = false, imuStream_ = false, audioStream_ = false, ledTest_ = false;
  uint32_t alarmAt_ = 0, debugAt_ = 0, ledTestAt_ = 0, ledEffectAt_ = 0;
  uint32_t maxLoopUs_ = 0;
  char command_[Config::COMMAND_SIZE] = {};
  size_t commandLength_ = 0;
  bool commandOverflow_ = false;
};
