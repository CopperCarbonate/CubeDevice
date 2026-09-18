#include "OrientationManager.h"
#include "Config.h"
#include <math.h>
bool OrientationManager::update(const ImuData& d, bool fresh, bool valid, uint32_t now) {
  if (!valid) { candidate_ = CubeFace::UNKNOWN; moving_ = true; filterReady_ = false; return false; }
  if (!fresh) return false; // Never accumulate stable time from duplicate/stale samples.
  if (seenSample_ && uint32_t(now - lastFreshAt_) > Config::IMU_STALE_MS) {
    candidate_ = CubeFace::UNKNOWN; moving_ = true; filterReady_ = false;
  }
  lastFreshAt_ = now; seenSample_ = true;
  const float raw[] = {d.ax, d.ay, d.az};
  const float gravity = sqrtf(d.ax*d.ax + d.ay*d.ay + d.az*d.az);
  const float rotation = sqrtf(d.gx*d.gx + d.gy*d.gy + d.gz*d.gz);
  if (!isfinite(gravity) || !isfinite(rotation) || gravity < Config::GRAVITY_MIN_G ||
      gravity > Config::GRAVITY_MAX_G || rotation > (moving_ ? Config::MOTION_EXIT_DPS : Config::MOTION_ENTER_DPS)) {
    moving_ = true; candidate_ = CubeFace::UNKNOWN; return false;
  }
  // Filter only samples which passed the gravity/rotation validity gates. This
  // damps vibration without allowing movement spikes to drag the estimate.
  if (!filterReady_) {
    for (unsigned i = 0; i < 3; ++i) filteredAccel_[i] = raw[i];
    filterReady_ = true;
  } else {
    for (unsigned i = 0; i < 3; ++i)
      filteredAccel_[i] += Config::ACCEL_FILTER_ALPHA * (raw[i] - filteredAccel_[i]);
  }
  const float* a = filteredAccel_;
  moving_ = false;
  unsigned axis = 0;
  for (unsigned i = 1; i < 3; ++i) if (fabsf(a[i]) > fabsf(a[axis])) axis = i;
  float runnerUp = 0;
  for (unsigned i = 0; i < 3; ++i) if (i != axis && fabsf(a[i]) > runnerUp) runnerUp = fabsf(a[i]);
  const CubeFace found = static_cast<CubeFace>(axis * 2 + (a[axis] < 0 ? 1 : 0));
  const bool holding = found == face_;
  if (fabsf(a[axis]) < (holding ? Config::FACE_HOLD_G : Config::FACE_ENTER_G) ||
      fabsf(a[axis]) - runnerUp < (holding ? Config::AXIS_HOLD_MARGIN_G : Config::AXIS_ENTER_MARGIN_G)) {
    candidate_ = CubeFace::UNKNOWN; return false;
  }
  if (found == face_) { candidate_ = found; candidateAt_ = now; return false; }
  if (found != candidate_) { candidate_ = found; candidateAt_ = now; return false; }
  if (uint32_t(now - candidateAt_) < Config::ORIENTATION_STABLE_MS) return false;
  face_ = found; return true;
}
