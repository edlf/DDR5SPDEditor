// XMP profile 3 and user profile 1 share their bytes with the EXPO block.
// Who owns them must follow the SPD as it is edited, not as it was loaded.

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "test_helpers.h"

using namespace ddr5_structs;
using namespace test_helpers;

namespace {

TEST(SharedProfileBytes, EXPOAddedAfterLoadingIsProtectedFromXMPChecksums)
{
  auto spd = emptySPD();
  spd->xmpBundle.resetXMPtoSample();
  spd->xmpBundle.setXMP3Enabled(true);
  spd->expoBundle.resetAndCreateSample();
  spd->expoBundle.profile2.settRAS(32000);

  spd->fixAllCRCs();

  EXPECT_EQ(spd->expoBundle.profile2.gettRAS(), 32000);
}

TEST(SharedProfileBytes, EXPOAddedAfterLoadingDisablesXMPProfile3)
{
  auto spd = emptySPD();
  spd->xmpBundle.resetXMPtoSample();
  spd->xmpBundle.setXMP3Enabled(true);

  spd->expoBundle.resetAndCreateSample();

  EXPECT_FALSE(spd->xmpBundle.isXMP3Enabled());
}

TEST(SharedProfileBytes, CreatingAnXMPSampleKeepsAnExistingEXPOBlock)
{
  auto spd = emptySPD();
  spd->expoBundle.resetAndCreateSample();

  spd->xmpBundle.resetXMPtoSample();

  EXPECT_TRUE(spd->isEXPOPresent());
}

TEST(SharedProfileBytes, WipingEXPOGivesProfile3BackToXMP)
{
  auto spd = loadSample("Sample DDR5 5600 - EXPO XMP Hybrid.spd");
  spd->expoBundle.wipe();

  spd->xmpBundle.setXMP3Enabled(true);

  EXPECT_TRUE(spd->xmpBundle.isXMP3Enabled());
}

TEST(SharedProfileBytes, EXPOOfAnotherRevisionStillOwnsTheSharedBytes)
{
  auto spd = loadSample("Sample DDR5 5600 - EXPO XMP Hybrid.spd");
  spd->spdStruct.xmpExpoBlock.hybrid.expo_struct.header.revision = 0x11;

  EXPECT_TRUE(spd->isEXPOPresent());
  EXPECT_EQ(spd->xmpBundle.getXMP3ProfileName(), "EXPO");
}

TEST(XMPProfileNames, FullLengthNameStopsAtItsField)
{
  auto              spd = emptySPD();
  const std::string sixteenCharacters = "ABCDEFGHIJKLMNOP";
  spd->xmpBundle.setXMP1ProfileName(sixteenCharacters);
  spd->xmpBundle.setXMP2ProfileName("second");

  EXPECT_EQ(spd->xmpBundle.getXMP1ProfileName(), sixteenCharacters);
}

TEST(EXPOCopyFromXMP, KeepsVoltages)
{
  XMP_ProfileStruct xmpBytes{};
  XMP3_Profile      xmp(xmpBytes);
  xmp.setVDD(110);
  xmp.setVDDQ(115);
  xmp.setVPP(180);
  EXPO_ProfileStruct expoBytes{};
  EXPO_Profile       expo(expoBytes);

  expo.copyFromXMP(xmp.getCopy());

  EXPECT_EQ(expo.getVDD(), 110);
  EXPECT_EQ(expo.getVDDQ(), 115);
  EXPECT_EQ(expo.getVPP(), 180);
}

TEST(CreateEXPOBlock, ReleasesXMPProfile3)
{
  auto spd = emptySPD();
  spd->xmpBundle.resetXMPtoSample();
  spd->xmpBundle.setXMP3Enabled(true);
  spd->xmpBundle.setXMP3ProfileName("Profile 3");

  spd->createEXPOBlock();
  spd->expoBundle.wipe();

  EXPECT_FALSE(spd->xmpBundle.isXMP3Enabled());
  EXPECT_EQ(spd->xmpBundle.getXMP3ProfileName(), "");
}

TEST(LowerLimits, ValuesAboveOneByteAreRejected)
{
  auto spd = emptySPD();
  EXPECT_THROW(spd->settRRD_L_lowerLimit(300), std::out_of_range);
  EXPECT_THROW(spd->xmpBundle.profile1.settRRD_L_lowerLimit(300), std::out_of_range);
}

TEST(ManufacturingDate, YearClampsTo2099)
{
  auto spd = emptySPD();
  spd->setManufacturingYear(150);
  EXPECT_EQ(spd->getManufacturingYear(), 99);
}

}  // namespace
