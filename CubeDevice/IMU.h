#pragma once
#include "Types.h"
class IMU {
 public:
  bool init(uint32_t now);
  bool update(uint32_t now); // true only for a new successful sample
  bool ready() const { return state_ == State::READY; }
  bool valid(uint32_t now) const;
  uint8_t whoAmI() const { return who_; }
  uint32_t errors() const { return errors_; }
  uint32_t sampleAt() const { return sampleAt_; }
  const ImuData& data() const { return data_; }
 private:
  enum class State { INACTIVE, RESET, WAKE, CONFIGURE, READY, RETRY };
  bool writeRegister(uint8_t reg, uint8_t value);
  bool readRegisters(uint8_t reg, uint8_t* dest, uint8_t count);
  void fail(uint32_t now);
  State state_ = State::INACTIVE;
  uint32_t stateAt_ = 0, pollAt_ = 0, sampleAt_ = 0, errors_ = 0;
  uint8_t who_ = 0, configStep_ = 0;
  bool hasSample_ = false;
  ImuData data_;
};
