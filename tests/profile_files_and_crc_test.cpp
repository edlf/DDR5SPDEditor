// Tests for profile file bytes, fixing all checksums at once, and the SPD
// object's ownership rules.

#include <gtest/gtest.h>

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "ddr5spd.h"
#include "expo.h"
#include "profilebytes.h"
#include "xmp3.h"

using namespace ddr5_structs;

namespace {

QByteArray readSample(const std::string &name) {
  std::ifstream file(std::string(SPD_EXAMPLES_DIR) + "/" + name, std::ios::binary);
  const std::string data{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
  return QByteArray(data.data(), static_cast<qsizetype>(data.size()));
}

std::unique_ptr<DDR5SPD> loadSample(const std::string &name) {
  SPDLoadError error;
  return DDR5SPD::fromBytes(readSample(name), error);
}

// --- Profile bytes ---------------------------------------------------------

TEST(ProfileBytes, XMPProfileRoundTrips) {
  const QByteArray file = readSample("Sample XMP3 Profile.bin");

  const QByteArray written = toBytes(xmpProfileFromBytes(file));

  EXPECT_EQ(written, file);
}

TEST(ProfileBytes, EXPOProfileRoundTrips) {
  const QByteArray file = readSample("EXPO_Profile_6000_CL38.bin");

  const QByteArray written = toBytes(expoProfileFromBytes(file));

  EXPECT_EQ(written, file);
}

TEST(ProfileBytes, ProfilesHaveTheirFileSize) {
  EXPECT_EQ(toBytes(XMP_ProfileStruct{}).size(), 64);
  EXPECT_EQ(toBytes(EXPO_ProfileStruct{}).size(), 40);
}

TEST(ProfileBytes, WrongSizeXMPFileThrows) {
  const QByteArray tooShort(63, '\0');

  EXPECT_THROW(xmpProfileFromBytes(tooShort), std::invalid_argument);
}

TEST(ProfileBytes, WrongSizeEXPOFileThrows) {
  const QByteArray anXMPProfile = readSample("Sample XMP3 Profile.bin");

  EXPECT_THROW(expoProfileFromBytes(anXMPProfile), std::invalid_argument);
}

TEST(ProfileBytes, EmptyFileThrows) {
  EXPECT_THROW(xmpProfileFromBytes(QByteArray()), std::invalid_argument);
}

TEST(ProfileBytes, ErrorNamesExpectedAndActualSize) {
  try {
    expoProfileFromBytes(QByteArray(12, '\0'));
    FAIL() << "no exception";
  } catch (const std::invalid_argument &error) {
    EXPECT_STREQ(error.what(), "An EXPO profile must be 40 bytes, got 12");
  }
}

// --- fixAllCRCs ------------------------------------------------------------

TEST(FixAllCRCs, FixesTheBaseChecksum) {
  auto spd = loadSample("Sample DDR5 5600.spd");
  spd->settAA(spd->gettAA() + 1);

  spd->fixAllCRCs();

  EXPECT_TRUE(spd->isCRCValid());
}

TEST(FixAllCRCs, FixesXMPAndEXPOChecksums) {
  auto spd = loadSample("Sample DDR5 5600 - EXPO XMP Hybrid.spd");
  spd->xmpBundle.profile1.settAA(spd->xmpBundle.profile1.gettAA() + 1);
  spd->expoBundle.profile1.settAA(spd->expoBundle.profile1.gettAA() + 1);
  const unsigned short xmpBefore = spd->xmpBundle.profile1.getCRC();
  const unsigned short expoBefore = spd->expoBundle.getCRC();

  spd->fixAllCRCs();

  EXPECT_NE(spd->xmpBundle.profile1.getCRC(), xmpBefore);
  EXPECT_NE(spd->expoBundle.getCRC(), expoBefore);
}

TEST(FixAllCRCs, LeavesTheEXPORegionAloneWithoutEXPO) {
  auto spd = loadSample("Sample DDR5 5600 - XMP Only.spd");
  const QByteArray before = spd->getBytes();

  spd->fixAllCRCs();

  EXPECT_EQ(spd->getBytes().mid(832, 128), before.mid(832, 128));
}

// --- Ownership -------------------------------------------------------------

TEST(DDR5SPDOwnership, CannotBeCopiedOrMoved) {
  // Its XMP and EXPO bundles refer to its own bytes, so a copy (or move)
  // would keep editing the original object's bytes.
  EXPECT_FALSE(std::is_copy_constructible_v<DDR5SPD>);
  EXPECT_FALSE(std::is_copy_assignable_v<DDR5SPD>);
  EXPECT_FALSE(std::is_move_constructible_v<DDR5SPD>);
  EXPECT_FALSE(std::is_move_assignable_v<DDR5SPD>);
}

TEST(ProfileOwnership, ProfilesNeedBytesToWorkOn) {
  // Profiles used to default to one shared global struct.
  EXPECT_FALSE(std::is_default_constructible_v<XMP3_Profile>);
  EXPECT_FALSE(std::is_default_constructible_v<EXPO_Profile>);
}

TEST(ProfileOwnership, ProfilesEditTheirOwnBytes) {
  XMP_ProfileStruct firstBytes{};
  XMP_ProfileStruct secondBytes{};
  XMP3_Profile first(firstBytes);
  XMP3_Profile second(secondBytes);

  first.settAA(16000);

  EXPECT_EQ(second.gettAA(), 0);
}

}  // namespace
