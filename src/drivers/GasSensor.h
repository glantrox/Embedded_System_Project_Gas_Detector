#pragma once

#include <Arduino.h>

// MQ-2 analog output read through a resistor divider on an ADC1 pin.
class GasSensor {
 public:
  GasSensor(uint8_t pin, float dividerRatio, uint8_t samples);

  void begin();

  // Averaged sensor output voltage in mV, with the divider undone (0-5000).
  int readMilliVolts();

 private:
  uint8_t pin_;
  float dividerRatio_;
  uint8_t samples_;
};
