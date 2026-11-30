// The EXPO header bytes 5 ("profile DIMM configuration") and 6 ("optional
// block support"), checked against the two real headers in the samples:
// "DDR5 XMP+EXPO.spd" has 33 11, the hybrid sample 03 00.

#include <gtest/gtest.h>

#include "test_helpers.h"

using namespace test_helpers;

namespace {

constexpr const char* bothOptional = "DDR5 XMP+EXPO.spd";
constexpr const char* noOptional = "Sample DDR5 5600 - EXPO XMP Hybrid.spd";

const ddr5_structs::EXPO_HeaderStruct& expoHeader(const DDR5SPD& spd) {
  return spd.spdStruct.xmpExpoBlock.hybrid.expo_struct.header;
}

TEST(EXPOHeader, ReadsOptionalTimingsPerProfile)
{
  auto spd = loadSample(bothOptional);
  EXPECT_TRUE(spd->expoBundle.hasEXPO1OptionalTimings());
  EXPECT_TRUE(spd->expoBundle.hasEXPO2OptionalTimings());
}

TEST(EXPOHeader, ReadsMissingOptionalTimings)
{
  auto spd = loadSample(noOptional);
  EXPECT_TRUE(spd->expoBundle.isEXPO1Enabled());
  EXPECT_FALSE(spd->expoBundle.hasEXPO1OptionalTimings());
}

TEST(EXPOHeader, ReenablingAProfileKeepsItsOptionalBlockSetting)
{
  auto spd = loadSample(noOptional);
  spd->expoBundle.setEXPO1Enabled(false);
  spd->expoBundle.setEXPO1Enabled(true);
  EXPECT_EQ(expoHeader(*spd).optionalBlockSupport, 0x00);
  EXPECT_EQ(expoHeader(*spd).dimmConfiguration, 0x03);
}

TEST(EXPOHeader, OptionalTimingsTouchOnlyTheirProfilesBit)
{
  auto spd = loadSample(bothOptional);
  spd->expoBundle.setEXPO2OptionalTimings(false);
  EXPECT_EQ(expoHeader(*spd).optionalBlockSupport, 0x01);
  EXPECT_EQ(expoHeader(*spd).dimmConfiguration, 0x33);
}

TEST(EXPOHeader, SampleBlockEnablesProfile1WithOptionalTimings)
{
  auto spd = emptySPD();
  spd->expoBundle.resetAndCreateSample();
  EXPECT_EQ(expoHeader(*spd).dimmConfiguration, 0x03);
  EXPECT_EQ(expoHeader(*spd).optionalBlockSupport, 0x01);
}

}  // namespace
