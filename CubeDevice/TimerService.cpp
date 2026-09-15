#include "TimerService.h"
#include "Config.h"
TimerService::TimerService() : durationMs_(Config::TIMER_DEFAULT_SECONDS * 1000), remainingMs_(durationMs_) {}
bool TimerService::setDuration(uint32_t seconds) {
  if (state_ != TimerState::READY || seconds < Config::TIMER_MIN_SECONDS || seconds > Config::TIMER_MAX_SECONDS) return false;
  durationMs_ = remainingMs_ = seconds * 1000; return true;
}
bool TimerService::start(uint32_t now) {
  if (state_ != TimerState::READY) return false;
  remainingMs_ = durationMs_; lastAt_ = now; state_ = TimerState::RUNNING; finishedEvent_ = false; return true;
}
void TimerService::update(uint32_t now) {
  if (state_ != TimerState::RUNNING) return;
  uint32_t elapsed = now - lastAt_; lastAt_ = now;
  if (elapsed >= remainingMs_) { remainingMs_ = 0; state_ = TimerState::FINISHED; finishedEvent_ = true; }
  else remainingMs_ -= elapsed;
}
bool TimerService::pause(uint32_t now) {
  update(now); // Deadline wins over a simultaneous pause.
  if (state_ != TimerState::RUNNING) return false;
  state_ = TimerState::PAUSED; return true;
}
bool TimerService::resume(uint32_t now) {
  if (state_ != TimerState::PAUSED) return false;
  lastAt_ = now; state_ = TimerState::RUNNING; return true;
}
void TimerService::reset() { state_ = TimerState::READY; remainingMs_ = durationMs_; finishedEvent_ = false; }
void TimerService::buttonA(uint32_t now) {
  switch (state_) {
    case TimerState::READY: start(now); break;
    case TimerState::RUNNING: pause(now); break;
    case TimerState::PAUSED: resume(now); break;
    case TimerState::FINISHED: reset(); break; // A acknowledges; next A starts.
  }
}
bool TimerService::takeFinishedEvent() { bool result = finishedEvent_; finishedEvent_ = false; return result; }
