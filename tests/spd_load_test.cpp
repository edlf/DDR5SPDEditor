// Tests for reading SPD dumps (DDR5SPD::fromBytes) and converting EXPO
// profiles to XMP (xmpProfileFromEXPO).

#include <gtest/gtest.h>

#include <stdexcept>

#include <fstream>
#include <iterator>
#include <string>

#include "ddr5spd.h"
#include "test_helpers.h"
#include "utilities.h"
#include "xmp3.h"

using namespace ddr5_structs;
using namespace test_helpers;

namespace {

TEST(SPDFromBytes, ReadsA1KBDump)
{
  const QByteArray bytes = sampleFile("Sample DDR5 5600.spd");
  SPDLoadError     error = SPDLoadError::InvalidSize;
  auto             spd = DDR5SPD::fromBytes(bytes, error);
  ASSERT_NE(spd, nullptr);
  EXPECT_EQ(error, SPDLoadError::None);
  EXPECT_EQ(spd->getMinCycleTime(), 357);
  EXPECT_TRUE(spd->extraBytes.isEmpty());
  EXPECT_EQ(spd->getBytes(), bytes);
}

TEST(SPDFromBytes, KeepsTheSecondKilobyteOfA2KBDump)
{
  QByteArray bytes = sampleFile("Sample DDR5 5600.spd");
  QByteArray extra(1024, '\0');
  for (int index = 0; index < extra.size(); index++) extra[index] = static_cast<char>(index * 7);
  bytes += extra;

  SPDLoadError error;
  auto         spd = DDR5SPD::fromBytes(bytes, error);
  ASSERT_NE(spd, nullptr);
  EXPECT_EQ(error, SPDLoadError::None);
  EXPECT_EQ(spd->extraBytes, extra);
  EXPECT_EQ(spd->getBytes(), bytes);
}

TEST(SPDFromBytes, RejectsOtherSizes)
{
  const QByteArray spd = sampleFile("Sample DDR5 5600.spd");
  for (qsizetype size : {0, 512, 1023, 1025, 2047, 2049, 4096}) {
    SPDLoadError error = SPDLoadError::None;
    QByteArray   bytes = spd.left(size);
    bytes.resize(size);
    EXPECT_EQ(DDR5SPD::fromBytes(bytes, error), nullptr) << size;
    EXPECT_EQ(error, SPDLoadError::InvalidSize) << size;
  }
}

TEST(SPDFromBytes, RejectsNonDDR5)
{
  QByteArray bytes = sampleFile("Sample DDR5 5600.spd");
  bytes[2] = 0x0C;  // DDR4 SDRAM
  SPDLoadError error = SPDLoadError::None;
  EXPECT_EQ(DDR5SPD::fromBytes(bytes, error), nullptr);
  EXPECT_EQ(error, SPDLoadError::NotDDR5);
}

TEST(SPDFromBytes, DetectsXMPAndEXPOBlocks)
{
  SPDLoadError error;
  auto         spd = DDR5SPD::fromBytes(sampleFile("Sample DDR5 5600 - EXPO XMP Hybrid.spd"), error);
  ASSERT_NE(spd, nullptr);
  EXPECT_TRUE(spd->isXMPPresent());
  EXPECT_TRUE(spd->isEXPOPresent());
}

TEST(XMPProfileFromEXPO, CopiesVoltagesAndTimings)
{
  EXPO_ProfileStruct expo{};
  expo.vdd = 0x2A;
  expo.vddq = 0x2A;
  expo.vpp = 0x3C;
  expo.minCycleTime = 357;
  expo.tAA = 16428;  // 46 ticks at 357 ps
  expo.tRCD = 16428;
  expo.tRP = 16428;
  expo.tRAS = 32000;
  expo.tRC = 48428;
  expo.tWR = 30000;
  expo.tRFC1 = 295;
  expo.tRFC2 = 160;
  expo.tRFC = 130;
  expo.tRRD_L = 5000;
  expo.tCCD_L = 5000;
  expo.tCCD_L_WR = 20000;
  expo.tCCD_L_WR2 = 10000;
  expo.tFAW = 11428;
  expo.tCCD_L_WTR = 10000;
  expo.tCCD_S_WTR = 2500;
  expo.tRTP = 7500;

  const XMP_ProfileStruct xmp = xmpProfileFromEXPO(expo);
  EXPECT_EQ(xmp.vdd, 0x2A);
  EXPECT_EQ(xmp.vddq, 0x2A);
  EXPECT_EQ(xmp.vpp, 0x3C);
  EXPECT_EQ(xmp.vmemctrl, utilities::ConvertVoltageToByteDDR5(110));
  EXPECT_EQ(xmp.minCycleTime, 357);
  EXPECT_EQ(xmp.tAA, 16428);
  EXPECT_EQ(xmp.tRC, 48428);
  EXPECT_EQ(xmp.tRFC1, 295);
  EXPECT_EQ(xmp.tFAW, 11428);
  EXPECT_EQ(xmp.tRTP, 7500);
  EXPECT_EQ(xmp.tRRD_L_lowerLimit, 8);
  EXPECT_EQ(xmp.tCCD_L_WR_lowerLimit, 32);
  EXPECT_EQ(xmp.tFAW_lowerLimit, 32);
}

TEST(XMPProfileFromEXPO, MarksTheRoundedCLSupported)
{
  EXPO_ProfileStruct expo{};
  expo.minCycleTime = 357;
  expo.tAA = 16428;  // 46 ticks: already even
  XMP_ProfileStruct xmp = xmpProfileFromEXPO(expo);
  for (int cl = 20; cl <= 98; cl += 2) {
    EXPECT_EQ(utilities::IsCLSupportedDDR5(xmp.clSupported, cl), cl == 46) << "CL" << cl;
  }

  expo.tAA = 16000;  // 45 ticks, rounds up to CL46
  xmp = xmpProfileFromEXPO(expo);
  EXPECT_TRUE(utilities::IsCLSupportedDDR5(xmp.clSupported, 46));
  EXPECT_FALSE(utilities::IsCLSupportedDDR5(xmp.clSupported, 44));
}

TEST(XMPProfileFromEXPO, LeavesOtherBytesZero)
{
  // The result starts zeroed, so bytes EXPO has no value for aren't garbage.
  EXPO_ProfileStruct expo{};
  expo.minCycleTime = 357;
  expo.tAA = 16428;
  const XMP_ProfileStruct xmp = xmpProfileFromEXPO(expo);
  EXPECT_EQ(xmp.unknown_03, 0);
  EXPECT_EQ(xmp.checksum, 0);
}

TEST(XMPProfileFromEXPO, UsesTwoNCommandRate)
{
  EXPO_ProfileStruct expo{};
  expo.minCycleTime = 357;
  expo.tAA = 16428;
  XMP_ProfileStruct xmp = xmpProfileFromEXPO(expo);
  EXPECT_EQ(XMP3_Profile(xmp).getCommandRate(), CommandRate::_2n);
}

TEST(XMPProfileFromEXPO, RejectsAnEmptyProfile)
{ EXPECT_THROW(xmpProfileFromEXPO(EXPO_ProfileStruct{}), std::invalid_argument); }

TEST(XMPProfileFromEXPO, RejectsACLAbove98)
{
  EXPO_ProfileStruct expo{};
  expo.minCycleTime = 250;
  expo.tAA = 30000;  // 120 clocks
  EXPECT_THROW(xmpProfileFromEXPO(expo), std::invalid_argument);
}

}  // namespace
