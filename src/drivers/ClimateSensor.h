#pragma once

#include <Arduino.h>
#include <DHT.h>

// DHT22 temperature/humidity sensor. Keeps the last good reading through
// occasional failed reads, and reports a fault after several in a row.
class ClimateSensor {
 public:
  ClimateSensor(uint8_t pin, uint8_t maxConsecutiveFailures);

  void begin();

  // Reads the sensor. Call no more often than every 2 s. Returns true on success.
  bool sample();

  bool valid() const { return valid_; }  // a usable reading exists
  bool faulted() const { return failures_ >= maxFailures_; }
  float temperatureC() const { return temperatureC_; }
  float humidityPct() const { return humidityPct_; }

 private:
  DHT dht_;
  uint8_t maxFailures_;
  uint8_t failures_ = 0;
  bool valid_ = false;
  float temperatureC_ = NAN;
  float humidityPct_ = NAN;
};
