// Tests for the JEDEC speed bin tables (JESD400-5D section 9) and loading a
// bin into an SPD.

#include <gtest/gtest.h>

#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "ddr5spd.h"
#include "test_helpers.h"
#include "speedbins.h"
#include "utilities.h"

using namespace ddr5_structs;
using namespace ddr5_speedbins;
using namespace test_helpers;

namespace {

const SpeedBin& findBin(const std::string& name, SpeedBinPackage package) {
  for (const SpeedBin& bin : speedBins()) {
    if (bin.name == name && bin.package == package) return bin;
  }
  throw std::runtime_error("no bin " + name);
}

unsigned short evenCL(const SpeedBin& bin) {
  unsigned short cl = utilities::TimeToTicksDDR5(bin.tAA, bin.tCKmin);
  return cl + cl % 2;
}

// ---------------------------------------------------------------------------
// The tables
// ---------------------------------------------------------------------------

TEST(SpeedBinTables, EveryGradeHasAllBinsInBothPackages)
{
  const std::vector<unsigned short> grades = {3200, 3600, 4000, 4400, 4800, 5200, 5600, 6000, 6400, 6800, 7200, 7600, 8000, 8400, 8800, 9200};
  ASSERT_EQ(speedBins().size(), grades.size() * 4 * 2);
  size_t i = 0;
  for (unsigned short grade : grades) {
    for (SpeedBinPackage package : {SpeedBinPackage::Monolithic, SpeedBinPackage::ThreeDS}) {
      for (const char* suffix : {"AN", "B", "BN", "C"}) {
        const SpeedBin& bin = speedBins()[i++];
        EXPECT_EQ(bin.grade, grade);
        EXPECT_EQ(bin.package, package);
        EXPECT_EQ(std::string(bin.name), std::to_string(grade) + suffix);
      }
    }
    EXPECT_NE(findLowerLimitTimings(grade, SpeedBinPackage::Monolithic), nullptr) << grade;
    EXPECT_NE(findLowerLimitTimings(grade, SpeedBinPackage::ThreeDS), nullptr) << grade;
  }
}

TEST(SpeedBinTables, CycleTimesMatchTable72)
{
  const std::map<unsigned short, unsigned short> tCKmin = {
      {3200, 625},
      {3600, 555},
      {4000, 500},
      {4400, 454},
      {4800, 416},
      {5200, 384},
      {5600, 357},
      {6000, 333},
      {6400, 312},
      {6800, 294},
      {7200, 277},
      {7600, 263},
      {8000, 250},
      {8400, 238},
      {8800, 227},
      {9200, 217}
  };
  for (const SpeedBin& bin : speedBins()) {
    EXPECT_EQ(bin.tCKmin, tCKmin.at(bin.grade)) << bin.name;
    EXPECT_EQ(bin.tCKmax, 1010) << bin.name;
  }
}

TEST(SpeedBinTables, EachBinSupportsItsOwnCL)
{
  for (const SpeedBin& bin : speedBins()) {
    CAS cas{bin.casLatencies[0], bin.casLatencies[1], bin.casLatencies[2], bin.casLatencies[3], bin.casLatencies[4]};
    EXPECT_TRUE(utilities::IsCLSupportedDDR5(cas, evenCL(bin))) << bin.name << (bin.package == SpeedBinPackage::ThreeDS ? " 3DS" : "") << " CL" << evenCL(bin);
  }
}

TEST(SpeedBinTables, TimingsAreOrdered)
{
  for (const SpeedBin& bin : speedBins()) {
    EXPECT_LE(bin.tRCD, bin.tRC) << bin.name;
    EXPECT_LE(bin.tRAS, bin.tRC) << bin.name;
    EXPECT_EQ(bin.tRAS, 32000) << bin.name;
    EXPECT_EQ(bin.tWR, 30000) << bin.name;
  }
}

TEST(SpeedBinTables, KnownValues)
{
  // Table 75 / Table 80: DDR5-5600BN monolithic.
  const SpeedBin& bn = findBin("5600BN", SpeedBinPackage::Monolithic);
  EXPECT_EQ(bn.tAA, 16428);
  EXPECT_EQ(bn.tRC, 48428);
  EXPECT_EQ(evenCL(bn), 46);
  EXPECT_EQ(bn.casLatencies, (std::array<unsigned char, 5>{0x72, 0xAD, 0x00, 0x00, 0x00}));

  // Table 82: 3DS bins have a longer tAA than tRCD.
  const SpeedBin& tds = findBin("3200B", SpeedBinPackage::ThreeDS);
  EXPECT_EQ(tds.tAA, 18750);
  EXPECT_EQ(tds.tRCD, 16250);

  // Table 78: tFAW at DDR5-5600 by page size; Table 81: 16 Gb tRFC.
  const LowerLimitTimings* lower = findLowerLimitTimings(5600, SpeedBinPackage::Monolithic);
  ASSERT_NE(lower, nullptr);
  EXPECT_EQ(lower->tFAW_1K.ps, 11428);
  EXPECT_EQ(lower->tFAW_1K.nCK, 32);
  EXPECT_EQ(lower->tFAW_2K.ps, 14285);
  EXPECT_EQ(lower->tFAW_2K.nCK, 40);
  const RefreshTimings* refresh = findRefreshTimings(16, SpeedBinPackage::Monolithic);
  ASSERT_NE(refresh, nullptr);
  EXPECT_EQ(refresh->tRFC1_slr, 295);
  EXPECT_EQ(refresh->tRFC2_slr, 160);
  EXPECT_EQ(refresh->tRFCsb_slr, 130);
  EXPECT_EQ(refresh->tRFC1_dlr, 0);
  EXPECT_EQ(findRefreshTimings(64, SpeedBinPackage::Monolithic), nullptr);
}

// ---------------------------------------------------------------------------
// Loading a bin
// ---------------------------------------------------------------------------

// An empty SPD for a die of the given density and width.
std::unique_ptr<DDR5SPD> blankSPD(Density density, unsigned short width) {
  auto spd = std::make_unique<DDR5SPD>(SPD_Struct{});
  spd->spdStruct.memoryType = 0x12;
  spd->firstSDRAM.setDensity(density);
  spd->firstSDRAM.setDeviceWidth(width);
  return spd;
}

TEST(ApplySpeedBin, ReproducesTheJEDECSectionOfTheSample)
{
  // "Sample DDR5 5600.spd" is a JEDEC DDR5-5600BN, x8, 16 Gb monolithic module.
  // Its tCCD_M bytes (94-102) predate JESD400-5B and are 0, so they're skipped.
  const auto sample = sampleBytes("Sample DDR5 5600.spd");
  ASSERT_EQ(sample.size(), eepromBaseSize);
  auto                 spd = blankSPD(Density::_16Gb, 8);
  const SpeedBinResult result = applySpeedBin(*spd, findBin("5600BN", SpeedBinPackage::Monolithic));
  EXPECT_TRUE(result.refreshTimingsSet);
  EXPECT_FALSE(result.twoKPage);

  const auto* bytes = reinterpret_cast<const unsigned char*>(&spd->spdStruct);
  for (size_t offset : {19, 20, 21, 22, 23, 24, 25, 26, 27, 28}) {
    EXPECT_EQ(bytes[offset], sample[offset]) << "byte " << offset;
  }
  for (size_t offset = 30; offset <= 47; offset++) {
    EXPECT_EQ(bytes[offset], sample[offset]) << "byte " << offset;
  }
  for (size_t offset = 70; offset <= 93; offset++) {
    EXPECT_EQ(bytes[offset], sample[offset]) << "byte " << offset;
  }
}

TEST(ApplySpeedBin, X16DevicesUseTwoKPageTimings)
{
  auto                 spd = blankSPD(Density::_16Gb, 16);
  const SpeedBinResult result = applySpeedBin(*spd, findBin("5600BN", SpeedBinPackage::Monolithic));
  EXPECT_TRUE(result.twoKPage);
  EXPECT_EQ(spd->gettFAW(), 14285);
  EXPECT_EQ(spd->gettFAW_lowerLimit(), 40);
}

TEST(ApplySpeedBin, ThreeDSSetsDifferentLogicalRankRefresh)
{
  auto spd = blankSPD(Density::_16Gb, 4);
  applySpeedBin(*spd, findBin("4800B", SpeedBinPackage::ThreeDS));
  const RefreshTimings* refresh = findRefreshTimings(16, SpeedBinPackage::ThreeDS);
  ASSERT_NE(refresh, nullptr);
  EXPECT_EQ(spd->gettRFC1_dlr(), refresh->tRFC1_dlr);
  EXPECT_GT(spd->gettRFC1_dlr(), 0);
  EXPECT_EQ(spd->gettAA(), findBin("4800B", SpeedBinPackage::ThreeDS).tAA);

  // Monolithic bins clear them again.
  applySpeedBin(*spd, findBin("4800B", SpeedBinPackage::Monolithic));
  EXPECT_EQ(spd->gettRFC1_dlr(), 0);
  EXPECT_EQ(spd->gettRFC2_dlr(), 0);
  EXPECT_EQ(spd->gettRFCsb_dlr(), 0);
}

TEST(ApplySpeedBin, LeavesRefreshAloneForUnlistedDensities)
{
  auto spd = blankSPD(Density::_64Gb, 8);
  spd->settRFC1_slr(999);
  const SpeedBinResult result = applySpeedBin(*spd, findBin("6400B", SpeedBinPackage::Monolithic));
  EXPECT_FALSE(result.refreshTimingsSet);
  EXPECT_EQ(spd->gettRFC1_slr(), 999);
  EXPECT_EQ(spd->gettAA(), findBin("6400B", SpeedBinPackage::Monolithic).tAA);
}

TEST(ApplySpeedBin, MarksStandardTimingsAndKeepsEverythingElse)
{
  const auto bytes = sampleBytes("DDR5 XMP+EXPO.spd");
  SPD_Struct raw;
  std::memcpy(&raw, bytes.data(), sizeof(raw));
  DDR5SPD spd(raw);
  spd.setStandardTimings(false);
  const SPD_Struct before = spd.spdStruct;

  applySpeedBin(spd, findBin("6000C", SpeedBinPackage::Monolithic));
  EXPECT_TRUE(spd.isStandardTimings());

  // Only bytes 19-102 (timings) may change; module data, manufacturing data,
  // XMP and EXPO stay as they were.
  const auto* a = reinterpret_cast<const unsigned char*>(&before);
  const auto* b = reinterpret_cast<const unsigned char*>(&spd.spdStruct);
  for (size_t offset = 0; offset < eepromBaseSize; offset++) {
    if (offset >= 19 && offset <= 102) continue;
    EXPECT_EQ(a[offset], b[offset]) << "byte " << offset;
  }
}

TEST(ApplySpeedBin, EveryBinLoadsWithConsistentTicks)
{
  for (const SpeedBin& bin : speedBins()) {
    auto spd = blankSPD(Density::_16Gb, 8);
    applySpeedBin(*spd, bin);
    EXPECT_EQ(spd->getMinCycleTime(), bin.tCKmin);
    EXPECT_EQ(spd->gettAA(), bin.tAA);
    EXPECT_TRUE(spd->getCLSupported(evenCL(bin))) << bin.name;
    // The JEDEC limit on tFAW is 32 clocks (1K page).
    EXPECT_EQ(spd->gettFAW_lowerLimit(), 32) << bin.name;
  }
}

// Loading a bin into an XMP or EXPO profile. The sample is a x8, 16 Gb module.
class SpeedBinIntoProfile : public testing::Test {
 protected:
  std::unique_ptr<DDR5SPD> module = loadSample("Sample DDR5 5600 - XMP Only.spd");
  const SpeedBin&          bin = findBin("6400B", SpeedBinPackage::Monolithic);
  XMP3_Profile&            xmp = module->xmpBundle.profile2;
  EXPO_ProfileStruct       expoBytes{};
  EXPO_Profile             expo{expoBytes};
};

TEST_F(SpeedBinIntoProfile, XMPGetsTheBinsTimings) {
  applySpeedBin(xmp, bin, *module);
  EXPECT_EQ(xmp.getMinCycleTime(), bin.tCKmin);
  EXPECT_EQ(xmp.gettAA(), bin.tAA);
  EXPECT_EQ(xmp.gettRC(), bin.tRC);
  EXPECT_EQ(xmp.gettWR(), bin.tWR);
}

TEST_F(SpeedBinIntoProfile, XMPGetsTheBinsCASLatencies) {
  applySpeedBin(xmp, bin, *module);
  const CAS binLatencies{bin.casLatencies[0], bin.casLatencies[1], bin.casLatencies[2], bin.casLatencies[3], bin.casLatencies[4]};
  for (unsigned short cl = minCASLatency; cl <= maxCASLatency; cl += 2) {
    EXPECT_EQ(xmp.getCLSupported(cl), utilities::IsCLSupportedDDR5(binLatencies, cl)) << "CL" << cl;
  }
}

TEST_F(SpeedBinIntoProfile, XMPGetsTheGradesLowerLimits) {
  applySpeedBin(xmp, bin, *module);
  const LowerLimitTimings* lower = findLowerLimitTimings(bin.grade, bin.package);
  ASSERT_NE(lower, nullptr);
  EXPECT_EQ(xmp.gettRRD_L(), lower->tRRD_L_1K.ps);  // x8: 1K page
  EXPECT_EQ(xmp.gettRRD_L_lowerLimit(), lower->tRRD_L_1K.nCK);
  EXPECT_EQ(xmp.gettRTP(), lower->tRTP.ps);
  EXPECT_EQ(xmp.gettRTP_lowerLimit(), lower->tRTP.nCK);
}

TEST_F(SpeedBinIntoProfile, XMPGetsTheModulesRefreshTimes) {
  const SpeedBinResult  result = applySpeedBin(xmp, bin, *module);
  const RefreshTimings* refresh = findRefreshTimings(16, bin.package);
  ASSERT_NE(refresh, nullptr);
  EXPECT_TRUE(result.refreshTimingsSet);
  EXPECT_EQ(xmp.gettRFC1(), refresh->tRFC1_slr);
  EXPECT_EQ(xmp.gettRFC(), refresh->tRFCsb_slr);
}

TEST_F(SpeedBinIntoProfile, XMPGetsJEDECVoltages) {
  applySpeedBin(xmp, bin, *module);
  EXPECT_EQ(xmp.getVDD(), 110);
  EXPECT_EQ(xmp.getVDDQ(), 110);
  EXPECT_EQ(xmp.getVPP(), 180);
  EXPECT_EQ(xmp.getVMEMCtrl(), 110);
}

TEST_F(SpeedBinIntoProfile, XMPKeepsItsCommandRate) {
  xmp.setCommandRate(CommandRate::_1n);
  applySpeedBin(xmp, bin, *module);
  EXPECT_EQ(xmp.getCommandRate(), CommandRate::_1n);
}

TEST_F(SpeedBinIntoProfile, EXPOGetsTheBinsTimings) {
  applySpeedBin(expo, bin, *module);
  const LowerLimitTimings* lower = findLowerLimitTimings(bin.grade, bin.package);
  ASSERT_NE(lower, nullptr);
  EXPECT_EQ(expo.getMinCycleTime(), bin.tCKmin);
  EXPECT_EQ(expo.gettAA(), bin.tAA);
  EXPECT_EQ(expo.gettFAW(), lower->tFAW_1K.ps);
  EXPECT_EQ(expo.gettRFC2(), findRefreshTimings(16, bin.package)->tRFC2_slr);
}

TEST_F(SpeedBinIntoProfile, EXPOGetsJEDECVoltages) {
  applySpeedBin(expo, bin, *module);
  EXPECT_EQ(expo.getVDD(), 110);
  EXPECT_EQ(expo.getVDDQ(), 110);
  EXPECT_EQ(expo.getVPP(), 180);
}

TEST_F(SpeedBinIntoProfile, LeavesTheJEDECSectionAlone) {
  const std::vector<unsigned char> before(bytesOf(*module), bytesOf(*module) + 448);
  applySpeedBin(xmp, bin, *module);
  EXPECT_EQ(std::memcmp(before.data(), bytesOf(*module), before.size()), 0);
}

}  // namespace
