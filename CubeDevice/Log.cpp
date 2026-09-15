#include "Log.h"
#include <stdarg.h>
#include <stdio.h>
char Log::buffer_[Config::LOG_CAPACITY];
size_t Log::head_ = 0, Log::tail_ = 0, Log::used_ = 0;
uint32_t Log::dropped_ = 0;
void Log::info(const char* format, ...) {
  char line[Config::LOG_LINE_SIZE];
  va_list args;
  va_start(args, format);
  int count = vsnprintf(line, sizeof(line), format, args);
  va_end(args);
  if (count < 0 || static_cast<size_t>(count) + 1 > sizeof(line) ||
      static_cast<size_t>(count) + 1 > sizeof(buffer_) - used_) { ++dropped_; return; }
  for (int i = 0; i < count; ++i) {
    buffer_[head_] = line[i]; head_ = (head_ + 1) % sizeof(buffer_); ++used_;
  }
  buffer_[head_] = '\n'; head_ = (head_ + 1) % sizeof(buffer_); ++used_;
}
void Log::update() {
  int available = Serial.availableForWrite();
  if (available <= 0 || !used_) return;
  size_t count = min(used_, min(static_cast<size_t>(available), static_cast<size_t>(Config::LOG_WRITE_BUDGET)));
  count = min(count, sizeof(buffer_) - tail_);
  size_t written = Serial.write(reinterpret_cast<uint8_t*>(buffer_ + tail_), count);
  tail_ = (tail_ + written) % sizeof(buffer_); used_ -= written;
}
uint32_t Log::dropped() { return dropped_; }
