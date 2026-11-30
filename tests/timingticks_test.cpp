// Tests for timingticks.h: tick counts of stored timings, in picoseconds and
// in whole nanoseconds (the refresh timings).

#include <gtest/gtest.h>

#include "test_helpers.h"
#include "timingticks.h"
#include "xmp3.h"

using namespace test_helpers;

namespace {

TEST(TicksOf, PicosecondTimingsUseJEDECRounding)
{
  // Standard speed bins: tAA in ps at tCKmin rounds to the bin's CL.
  auto spd = emptySPD();
  const struct {
    unsigned short cycleTime;
    unsigned short tAA;
    unsigned short cl;
  } bins[] = {
      {416, 16640, 40},
      {357, 16428, 46},
      {312, 16250, 52}
  };
  for (const auto& bin : bins) {
    spd->setMinCycleTime(bin.cycleTime);
    spd->settAA(bin.tAA);
    EXPECT_EQ(ticksOf(*spd, jedecTAA), bin.cl) << bin.tAA << " ps at " << bin.cycleTime << " ps";
  }
}

TEST(TicksOf, NanosecondTimingsAreConvertedToPicoseconds)
{
  auto spd = emptySPD();
  spd->setMinCycleTime(357);
  spd->settRFC1_slr(295);
  EXPECT_EQ(ticksOf(*spd, jedecTRFC1), utilities::TimeToTicksDDR5(295000, 357));
}

TEST(TicksOf, LongNanosecondTimingsDontOverflow)
{
  // 10 us * 0.997 / 0.357 ns = 27927.2 clocks, rounded up.
  auto spd = emptySPD();
  spd->setMinCycleTime(357);
  spd->settRFC1_slr(10000);
  EXPECT_EQ(ticksOf(*spd, jedecTRFC1), 27928);
}

TEST(TicksOf, ZeroCycleTimeGivesZeroTicks)
{
  auto spd = emptySPD();
  spd->settAA(16428);
  EXPECT_EQ(ticksOf(*spd, jedecTAA), 0);
}

TEST(TicksOf, WorksForXMPProfiles)
{
  ddr5_structs::XMP_ProfileStruct raw{};
  XMP3_Profile                    profile(raw);
  profile.setMinCycleTime(357);
  profile.settAA(16428);
  EXPECT_EQ(ticksOf(profile, {&XMP3_Profile::gettAA, &XMP3_Profile::settAA}), 46);
}

TEST(SetTicksOf, PicosecondTimingsRoundTrip)
{
  auto spd = emptySPD();
  spd->setMinCycleTime(357);
  for (unsigned short ticks = 1; ticks <= 183; ticks++) {
    setTicksOf(*spd, jedecTAA, ticks);
    ASSERT_EQ(ticksOf(*spd, jedecTAA), ticks);
  }
}

TEST(SetTicksOf, NanosecondTimingsReachAtLeastTheTicks)
{
  auto spd = emptySPD();
  spd->setMinCycleTime(357);
  for (unsigned short ticks = 1; ticks <= 2000; ticks++) {
    setTicksOf(*spd, jedecTRFC1, ticks);
    ASSERT_GE(ticksOf(*spd, jedecTRFC1), ticks);
  }
}

TEST(SetTicksOf, NanosecondTimingsStoreWholeNanoseconds)
{
  auto spd = emptySPD();
  spd->setMinCycleTime(357);
  setTicksOf(*spd, jedecTRFC1, 827);
  EXPECT_EQ(spd->gettRFC1_slr(), utilities::TicksToNanosecondsDDR5(827, 357));
}

}  // namespace
