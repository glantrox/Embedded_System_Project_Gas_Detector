#include "AlarmPolicy.h"

namespace gasalarm {

namespace {

bool patternOn(const BeepPattern &p, uint32_t nowMs) {
  return p.periodMs > 0 && (nowMs % p.periodMs) < p.onMs;
}

}  // namespace

bool fanShouldRun(GasLevel gas, bool temperatureHigh, bool forced) {
  return gas != GasLevel::Normal || temperatureHigh || forced;
}

bool buzzerShouldSound(GasLevel gas, bool muted, uint32_t nowMs, const BuzzerPatterns &patterns) {
  if (muted) return false;
  switch (gas) {
    case GasLevel::Danger: return patternOn(patterns.danger, nowMs);
    case GasLevel::Warn:   return patternOn(patterns.warn, nowMs);
    case GasLevel::Normal: break;
  }
  return false;
}

bool MuteLatch::request(GasLevel current) {
  if (current != GasLevel::Normal) muted_ = true;
  return muted_;
}

void MuteLatch::update(GasLevel current) {
  if (current == GasLevel::Normal) muted_ = false;
}

}  // namespace gasalarm
