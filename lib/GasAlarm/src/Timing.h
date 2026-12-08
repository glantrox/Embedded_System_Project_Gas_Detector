#pragma once

#include <stdint.h>

namespace gasalarm {

// Fires once every intervalMs. Unsigned subtraction keeps it correct when
// millis() wraps around after ~49 days.
class PeriodicTimer {
 public:
  explicit PeriodicTimer(uint32_t intervalMs) : interval_(intervalMs) {}

  void start(uint32_t nowMs) { last_ = nowMs; }

  bool due(uint32_t nowMs) {
    if (nowMs - last_ < interval_) return false;
    last_ = nowMs;
    return true;
  }

 private:
  uint32_t interval_;
  uint32_t last_ = 0;
};

// One-shot warm-up period. Once finished it stays finished, even across a
// millis() wrap-around.
class Warmup {
 public:
  explicit Warmup(uint32_t durationMs) : duration_(durationMs) {}

  void start(uint32_t nowMs) {
    start_ = nowMs;
    done_ = (duration_ == 0);
  }

  bool update(uint32_t nowMs) {
    if (!done_ && nowMs - start_ >= duration_) done_ = true;
    return done_;
  }

  bool done() const { return done_; }

  uint32_t remainingMs(uint32_t nowMs) const {
    if (done_) return 0;
    const uint32_t elapsed = nowMs - start_;
    return elapsed >= duration_ ? 0 : duration_ - elapsed;
  }

 private:
  uint32_t duration_;
  uint32_t start_ = 0;
  bool done_ = false;
};

}  // namespace gasalarm
