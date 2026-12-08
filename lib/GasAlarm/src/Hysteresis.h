#pragma once

namespace gasalarm {

// On/off switch with a dead band: turns on at or above onAt, off at or below
// offAt, and keeps its state in between. Used for temperature -> fan.
class HysteresisSwitch {
 public:
  HysteresisSwitch(float onAt, float offAt) : onAt_(onAt), offAt_(offAt) {}

  bool update(float value) {
    if (value >= onAt_) {
      on_ = true;
    } else if (value <= offAt_) {
      on_ = false;
    }
    return on_;
  }

  void reset() { on_ = false; }
  bool isOn() const { return on_; }

 private:
  float onAt_;
  float offAt_;
  bool on_ = false;
};

}  // namespace gasalarm
