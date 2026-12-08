#pragma once

#include <Arduino.h>

#include <functional>

#include "DeviceState.h"

// Wi-Fi + Blynk connection. This is the only module that knows about Blynk;
// swapping to another cloud (MQTT, HTTP) means replacing this module only.
//
// Never blocks for long: with no Wi-Fi it does nothing, and Blynk connect
// attempts are rate-limited and time-boxed, so the local alarm keeps running.
class CloudLink {
 public:
  struct Options {
    uint32_t retryMs;           // wait between Blynk connect attempts
    uint32_t connectTimeoutMs;  // max time for one attempt
  };

  using FanOverrideHandler = std::function<void(bool forcedOn)>;
  using MuteHandler = std::function<void()>;

  explicit CloudLink(const Options &options);

  void begin();                 // starts Wi-Fi (non-blocking) and configures Blynk
  void loop(uint32_t nowMs);    // call every loop iteration

  void publish(const gasalarm::DeviceState &state);

  // Queues a "gas_danger" notification; it is sent as soon as Blynk is connected.
  void raiseGasAlert(int gasMv);
  void clearGasAlert();          // drops an alert that hasn't been sent yet

  bool wifiConnected() const;
  bool cloudConnected() const;

  void onFanOverride(FanOverrideHandler handler) { fanOverrideHandler_ = std::move(handler); }
  void onMute(MuteHandler handler) { muteHandler_ = std::move(handler); }

  // Internal: called from the Blynk callbacks in CloudLink.cpp.
  void handleConnected();
  void handleFanOverride(bool forcedOn);
  void handleMute();

 private:
  void send(const gasalarm::DeviceState &state);
  void sendPendingAlert();

  Options options_;
  FanOverrideHandler fanOverrideHandler_;
  MuteHandler muteHandler_;

  gasalarm::DeviceState lastState_;
  bool hasState_ = false;

  bool alertPending_ = false;
  int alertGasMv_ = 0;

  bool attempted_ = false;
  uint32_t lastAttemptMs_ = 0;
};
