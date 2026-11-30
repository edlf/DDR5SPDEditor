#include <gtest/gtest.h>

#include "utilities.h"

namespace {

// Ticks for a timing stored in whole nanoseconds, as the tRFC getters compute it.
unsigned int ticksForNanoseconds(unsigned int ns, unsigned int minCycleTime) {
  return utilities::TimeToTicksDDR5(ns * 1000, minCycleTime);
}

TEST(TicksToNanosecondsDDR5, MatchesKnownTRFC1Value) {
  // DDR5-5600 (357 ps): 295 ns tRFC1 is 824 ticks.
  EXPECT_EQ(ticksForNanoseconds(295, 357), 824u);
  EXPECT_EQ(utilities::TicksToNanosecondsDDR5(824, 357), 295);
}

TEST(TicksToNanosecondsDDR5, ReturnsSmallestTimeReachingTicks) {
  for (unsigned int minCycleTime : {250u, 312u, 357u, 416u, 500u, 625u}) {
    for (unsigned int ticks = 1; ticks <= 4000; ticks++) {
      const unsigned int ns = utilities::TicksToNanosecondsDDR5(ticks, minCycleTime);
      ASSERT_GE(ticksForNanoseconds(ns, minCycleTime), ticks) << "cycle " << minCycleTime << " ps, " << ticks << " ticks";
      if (ns > 0) {
        ASSERT_LT(ticksForNanoseconds(ns - 1, minCycleTime), ticks) << "cycle " << minCycleTime << " ps, " << ticks << " ticks";
      }
    }
  }
}

TEST(TicksToNanosecondsDDR5, ZeroCycleTimeGivesZero) {
  EXPECT_EQ(utilities::TicksToNanosecondsDDR5(100, 0), 0);
}

TEST(TimeToTicksDDR5, SaturatesInsteadOfWrapping) {
  EXPECT_EQ(utilities::TimeToTicksDDR5(4000000000u, 1), 65535);
}

}  // namespace
