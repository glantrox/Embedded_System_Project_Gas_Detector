#include "GasClassifier.h"

namespace gasalarm {

GasLevel GasClassifier::update(int millivolts) {
  const GasThresholds &t = thresholds_;

  if (millivolts >= t.dangerMv) {
    level_ = GasLevel::Danger;
  } else if (level_ == GasLevel::Danger && millivolts >= t.dangerMv - t.hysteresisMv) {
    // still inside the danger hysteresis band: stay in Danger
  } else if (millivolts >= t.warnMv) {
    level_ = GasLevel::Warn;
  } else if (level_ != GasLevel::Normal && millivolts >= t.warnMv - t.hysteresisMv) {
    level_ = GasLevel::Warn;
  } else {
    level_ = GasLevel::Normal;
  }
  return level_;
}

}  // namespace gasalarm
