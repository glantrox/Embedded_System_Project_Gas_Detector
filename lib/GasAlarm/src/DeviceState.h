#pragma once

#include <stdint.h>

#include "GasLevel.h"

namespace gasalarm {

// Snapshot of the whole device, built by the app once per loop and handed to
// the display, the serial log and the cloud. They read it; only the app writes it.
struct DeviceState {
  bool warmingUp = true;
  uint32_t warmupRemainingS = 0;

  int gasMv = 0;
  GasLevel gasLevel = GasLevel::Normal;

  bool climateValid = false;  // a recent good DHT22 reading exists
  bool climateFault = false;  // the DHT22 has failed several reads in a row
  float temperatureC = 0.0f;
  float humidityPct = 0.0f;

  bool fanOn = false;
  bool fanForced = false;
  bool buzzerMuted = false;

  bool wifiConnected = false;
  bool cloudConnected = false;
};

}  // namespace gasalarm
