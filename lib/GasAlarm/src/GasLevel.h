#pragma once

#include <stdint.h>

namespace gasalarm {

enum class GasLevel : uint8_t { Normal = 0, Warn = 1, Danger = 2 };

inline const char *toString(GasLevel level) {
  switch (level) {
    case GasLevel::Warn:   return "WARN";
    case GasLevel::Danger: return "DANGER";
    case GasLevel::Normal: break;
  }
  return "NORMAL";
}

}  // namespace gasalarm
