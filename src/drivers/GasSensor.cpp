#include "GasSensor.h"

GasSensor::GasSensor(uint8_t pin, float dividerRatio, uint8_t samples)
    : pin_(pin), dividerRatio_(dividerRatio), samples_(samples > 0 ? samples : 1) {}

void GasSensor::begin() {
  analogSetPinAttenuation(pin_, ADC_11db);  // full ~0-3.1 V input range
}

int GasSensor::readMilliVolts() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < samples_; i++) {
    sum += analogReadMilliVolts(pin_);
  }
  return static_cast<int>((sum / samples_) * dividerRatio_);
}
