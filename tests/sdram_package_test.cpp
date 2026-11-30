// Tests for the second SDRAM (bytes 8-11), refresh management (bytes 54-69,
// JESD400-5D Tables 54-60) and the rank mix that decides whether the second
// SDRAM is used (byte 234 bit 6).

#include <gtest/gtest.h>

#include <stdexcept>

#include "ddr5spd.h"
#include "test_helpers.h"

using namespace ddr5_structs;
using namespace test_helpers;

namespace {

RefreshManagementSettings sampleSettings() {
  return {true, 48, 4, RAADecrement::HalfRAAIMT, true, BoundedRefresh::BRC3, true};
}

TEST(SecondSDRAM, AccessorsUseBytes8To11)
{
  auto spd = emptySPD();
  spd->secondSDRAM.setDensity(Density::_24Gb);
  spd->secondSDRAM.setDiesPerPackage(DiesPerPackage::DDP);
  spd->secondSDRAM.setColumnAddresses(11);
  spd->secondSDRAM.setRowAddresses(17);
  spd->secondSDRAM.setDeviceWidth(16);
  spd->secondSDRAM.setBankGroups(4);
  spd->secondSDRAM.setBanksPerBankGroup(2);
  const unsigned char* b = bytesOf(*spd);
  EXPECT_EQ(b[8], 0x25);   // DDP, 24 Gb
  EXPECT_EQ(b[9], 0x21);   // 11 columns, 17 rows
  EXPECT_EQ(b[10], 0x40);  // x16
  EXPECT_EQ(b[11], 0x41);  // 4 bank groups, 2 banks
}

TEST(SecondSDRAM, LeavesFirstSDRAMUnchanged)
{
  auto                             spd = loadSample("Sample DDR5 5600.spd");
  const std::vector<unsigned char> firstBefore(bytesOf(*spd) + 4, bytesOf(*spd) + 8);
  spd->secondSDRAM.setDensity(Density::_64Gb);
  spd->secondSDRAM.setDeviceWidth(4);
  EXPECT_EQ(std::vector<unsigned char>(bytesOf(*spd) + 4, bytesOf(*spd) + 8), firstBefore);
}

TEST(RefreshManagement, EncodesTable54And55Fields)
{
  auto spd = emptySPD();
  spd->firstSDRAM.setRefreshManagement(RefreshManagementLevel::RFM, sampleSettings());
  // RAAMMT 4x (100), RAAIMT 48 (0110), required: 1000 1101
  EXPECT_EQ(bytesOf(*spd)[54], 0x8D);
  // decrement RAAIMT/2 (01), ARFM 00, BRC2 only, BRC3 (01), DRFM: 0100 1011
  EXPECT_EQ(bytesOf(*spd)[55], 0x4B);
}

TEST(RefreshManagement, RoundTripsSettings)
{
  auto spd = emptySPD();
  spd->firstSDRAM.setRefreshManagement(RefreshManagementLevel::ARFM_B, sampleSettings());
  EXPECT_EQ(spd->firstSDRAM.getRefreshManagement(RefreshManagementLevel::ARFM_B), sampleSettings());
}

TEST(RefreshManagement, LevelsAndPackagesUseTheirOwnBytes)
{
  // Table 58: level-major, first then second SDRAM.
  struct Case {
    SDRAMPackage DDR5SPD::*package;
    RefreshManagementLevel level;
    size_t                 firstByte;
  };
  const Case cases[] = {
      {&DDR5SPD::firstSDRAM,  RefreshManagementLevel::RFM,    54},
      {&DDR5SPD::secondSDRAM, RefreshManagementLevel::RFM,    56},
      {&DDR5SPD::firstSDRAM,  RefreshManagementLevel::ARFM_A, 58},
      {&DDR5SPD::secondSDRAM, RefreshManagementLevel::ARFM_A, 60},
      {&DDR5SPD::firstSDRAM,  RefreshManagementLevel::ARFM_B, 62},
      {&DDR5SPD::secondSDRAM, RefreshManagementLevel::ARFM_B, 64},
      {&DDR5SPD::firstSDRAM,  RefreshManagementLevel::ARFM_C, 66},
      {&DDR5SPD::secondSDRAM, RefreshManagementLevel::ARFM_C, 68},
  };
  for (const Case& test : cases) {
    auto spd = emptySPD();
    ((*spd).*test.package).setRefreshManagement(test.level, sampleSettings());
    for (size_t offset = 54; offset <= 69; offset++) {
      const bool written = offset == test.firstByte || offset == test.firstByte + 1;
      EXPECT_EQ(bytesOf(*spd)[offset] != 0, written) << "byte " << offset << ", expected at " << test.firstByte;
    }
  }
}

TEST(RefreshManagement, KeepsHostSelectedARFMLevelBits)
{
  auto spd = emptySPD();
  bytesOf(*spd)[55] = 0x30;  // ARFM level field, not part of the settings
  spd->firstSDRAM.setRefreshManagement(RefreshManagementLevel::RFM, sampleSettings());
  EXPECT_EQ(bytesOf(*spd)[55] & 0x30, 0x30);
}

TEST(RefreshManagement, ReservedCodesRoundTrip)
{
  auto spd = emptySPD();
  bytesOf(*spd)[58] = 0xFE;  // RAAMMT 7 and RAAIMT 15 are reserved codes
  bytesOf(*spd)[59] = 0xC6;  // decrement 3 and BRC 3 are reserved codes
  const RefreshManagementSettings read = spd->firstSDRAM.getRefreshManagement(RefreshManagementLevel::ARFM_A);
  spd->firstSDRAM.setRefreshManagement(RefreshManagementLevel::ARFM_A, read);
  EXPECT_EQ(bytesOf(*spd)[58], 0xFE);
  EXPECT_EQ(bytesOf(*spd)[59], 0xC6);
}

TEST(RefreshManagement, RejectsThresholdWithoutEncoding)
{
  auto                      spd = emptySPD();
  RefreshManagementSettings settings = sampleSettings();
  settings.initialThreshold = 33;
  EXPECT_THROW(spd->firstSDRAM.setRefreshManagement(RefreshManagementLevel::RFM, settings), std::out_of_range);
}

TEST(RankMix, MakingSymmetricalClearsSecondSDRAM)
{
  auto spd = emptySPD();
  spd->setAsymmetrical(true);
  spd->secondSDRAM.setDensity(Density::_32Gb);
  spd->secondSDRAM.setRefreshManagement(RefreshManagementLevel::ARFM_C, sampleSettings());
  spd->setAsymmetrical(false);
  const unsigned char* b = bytesOf(*spd);
  EXPECT_EQ(b[8] | b[9] | b[10] | b[11] | b[56] | b[57] | b[68] | b[69], 0);
}

TEST(RankMix, MakingAsymmetricalCopiesFirstSDRAM)
{
  auto spd = loadSample("Sample DDR5 5600.spd");
  spd->firstSDRAM.setRefreshManagement(RefreshManagementLevel::RFM, sampleSettings());
  spd->setAsymmetrical(true);
  EXPECT_EQ(spd->secondSDRAM.getDensity(), spd->firstSDRAM.getDensity());
  EXPECT_EQ(spd->secondSDRAM.getRefreshManagement(RefreshManagementLevel::RFM), sampleSettings());
}

TEST(RankMix, SettingSameValueChangesNothing)
{
  auto spd = emptySPD();
  spd->setAsymmetrical(true);
  spd->secondSDRAM.setDensity(Density::_48Gb);
  spd->setAsymmetrical(true);
  EXPECT_EQ(spd->secondSDRAM.getDensity(), Density::_48Gb);
}

}  // namespace
