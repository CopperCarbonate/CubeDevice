#include "IMU.h"
#include "Config.h"
#include "Log.h"
#include <Wire.h>
namespace {
constexpr uint8_t WHO_AM_I = 0x75, PWR_MGMT_1 = 0x6B, ACCEL_XOUT_H = 0x3B;
// MPU6500 register map: ±250 deg/s (131 LSB/dps), ±2g (16384 LSB/g),
// gyro DLPF 41Hz, accel DLPF 44.8Hz, 1kHz/(9+1)=100Hz sample rate.
constexpr uint8_t REGISTERS[] = {0x6C, 0x1A, 0x19, 0x1B, 0x1C, 0x1D};
constexpr uint8_t VALUES[] = {0x00, 0x03, 0x09, 0x00, 0x00, 0x03};
int16_t signed16(const uint8_t* p) { return static_cast<int16_t>((uint16_t(p[0]) << 8) | p[1]); }
}
bool IMU::writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(Config::IMU_ADDRESS); Wire.write(reg); Wire.write(value);
  return Wire.endTransmission() == 0;
}
bool IMU::readRegisters(uint8_t reg, uint8_t* dest, uint8_t count) {
  Wire.beginTransmission(Config::IMU_ADDRESS); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(Config::IMU_ADDRESS, count) != count) return false;
  for (uint8_t i = 0; i < count; ++i) dest[i] = Wire.read();
  return true;
}
bool IMU::init(uint32_t now) {
  if (Config::IMU_SDA < 0 || Config::IMU_SCL < 0) { Log::info("[IMU] DISABLED"); return false; }
  if (!Wire.begin(Config::IMU_SDA, Config::IMU_SCL, Config::I2C_HZ)) {
    Log::info("[IMU] Wire.begin FAILED; check pins, reboot after correction"); return false;
  }
  Wire.setTimeOut(Config::I2C_TIMEOUT_MS);
  state_ = State::RESET; stateAt_ = now;
  Log::info("[IMU] init pending address=0x%02X", Config::IMU_ADDRESS);
  return true;
}
void IMU::fail(uint32_t now) {
  ++errors_; hasSample_ = false; state_ = State::RETRY; stateAt_ = now;
  Log::info("[IMU] FAILED who=0x%02X errors=%lu; retry in %lu ms", who_,
    (unsigned long)errors_, (unsigned long)Config::IMU_RETRY_MS);
}
bool IMU::valid(uint32_t now) const { return ready() && hasSample_ && uint32_t(now - sampleAt_) <= Config::IMU_STALE_MS; }
bool IMU::update(uint32_t now) {
  switch (state_) {
    case State::INACTIVE: return false;
    case State::RETRY:
      if (uint32_t(now - stateAt_) >= Config::IMU_RETRY_MS) state_ = State::RESET;
      return false;
    case State::RESET:
      if (!writeRegister(PWR_MGMT_1, 0x80)) { fail(now); return false; }
      state_ = State::WAKE; stateAt_ = now; return false;
    case State::WAKE:
      if (uint32_t(now - stateAt_) < Config::IMU_RESET_MS) return false;
      if (!writeRegister(PWR_MGMT_1, 0x01)) { fail(now); return false; }
      state_ = State::CONFIGURE; stateAt_ = now; configStep_ = 0; return false;
    case State::CONFIGURE:
      if (uint32_t(now - stateAt_) < Config::IMU_WAKE_MS) return false;
      if (configStep_ == 0) {
        if (!readRegisters(WHO_AM_I, &who_, 1)) { fail(now); return false; }
        Log::info("[IMU] WHO_AM_I=0x%02X expected=0x%02X", who_, Config::IMU_EXPECTED_ID);
        if (who_ != Config::IMU_EXPECTED_ID) { fail(now); return false; }
      } else if (configStep_ <= sizeof(REGISTERS)) {
        const uint8_t i = configStep_ - 1;
        uint8_t readback = 0;
        if (!writeRegister(REGISTERS[i], VALUES[i]) || !readRegisters(REGISTERS[i], &readback, 1)
            || readback != VALUES[i]) { fail(now); return false; }
      } else { state_ = State::READY; Log::info("[IMU] READY g / deg/s"); }
      ++configStep_; return false;
    case State::READY: break;
  }
  if (uint32_t(now - pollAt_) < Config::IMU_SAMPLE_MS) return false;
  pollAt_ = now;
  uint8_t raw[14]; // Accel, temperature (ignored), gyro in one coherent burst.
  if (!readRegisters(ACCEL_XOUT_H, raw, sizeof(raw))) { fail(now); return false; }
  data_ = {signed16(raw) / 16384.0f - Config::ACCEL_BIAS[0],
    signed16(raw + 2) / 16384.0f - Config::ACCEL_BIAS[1],
    signed16(raw + 4) / 16384.0f - Config::ACCEL_BIAS[2],
    signed16(raw + 8) / 131.0f - Config::GYRO_BIAS[0],
    signed16(raw + 10) / 131.0f - Config::GYRO_BIAS[1],
    signed16(raw + 12) / 131.0f - Config::GYRO_BIAS[2]};
  sampleAt_ = now; hasSample_ = true; return true;
}
