#include "ClimateSensor.h"

ClimateSensor::ClimateSensor(uint8_t pin, uint8_t maxConsecutiveFailures)
    : dht_(pin, DHT22), maxFailures_(maxConsecutiveFailures > 0 ? maxConsecutiveFailures : 1) {}

void ClimateSensor::begin() { dht_.begin(); }

bool ClimateSensor::sample() {
  const float t = dht_.readTemperature();
  const float h = dht_.readHumidity();

  if (isnan(t) || isnan(h)) {
    if (failures_ < UINT8_MAX) failures_++;
    if (faulted()) valid_ = false;
    return false;
  }

  temperatureC_ = t;
  humidityPct_ = h;
  failures_ = 0;
  valid_ = true;
  return true;
}
