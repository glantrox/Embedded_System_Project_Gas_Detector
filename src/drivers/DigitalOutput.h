#pragma once

#include <Arduino.h>

// A GPIO output driving an on/off device (relay, buzzer). Handles active-LOW
// modules and skips redundant writes.
class DigitalOutput {
 public:
  explicit DigitalOutput(uint8_t pin, bool activeLow = false) : pin_(pin), activeLow_(activeLow) {}

  // Call as early as possible in setup() so the device starts OFF.
  void begin() {
    pinMode(pin_, OUTPUT);
    write(false);
  }

  void set(bool on) {
    if (on != on_) write(on);
  }

  bool isOn() const { return on_; }

 private:
  void write(bool on) {
    digitalWrite(pin_, (on != activeLow_) ? HIGH : LOW);
    on_ = on;
  }

  uint8_t pin_;
  bool activeLow_;
  bool on_ = false;
};
