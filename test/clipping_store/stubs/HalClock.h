#pragma once
#include <ctime>

class HalClock {
 public:
  bool localTime(struct tm& out) const {
    out = {};
    return false;
  }
};

inline HalClock halClock;
