#include "CubeApp.h"
#include "Log.h"
#include <esp_arduino_version.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
namespace {
bool parseNumber(const char* text, long minimum, long maximum, long& value) {
  if (!text || !*text) return false;
  errno = 0; char* end = nullptr; value = strtol(text, &end, 10);
  return errno == 0 && *end == '\0' && value >= minimum && value <= maximum;
}
}
void CubeApp::setup() {
  Serial.begin(Config::SERIAL_BAUD); // Never wait for host/USB connection.
  Log::info("[BOOT] CubeDevice %s board=%s core=%s baud=%lu", Config::VERSION, Config::BOARD,
    ESP_ARDUINO_VERSION_STR, (unsigned long)Config::SERIAL_BAUD);
  printPins();
  const uint32_t now = millis();
  imu_.init(now); input_.init(now); encoder_.init(); buzzer_.init(); leds_.init(); audio_.init();
  Log::info("[TIMER] READY; default=%lu seconds", (unsigned long)timer_.durationSeconds());
  Log::info("[FFT] READY; size=%u sampleRate=%lu; RMS/FFT diagnostics available", Config::FFT_SIZE, (unsigned long)Config::SAMPLE_RATE);
  network_.init(); time_.init(); weather_.init(); display_.init();
  mode_.init(this, onExit, onEnter);
  Log::info("[BOOT] face=%s mode=%s; mapping is PROVISIONAL; type help/status", name(orientation_.face()), name(mode_.current()));
}
void CubeApp::printPins() {
  Log::info("[PINS] TODO prototype: IMU SDA=%d SCL=%d addr=0x%02X INT=%d; LED=%d count=%u; BUZZER=%d",
    Config::IMU_SDA, Config::IMU_SCL, Config::IMU_ADDRESS, Config::IMU_INT_PIN, Config::LED_PIN, Config::LED_COUNT, Config::BUZZER_PIN);
  Log::info("[PINS] POWER=%d WIFI=%d A=%d B=%d ENC_A=%d ENC_B=%d; MIC SCK=%d WS=%d SD=%d; LCD=MOCK",
    Config::POWER_PIN, Config::WIFI_PIN, Config::BUTTON_A_PIN, Config::BUTTON_B_PIN,
    Config::ENCODER_A_PIN, Config::ENCODER_B_PIN, Config::MIC_SCK, Config::MIC_WS, Config::MIC_SD);
  for (unsigned i = 0; i < 6; ++i) Log::info("[MAP TODO] %s -> %s", name(static_cast<CubeFace>(i)), name(Config::FACE_MODES[i]));
}
void CubeApp::onExit(void* context, AppMode mode) { static_cast<CubeApp*>(context)->exitMode(mode); }
void CubeApp::onEnter(void* context, AppMode mode) { static_cast<CubeApp*>(context)->enterMode(mode); }
void CubeApp::exitMode(AppMode mode) {
  Log::info("[MODE] EXIT %s", name(mode));
  audio_.stop(); visualizer_.reset(); audioTest_ = AudioTest::AUTO; ledTest_ = false;
  leds_.clear(); buzzer_.stop();
}
void CubeApp::enterMode(AppMode mode) {
  Log::info("[MODE] ENTER %s face=%s", name(mode), name(orientation_.face()));
  bool sleep = mode == AppMode::SLEEP;
  display_.setBacklight(!sleep); display_.invalidate(); weather_.setPaused(sleep);
  if (mode == AppMode::AUDIO_VISUALIZER) audio_.start(millis());
  if (!sleep && !alarm_) buzzer_.beep(Config::UI_BEEP_HZ, Config::UI_BEEP_MS);
  if (!sleep && alarm_) alarmAt_ = millis() - Config::ALARM_PERIOD_MS;
  // Timer continues across modes. Sleep silences reminders but preserves an unacknowledged finish.
}
void CubeApp::handleInputs(uint32_t now) {
  if (input_.takePress(Button::POWER)) mode_.togglePower(orientation_.face());
  if (input_.takePress(Button::WIFI)) network_.requestConnect();
  mode_.update(orientation_.face());
  bool a = input_.takePress(Button::A), b = input_.takePress(Button::B);
  for (unsigned i = 0; i < static_cast<unsigned>(Button::COUNT); ++i) {
    if (input_.takeLongPress(static_cast<Button>(i))) Log::info("[INPUT] long press %u (reserved; no extra action)", i);
  }
  if (a || b) {
    // A/B acknowledge a finished timer from any face, including software sleep.
    if (timer_.state() == TimerState::FINISHED) {
      alarm_ = false; buzzer_.stop(); timer_.reset(); display_.invalidate();
    } else if (mode_.current() == AppMode::TIMER) {
      if (b) { timer_.reset(); alarm_ = false; buzzer_.stop(); } // B wins simultaneous A/B.
      else timer_.buttonA(now);
      display_.invalidate();
      if (!alarm_) buzzer_.beep(Config::UI_BEEP_HZ, Config::UI_BEEP_MS);
    }
  }
  int delta = encoder_.takeDelta();
  if (delta && mode_.current() == AppMode::TIMER && timer_.state() == TimerState::READY) {
    int64_t seconds = int64_t(timer_.durationSeconds()) + int64_t(delta) * Config::TIMER_ENCODER_STEP_SECONDS;
    seconds = max(int64_t(Config::TIMER_MIN_SECONDS), min(seconds, int64_t(Config::TIMER_MAX_SECONDS)));
    timer_.setDuration(uint32_t(seconds)); display_.invalidate();
  }
}
void CubeApp::update() {
  const uint32_t startedUs = micros(), now = millis();
  input_.update(now); encoder_.update();
  bool fresh = imu_.update(now);
  if (orientation_.update(imu_.data(), fresh, imu_.valid(now), now)) printFace();
  mode_.update(orientation_.face());
  timer_.update(now); // Expiry before commands/buttons gives deterministic boundary behavior.
  if (timer_.takeFinishedEvent()) {
    alarm_ = true; alarmAt_ = now - Config::ALARM_PERIOD_MS;
    Log::info("[TIMER] FINISHED event; A/B acknowledge"); display_.invalidate();
  }
  readCommands(); handleInputs(millis());
  // Refresh timestamps after bounded I2C/SDK work, especially before updating a newly started tone.
  buzzer_.update(millis());
  if (alarm_ && mode_.current() != AppMode::SLEEP && uint32_t(now - alarmAt_) >= Config::ALARM_PERIOD_MS) {
    alarmAt_ = now; buzzer_.beep(Config::ALARM_HZ, Config::ALARM_ON_MS);
  }
  network_.update(now); time_.update(now, network_.connected()); weather_.update(now, network_.connected());
  bool audioAllowed = mode_.current() != AppMode::SLEEP &&
    (mode_.current() == AppMode::AUDIO_VISUALIZER || audioTest_ != AudioTest::AUTO);
  if (audioAllowed) {
    audio_.update(millis()); visualizer_.update(millis());
    if (audio_.takeFrame(visualizer_.frameBuffer())) visualizer_.process(millis(), audioTest_ != AudioTest::RMS);
  }
  if (ledTest_ && uint32_t(now - ledTestAt_) >= Config::DEBUG_LED_DURATION_MS) { ledTest_ = false; leds_.clear(); }
  if (uint32_t(now - ledEffectAt_) >= Config::LED_REFRESH_MS) {
    ledEffectAt_ = now;
    if (ledTest_) leds_.breathing(now, Config::LED_TEST_HUE);
    else if (audioAllowed && audioTest_ != AudioTest::RMS) leds_.audioVisualization(visualizer_.levels(), visualizer_.hues(), Config::AUDIO_BANDS);
    else if (mode_.current() == AppMode::TIMER) leds_.progress(float(timer_.remainingMs()) / (timer_.durationSeconds() * 1000.0f));
  }
  leds_.update(millis()); display_.update(millis(), displayModel(millis()));
  if (uint32_t(now - debugAt_) >= Config::DEBUG_STREAM_MS) {
    debugAt_ = now; if (imuStream_) printImu(); if (audioStream_) printAudio();
  }
  Log::update();
  maxLoopUs_ = max(maxLoopUs_, uint32_t(micros() - startedUs));
}
DisplayModel CubeApp::displayModel(uint32_t now) const {
  DisplayModel m;
  m.mode = mode_.current(); m.face = orientation_.face(); m.moving = orientation_.moving(); m.imuValid = imu_.valid(now);
  m.timerState = timer_.state(); m.durationSeconds = timer_.durationSeconds(); m.remainingMs = timer_.remainingMs();
  m.timeValid = time_.localTime(m.clock); m.wifiConnected = network_.connected(); m.weather = weather_.data();
  m.rms = visualizer_.rms(); m.peakHz = visualizer_.peakHz(); m.peakBand = visualizer_.peakBand(); m.audioRunning = audio_.running();
  return m;
}
void CubeApp::printStatus() {
  Log::info("[STATUS] version=%s core=%s uptime=%lu face=%s mode=%s powerSleep=%u heap=%lu maxLoopUs=%lu logDrops=%lu",
    Config::VERSION, ESP_ARDUINO_VERSION_STR, (unsigned long)millis(), name(orientation_.face()), name(mode_.current()),
    mode_.powerSleeping(), (unsigned long)ESP.getFreeHeap(), (unsigned long)maxLoopUs_, (unsigned long)Log::dropped());
  Log::info("[STATUS] IMU=%s LED=%u BUZZER=%u AUDIO=%u WIFI=%s TIME=%s WEATHER=%s DISPLAY=SERIAL_MOCK",
    imu_.valid(millis()) ? "OK" : "FAULT/STARTING", leds_.ready(), buzzer_.ready(), audio_.ready(),
    network_.status(), time_.synced() ? "VALID" : "UNSYNCED", weather_.status());
  printTimer();
}
void CubeApp::printImu() {
  const ImuData& d = imu_.data();
  Log::info("[IMU] valid=%u addr=0x%02X who=0x%02X g=(%.3f,%.3f,%.3f) dps=(%.2f,%.2f,%.2f) ageMs=%lu errors=%lu",
    imu_.valid(millis()), Config::IMU_ADDRESS, imu_.whoAmI(), d.ax, d.ay, d.az, d.gx, d.gy, d.gz,
    (unsigned long)(millis() - imu_.sampleAt()), (unsigned long)imu_.errors());
}
void CubeApp::printFace() {
  Log::info("[FACE] confirmed=%s candidate=%s motion=%s valid=%u mapped=%s",
    name(orientation_.face()), name(orientation_.candidate()), orientation_.moving() ? "MOVING" : "QUIET",
    imu_.valid(millis()), name(ModeManager::mapFace(orientation_.face())));
}
void CubeApp::printTimer() {
  Log::info("[TIMER] state=%s duration=%lu seconds remaining=%lu ms alarm=%u", name(timer_.state()),
    (unsigned long)timer_.durationSeconds(), (unsigned long)timer_.remainingMs(), alarm_);
}
void CubeApp::printAudio() {
  Log::info("[AUDIO] ready=%u running=%u diagnostic=%s RMS=%.6f peak=%.6f peakBand=%d Hz=%.1f rawPeak=%ld frames=%lu errors=%lu ageMs=%lu",
    audio_.ready(), audio_.running(), audioTest_ == AudioTest::RMS ? "RMS" : audioTest_ == AudioTest::FFT ? "FFT" : "AUTO",
    visualizer_.rms(), visualizer_.peak(), visualizer_.peakBand(), visualizer_.peakHz(), (long)audio_.rawPeak(),
    (unsigned long)audio_.frames(), (unsigned long)audio_.errors(), (unsigned long)(millis() - audio_.lastSampleAt()));
  if (audioTest_ != AudioTest::RMS) {
    const float* b = visualizer_.levels();
    for (unsigned i = 0; i < Config::AUDIO_BANDS; i += 4)
      Log::info("[BANDS] %u..%u %.3f %.3f %.3f %.3f", i, i + 3, b[i], b[i+1], b[i+2], b[i+3]);
  }
}
void CubeApp::readCommands() {
  for (unsigned budget = 0; budget < Config::COMMAND_READ_BUDGET && Serial.available(); ++budget) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (commandOverflow_) Log::info("[CMD] too long; line discarded");
      else if (commandLength_) { command_[commandLength_] = '\0'; command(command_); }
      commandLength_ = 0; commandOverflow_ = false;
      return; // One command per loop, including a malicious command flood.
    }
    if (c == '\b' || c == 127) { if (commandLength_) --commandLength_; continue; }
    if (c < 32 || c > 126 || commandOverflow_) continue;
    if (commandLength_ + 1 >= sizeof(command_)) commandOverflow_ = true;
    else command_[commandLength_++] = c;
  }
}
void CubeApp::command(char* line) {
  char* save = nullptr; char* op = strtok_r(line, " \t", &save);
  if (!op) return;
  char* arg = strtok_r(nullptr, " \t", &save);
  char* value = strtok_r(nullptr, " \t", &save);
  if (strtok_r(nullptr, " \t", &save)) { Log::info("[CMD] too many arguments"); return; }
  const uint32_t now = millis();
  auto is = [](const char* a, const char* b) { return a && strcmp(a, b) == 0; };
  if (is(op, "help") && !arg) {
    Log::info("[HELP] status | pins | imu [on|off] | face | timer [set <seconds>|start|pause|resume|reset|a|b]");
    Log::info("[HELP] press power|wifi|a|b | encoder <signed detents> | audio [rms|fft|off|on] | led [test|off]");
    Log::info("[HELP] buzzer [test|stop] | wifi [connect] | time | weather [refresh|fail] | perf reset"); return;
  }
  if (is(op, "status") && !arg) { printStatus(); return; }
  if (is(op, "pins") && !arg) { printPins(); return; }
  if (is(op, "face") && !arg) { printFace(); return; }
  if (is(op, "imu") && !value) {
    if (!arg) printImu(); else if (is(arg, "on") || is(arg, "off")) imuStream_ = is(arg, "on"); else goto invalid;
    return;
  }
  if (is(op, "timer")) {
    if (!arg) { printTimer(); return; }
    bool success = true;
    if (is(arg, "set")) { long seconds; success = parseNumber(value, Config::TIMER_MIN_SECONDS, Config::TIMER_MAX_SECONDS, seconds) && timer_.setDuration(uint32_t(seconds)); }
    else if (value) goto invalid;
    else if (is(arg, "start")) success = timer_.start(now);
    else if (is(arg, "pause")) success = timer_.pause(now);
    else if (is(arg, "resume")) success = timer_.resume(now);
    else if (is(arg, "reset") || is(arg, "b")) { timer_.reset(); alarm_ = false; buzzer_.stop(); }
    else if (is(arg, "a")) { if (timer_.state() == TimerState::FINISHED) { alarm_ = false; buzzer_.stop(); } timer_.buttonA(now); }
    else goto invalid;
    Log::info("[CMD] timer %s %s (diagnostic bypasses face)", arg, success ? "OK" : "rejected state/range");
    display_.invalidate(); printTimer(); return;
  }
  if (is(op, "press") && arg && !value) {
    if (is(arg, "power")) input_.injectPress(Button::POWER);
    else if (is(arg, "wifi")) input_.injectPress(Button::WIFI);
    else if (is(arg, "a")) input_.injectPress(Button::A);
    else if (is(arg, "b")) input_.injectPress(Button::B);
    else goto invalid;
    return;
  }
  if (is(op, "encoder") && !value) {
    long delta; if (!parseNumber(arg, -Config::ENCODER_MAX_PENDING_DETENTS, Config::ENCODER_MAX_PENDING_DETENTS, delta)) goto invalid;
    encoder_.injectDelta(int(delta)); return;
  }
  if (is(op, "audio") && !value) {
    if (!arg) { printAudio(); return; }
    if (is(arg, "on")) { audioStream_ = true; return; }
    if (is(arg, "off")) {
      audioStream_ = false; audioTest_ = AudioTest::AUTO; audio_.stop(); visualizer_.reset(); leds_.clear();
      if (mode_.current() == AppMode::AUDIO_VISUALIZER) audio_.start(now);
      Log::info("[CMD] audio diagnostic off; automatic mode ownership restored"); return;
    }
    if (!is(arg, "rms") && !is(arg, "fft")) goto invalid;
    if (mode_.current() == AppMode::SLEEP) { Log::info("[CMD] wake cube before audio test"); return; }
    audio_.stop(); visualizer_.reset(); leds_.clear();
    audioTest_ = is(arg, "rms") ? AudioTest::RMS : AudioTest::FFT;
    if (!audio_.start(now)) { audioTest_ = AudioTest::AUTO; Log::info("[CMD] audio unavailable: check pins/init"); }
    audioStream_ = true; return;
  }
  if (is(op, "led") && !value) {
    if (!arg) Log::info("[LED] ready=%u brightness=%u count=%u test=%u", leds_.ready(), Config::LED_BRIGHTNESS, Config::LED_COUNT, ledTest_);
    else if (is(arg, "off")) { ledTest_ = false; leds_.clear(); Log::info("[LED] test off; automatic mode ownership restored"); }
    else if (is(arg, "test") && mode_.current() != AppMode::SLEEP) { ledTest_ = true; ledTestAt_ = now; Log::info("[LED] breathing test for %lu ms", (unsigned long)Config::DEBUG_LED_DURATION_MS); }
    else goto invalid;
    return;
  }
  if (is(op, "buzzer") && !value) {
    if (!arg) Log::info("[BUZZER] ready=%u active=%u alarm=%u", buzzer_.ready(), buzzer_.active(), alarm_);
    else if (is(arg, "stop")) { alarm_ = false; buzzer_.stop(); }
    else if (is(arg, "test") && mode_.current() != AppMode::SLEEP) buzzer_.beep(Config::ALARM_HZ, Config::ALARM_ON_MS);
    else goto invalid;
    return;
  }
  if (is(op, "wifi") && !value) {
    if (!arg) Log::info("[WIFI] %s rssi=%d dBm", network_.status(), network_.rssi());
    else if (is(arg, "connect")) network_.requestConnect(); else goto invalid;
    return;
  }
  if (is(op, "time") && !arg) {
    tm local = {}; char text[64] = "UNSYNCED";
    if (time_.localTime(local)) strftime(text, sizeof(text), "%Y-%m-%d %a %H:%M:%S %Z", &local);
    Log::info("[TIME] %s", text); return;
  }
  if (is(op, "weather") && !value) {
    if (is(arg, "refresh")) weather_.requestRefresh();
    else if (is(arg, "fail")) weather_.failNext();
    else if (arg) goto invalid;
    const WeatherData& d = weather_.data();
    Log::info("[WEATHER] %s valid=%u mock=%u temp=%.1f updatedAt=%lu location=%s", weather_.status(), d.valid,
      d.mock, d.temperatureC, (unsigned long)d.updatedAt, d.location); return;
  }
  if (is(op, "perf") && is(arg, "reset") && !value) { maxLoopUs_ = 0; return; }
invalid:
  Log::info("[CMD] invalid syntax/state; type help");
}
