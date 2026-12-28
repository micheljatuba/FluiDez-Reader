#pragma once

#include <cstdint>

struct FluiDezSettings {
  enum DATE_FORMAT {
    DATE_FORMAT_DAY_MONTH_YEAR_LONG,
    DATE_FORMAT_DAY_MONTH_YEAR_NUMERIC,
    DATE_FORMAT_DAY_MONTH_NUMERIC,
    DATE_FORMAT_DAY_MONTH_LONG,
  };
  uint8_t dateFormat = DATE_FORMAT_DAY_MONTH_YEAR_LONG;
  uint8_t clockUtcOffsetQ = 48;
};
inline FluiDezSettings SETTINGS;
