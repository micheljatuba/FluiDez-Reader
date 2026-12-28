#include <gtest/gtest.h>

#include <array>

#include "ReadingStatsUtils.h"

namespace {

using Bits = std::array<uint8_t, READING_HISTORY_BYTES>;

uint32_t dayOf(const uint16_t year, const uint8_t month, const uint8_t day) {
  return readingStatsDayIndex(ReadingStatsDate{year, month, day});
}

}  // namespace

TEST(ReadingHistoryHasDay, EmptyHistoryHasNoDays) {
  const Bits bits{};
  EXPECT_FALSE(readingHistoryHasDay(0, bits, 0));
  EXPECT_FALSE(readingHistoryHasDay(0, bits, dayOf(2026, 12, 28)));
}

TEST(ReadingHistoryHasDay, FindsMarkedDaysAcrossAYearChange) {
  Bits bits{};
  uint32_t anchor = 0;
  markReadingHistoryDay(anchor, bits, dayOf(2026, 12, 30));
  markReadingHistoryDay(anchor, bits, dayOf(2027, 1, 2));
  // An older day recorded after the newest one.
  markReadingHistoryDay(anchor, bits, dayOf(2026, 12, 28));

  EXPECT_EQ(anchor, dayOf(2027, 1, 2));
  EXPECT_TRUE(readingHistoryHasDay(anchor, bits, dayOf(2026, 12, 28)));
  EXPECT_FALSE(readingHistoryHasDay(anchor, bits, dayOf(2026, 12, 29)));
  EXPECT_TRUE(readingHistoryHasDay(anchor, bits, dayOf(2026, 12, 30)));
  EXPECT_FALSE(readingHistoryHasDay(anchor, bits, dayOf(2026, 12, 31)));
  EXPECT_FALSE(readingHistoryHasDay(anchor, bits, dayOf(2027, 1, 1)));
  EXPECT_TRUE(readingHistoryHasDay(anchor, bits, dayOf(2027, 1, 2)));
}

TEST(ReadingHistoryHasDay, DaysAfterTheNewestOneAreNotRead) {
  Bits bits{};
  uint32_t anchor = 0;
  markReadingHistoryDay(anchor, bits, dayOf(2026, 12, 28));
  EXPECT_FALSE(readingHistoryHasDay(anchor, bits, dayOf(2026, 12, 29)));
}

TEST(ReadingHistoryHasDay, DaysOlderThanTheHistoryAreNotRead) {
  Bits bits;
  bits.fill(0xFF);
  const uint32_t anchor = dayOf(2026, 12, 28);
  EXPECT_TRUE(readingHistoryHasDay(anchor, bits, anchor - (READING_HISTORY_DAYS - 1)));
  EXPECT_FALSE(readingHistoryHasDay(anchor, bits, anchor - READING_HISTORY_DAYS));
  EXPECT_FALSE(readingHistoryHasDay(anchor, bits, anchor - 5000));
}
