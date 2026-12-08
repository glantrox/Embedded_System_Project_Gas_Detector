#pragma once

#include <Arduino.h>

#include "AlarmPolicy.h"
#include "DeviceState.h"
#include "GasClassifier.h"
#include "Hysteresis.h"
#include "Timing.h"
#include "drivers/ClimateSensor.h"
#include "drivers/DigitalOutput.h"
#include "drivers/GasSensor.h"
#include "net/CloudLink.h"
#include "ui/StatusDisplay.h"

// Owns every module and runs the main cycle:
// read sensors -> decide (GasAlarm logic) -> drive outputs -> show / log / publish.
class GasDetectorApp {
 public:
  GasDetectorApp();

  void begin();
  void loop();

 private:
  void sampleGas(uint32_t nowMs);
  void sampleClimate();
  void applyOutputs(uint32_t nowMs);
  void refreshState(uint32_t nowMs);
  void logStatus() const;

  // Hardware
  GasSensor gasSensor_;
  ClimateSensor climateSensor_;
  DigitalOutput fan_;
  DigitalOutput buzzer_;
  StatusDisplay display_;
  CloudLink cloud_;

  // Decision logic (hardware-free, unit-tested in test/native)
  gasalarm::GasClassifier gasClassifier_;
  gasalarm::HysteresisSwitch temperatureSwitch_;
  gasalarm::MuteLatch mute_;
  gasalarm::Warmup warmup_;
  gasalarm::BuzzerPatterns beeps_;

  // Scheduling
  gasalarm::PeriodicTimer gasTimer_;
  gasalarm::PeriodicTimer climateTimer_;
  gasalarm::PeriodicTimer displayTimer_;
  gasalarm::PeriodicTimer logTimer_;
  gasalarm::PeriodicTimer publishTimer_;

  // Inputs and state
  int gasMv_ = 0;
  bool fanForced_ = false;
  bool climateFaultReported_ = false;
  gasalarm::DeviceState state_;
};
