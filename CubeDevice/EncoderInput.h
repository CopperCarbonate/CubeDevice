#pragma once
#include <stdint.h>
// A future GPIO/I2C encoder adapter submits signed detents here. No hardware assumptions.
class EncoderInput {
 public:
  void init();
  void update() {} // TODO: implement adapter after encoder model/pins are frozen.
  void injectDelta(int delta);
  int takeDelta() { int d = delta_; delta_ = 0; return d; }
 private:
  int delta_ = 0;
};
