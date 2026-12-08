#pragma once

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

#include <memory>

#include "DeviceState.h"

// 16x2 I2C character LCD showing the device state. If no LCD is found at boot,
// every call is a no-op, so the rest of the system keeps running.
class StatusDisplay {
 public:
  StatusDisplay(uint8_t cols, uint8_t rows);

  // Wire must already be started. Probes the candidate addresses and returns
  // the one found, or 0 if there is no LCD.
  uint8_t begin(const uint8_t *addressCandidates, size_t count);

  bool present() const { return lcd_ != nullptr; }

  void showMessage(const char *line1, const char *line2);
  void render(const gasalarm::DeviceState &state);

 private:
  // Writes a full row padded with spaces, so no clear() (and no flicker) is needed.
  void writeRow(uint8_t row, const char *text);

  uint8_t cols_;
  uint8_t rows_;
  std::unique_ptr<LiquidCrystal_I2C> lcd_;
};
