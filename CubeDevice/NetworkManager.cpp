#include "NetworkManager.h"
#include "Config.h"
#include "Credentials.h"
#include "Log.h"
#include <WiFi.h>
namespace cube {
void NetworkManager::init() {
  WiFi.persistent(false); WiFi.setAutoReconnect(false);
  // Driver startup is done once during setup, never in the timed application loop.
  initialized_ = WiFi.mode(WIFI_STA);
  // Manual connection only, no connection loop or automatic retry storm.
  Log::info("[WIFI] init=%s; credentials=%s; press WIFI / wifi connect", initialized_ ? "READY" : "FAILED", WIFI_SSID[0] ? "configured" : "missing");
}
const char* NetworkManager::status() const {
  const char* names[] = {"DISCONNECTED", "DISCONNECTING", "CONNECTING", "CONNECTED", "FAILED", "NO_CREDENTIALS"};
  return names[static_cast<unsigned>(state_)];
}
int NetworkManager::rssi() const { return connected() ? WiFi.RSSI() : 0; }
void NetworkManager::update(uint32_t now) {
  if (requested_) {
    requested_ = false;
    if (!WIFI_SSID[0]) { state_ = State::NO_CREDENTIALS; Log::info("[WIFI] missing Secrets.h credentials"); return; }
    if (!initialized_) { state_ = State::FAILED; Log::info("[WIFI] STA init failed; reboot after correcting fault"); return; }
    // WiFi.begin() and connect-while-connected can wait up to 1s in core 3.3.11.
    // Explicit disconnect + poll avoids both synchronous wait paths.
    WiFi.STA.disconnect(false, 0);
    connectAt_ = now; state_ = State::DISCONNECTING;
    Log::info("[WIFI] reconnect requested (no wait)"); return;
  }
  if ((state_ == State::DISCONNECTING || state_ == State::CONNECTING) &&
      uint32_t(now - connectAt_) >= Config::NETWORK_TIMEOUT_MS) {
    WiFi.STA.disconnect(false, 0); state_ = State::FAILED;
    Log::info("[WIFI] timeout; local services continue"); return;
  }
  if (state_ == State::DISCONNECTING) {
    if (!WiFi.STA.started() || WiFi.STA.connected()) return;
    if (!WiFi.STA.connect(WIFI_SSID, WIFI_PASSWORD)) {
      state_ = State::FAILED; Log::info("[WIFI] connect request FAILED"); return;
    }
    state_ = State::CONNECTING; Log::info("[WIFI] CONNECTING"); return;
  }
  if (state_ == State::CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      state_ = State::CONNECTED; Log::info("[WIFI] CONNECTED ip=%s", WiFi.localIP().toString().c_str());
    }
  } else if (state_ == State::CONNECTED && WiFi.status() != WL_CONNECTED) {
    state_ = State::DISCONNECTED; Log::info("[WIFI] disconnected; press WIFI to reconnect");
  }
}
}
