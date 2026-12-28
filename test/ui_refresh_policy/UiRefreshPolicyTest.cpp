#include <gtest/gtest.h>

#include <limits>

#include "UiRefreshPolicy.h"

namespace {

constexpr int NEVER = std::numeric_limits<int>::max();

TEST(UiRefreshPolicy, CleansOnceWhenLeavingABook) {
  UiRefreshPolicy policy;
  EXPECT_FALSE(policy.onScreenChange(/*readerScreen=*/false, 15));
  EXPECT_FALSE(policy.onScreenChange(true, 15));
  EXPECT_FALSE(policy.onScreenChange(true, 15));  // A menu over the open book.
  EXPECT_TRUE(policy.onScreenChange(false, 15));
  EXPECT_FALSE(policy.onScreenChange(false, 15));
}

TEST(UiRefreshPolicy, CleansMenusAtTheReadersFrequency) {
  UiRefreshPolicy policy;
  for (int round = 0; round < 3; ++round) {
    for (int screen = 1; screen < 5; ++screen) {
      EXPECT_FALSE(policy.onScreenChange(false, 5)) << round << "/" << screen;
    }
    EXPECT_TRUE(policy.onScreenChange(false, 5)) << round;
  }
}

TEST(UiRefreshPolicy, NeverStillCleansAfterABook) {
  UiRefreshPolicy policy;
  for (int screen = 0; screen < 100; ++screen) EXPECT_FALSE(policy.onScreenChange(false, NEVER));
  EXPECT_FALSE(policy.onScreenChange(true, NEVER));
  EXPECT_TRUE(policy.onScreenChange(false, NEVER));
}

TEST(UiRefreshPolicy, ABookRestartsTheCount) {
  UiRefreshPolicy policy;
  for (int screen = 1; screen < 5; ++screen) EXPECT_FALSE(policy.onScreenChange(false, 5));
  EXPECT_FALSE(policy.onScreenChange(true, 5));
  EXPECT_TRUE(policy.onScreenChange(false, 5));
  for (int screen = 1; screen < 5; ++screen) EXPECT_FALSE(policy.onScreenChange(false, 5));
}

}  // namespace
