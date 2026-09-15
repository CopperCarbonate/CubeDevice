#include "EncoderInput.h"
#include "Log.h"
void EncoderInput::init() { Log::info("[ENCODER] MOCK; Serial: encoder <signed detents>"); }
void EncoderInput::injectDelta(int delta) {
  const int limit = Config::ENCODER_MAX_PENDING_DETENTS;
  delta_ = constrain(delta_ + constrain(delta, -limit, limit), -limit, limit);
}
