// Blynk needs the template ID/name/token defined before its header, and its
// header defines the global `Blynk` object, so it must be included in this
// file only.
#include "secrets.h"
#define BLYNK_PRINT Serial

#include "CloudLink.h"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// Blynk virtual pins (must match the datastreams in the Blynk template)
#define VPIN_GAS_MV     V0
#define VPIN_TEMP       V1
#define VPIN_HUMIDITY   V2
#define VPIN_GAS_STATUS V3
#define VPIN_FAN_STATE  V4
#define VPIN_FAN_FORCE  V5
#define VPIN_MUTE       V6

namespace {

constexpr const char *kGasDangerEvent = "gas_danger";

// Blynk callbacks are free functions; they reach the instance through this.
CloudLink *g_instance = nullptr;

}  // namespace

CloudLink::CloudLink(const Options &options) : options_(options) {}

void CloudLink::begin() {
  g_instance = this;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);  // config(), not begin(): begin() blocks until connected
}

void CloudLink::loop(uint32_t nowMs) {
  if (Blynk.connected()) {
    Blynk.run();
    sendPendingAlert();
    return;
  }

  if (!wifiConnected()) return;
  if (attempted_ && nowMs - lastAttemptMs_ < options_.retryMs) return;

  attempted_ = true;
  lastAttemptMs_ = nowMs;
  Serial.println("[cloud] connecting to Blynk...");
  if (!Blynk.connect(options_.connectTimeoutMs)) {
    Serial.printf("[cloud] Blynk not reachable, retrying in %lus\n",
                  static_cast<unsigned long>(options_.retryMs / 1000));
  }
}

void CloudLink::publish(const gasalarm::DeviceState &state) {
  lastState_ = state;
  hasState_ = true;
  if (Blynk.connected()) send(state);
}

void CloudLink::raiseGasAlert(int gasMv) {
  alertPending_ = true;
  alertGasMv_ = gasMv;
}

void CloudLink::clearGasAlert() { alertPending_ = false; }

bool CloudLink::wifiConnected() const { return WiFi.status() == WL_CONNECTED; }

bool CloudLink::cloudConnected() const { return Blynk.connected(); }

void CloudLink::send(const gasalarm::DeviceState &s) {
  Blynk.virtualWrite(VPIN_GAS_MV, s.gasMv);
  Blynk.virtualWrite(VPIN_GAS_STATUS, static_cast<int>(s.gasLevel));
  Blynk.virtualWrite(VPIN_FAN_STATE, s.fanOn ? 1 : 0);
  if (s.climateValid) {
    Blynk.virtualWrite(VPIN_TEMP, s.temperatureC);
    Blynk.virtualWrite(VPIN_HUMIDITY, s.humidityPct);
  }
}

void CloudLink::sendPendingAlert() {
  if (!alertPending_) return;
  char msg[64];
  snprintf(msg, sizeof(msg), "Gas DANGER: %d mV. Fan is on.", alertGasMv_);
  Blynk.logEvent(kGasDangerEvent, msg);
  alertPending_ = false;
  Serial.println("[cloud] danger notification sent");
}

void CloudLink::handleConnected() {
  Serial.println("[cloud] Blynk connected");
  Blynk.syncVirtual(VPIN_FAN_FORCE);  // restore the app's fan switch state
  if (hasState_) send(lastState_);
}

void CloudLink::handleFanOverride(bool forcedOn) {
  if (fanOverrideHandler_) fanOverrideHandler_(forcedOn);
}

void CloudLink::handleMute() {
  if (muteHandler_) muteHandler_();
}

// ---- Blynk callbacks ------------------------------------------------------
BLYNK_CONNECTED() {
  if (g_instance) g_instance->handleConnected();
}

BLYNK_WRITE(VPIN_FAN_FORCE) {
  if (g_instance) g_instance->handleFanOverride(param.asInt() != 0);
}

BLYNK_WRITE(VPIN_MUTE) {
  // Push button: act on press only, ignore the release.
  if (g_instance && param.asInt() != 0) g_instance->handleMute();
}
