#include "StatusDisplay.h"

#include <Wire.h>

#include <math.h>
#include <stdio.h>

namespace {

constexpr uint8_t kMaxCols = 40;  // largest HD44780 line

bool i2cDevicePresent(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

}  // namespace

StatusDisplay::StatusDisplay(uint8_t cols, uint8_t rows)
    : cols_(cols > kMaxCols ? kMaxCols : cols), rows_(rows) {}

uint8_t StatusDisplay::begin(const uint8_t *addressCandidates, size_t count) {
  for (size_t i = 0; i < count; i++) {
    const uint8_t address = addressCandidates[i];
    if (!i2cDevicePresent(address)) continue;

    lcd_.reset(new LiquidCrystal_I2C(address, cols_, rows_));
    lcd_->init();
    lcd_->backlight();
    return address;
  }
  return 0;
}

void StatusDisplay::showMessage(const char *line1, const char *line2) {
  writeRow(0, line1);
  if (rows_ > 1) writeRow(1, line2);
}

void StatusDisplay::render(const gasalarm::DeviceState &s) {
  if (!lcd_) return;
  char line[48];

  // Row 1: "Gas 1.23V DANGER" or the warm-up countdown
  if (s.warmingUp) {
    snprintf(line, sizeof(line), "Warming up %3lus", static_cast<unsigned long>(s.warmupRemainingS));
  } else {
    snprintf(line, sizeof(line), "Gas %4.2fV %s", s.gasMv / 1000.0f, gasalarm::toString(s.gasLevel));
  }
  writeRow(0, line);

  if (rows_ < 2) return;

  // Row 2: "28.5C 65% F:ON *"  (* = connected to the cloud)
  char climate[16];
  if (s.climateValid) {
    const int humidity = constrain(static_cast<int>(lroundf(s.humidityPct)), 0, 99);
    snprintf(climate, sizeof(climate), "%4.1fC %2d%%", s.temperatureC, humidity);
  } else if (s.climateFault) {
    snprintf(climate, sizeof(climate), "DHT ERR");
  } else {
    snprintf(climate, sizeof(climate), "--.-C --%%");
  }
  snprintf(line, sizeof(line), "%-10sF:%-3s%c", climate, s.fanOn ? "ON" : "OFF",
           s.cloudConnected ? '*' : ' ');
  writeRow(1, line);
}

void StatusDisplay::writeRow(uint8_t row, const char *text) {
  if (!lcd_ || row >= rows_) return;
  char buf[kMaxCols + 1];
  snprintf(buf, static_cast<size_t>(cols_) + 1, "%-*s", static_cast<int>(cols_), text);
  lcd_->setCursor(0, row);
  lcd_->print(buf);
}
