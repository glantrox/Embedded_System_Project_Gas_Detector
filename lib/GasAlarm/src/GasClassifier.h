#pragma once

#include "GasLevel.h"

namespace gasalarm {

struct GasThresholds {
  int warnMv;
  int dangerMv;
  int hysteresisMv;  // a level clears only once the reading drops this far below it
};

// Turns the MQ-2 output voltage into a gas level. Hysteresis keeps the level
// from flickering when the reading sits right at a threshold.
class GasClassifier {
 public:
  explicit GasClassifier(const GasThresholds &thresholds) : thresholds_(thresholds) {}

  GasLevel update(int millivolts);
  GasLevel level() const { return level_; }
  void reset() { level_ = GasLevel::Normal; }

 private:
  GasThresholds thresholds_;
  GasLevel level_ = GasLevel::Normal;
};

}  // namespace gasalarm
