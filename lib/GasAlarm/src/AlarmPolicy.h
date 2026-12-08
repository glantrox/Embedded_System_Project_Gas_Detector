#pragma once

#include <stdint.h>

#include "GasLevel.h"

namespace gasalarm {

struct BeepPattern {
  uint32_t periodMs;
  uint32_t onMs;
};

struct BuzzerPatterns {
  BeepPattern warn;
  BeepPattern danger;
};

// Fan runs on any gas alarm, on high temperature, or when forced from the app.
bool fanShouldRun(GasLevel gas, bool temperatureHigh, bool forced);

// Whether the buzzer should be sounding at this instant (non-blocking pattern).
bool buzzerShouldSound(GasLevel gas, bool muted, uint32_t nowMs, const BuzzerPatterns &patterns);

// Silences the current alarm only. Mute requests while gas is normal are
// ignored, and the latch re-arms as soon as gas returns to normal.
class MuteLatch {
 public:
  // Returns true if the request muted the buzzer.
  bool request(GasLevel current);
  void update(GasLevel current);
  bool muted() const { return muted_; }

 private:
  bool muted_ = false;
};

}  // namespace gasalarm
