#pragma once
#include "Types.h"
class OrientationManager {
 public:
  bool update(const ImuData& data, bool fresh, bool valid, uint32_t now);
  CubeFace face() const { return face_; } // Last confirmed face retained during motion/fault.
  CubeFace candidate() const { return candidate_; }
  bool moving() const { return moving_; }
 private:
  CubeFace face_ = CubeFace::UNKNOWN, candidate_ = CubeFace::UNKNOWN;
  bool moving_ = true;
  uint32_t candidateAt_ = 0, lastFreshAt_ = 0;
  bool seenSample_ = false, filterReady_ = false;
  float filteredAccel_[3] = {};
};
