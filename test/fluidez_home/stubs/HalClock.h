#pragma once

#include <cstdint>

struct HalClockStub {
  bool getDateTime(uint16_t&, uint8_t&, uint8_t&, uint8_t&, uint8_t&) const { return false; }
};
inline HalClockStub halClock;
