// Tests for the base SPD block (bytes 0-1023): the SPD_Struct byte layout,
// decoding the sample files, and the DDR5SPD accessors.

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <ostream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "ddr5spd.h"
#include "ddr5spd_structs.h"
#include "utilities.h"

using namespace ddr5_structs;

namespace {

// ---------------------------------------------------------------------------
// Byte layout: every field sits at the byte offset the DDR5 SPD spec gives it
// (see the byte numbers in the comments of ddr5spd_structs.h).
// ---------------------------------------------------------------------------

struct FieldOffset {
  const char *field;
  size_t actual;
  size_t expected;
};

#define FIELD(name, byte) FieldOffset{#name, offsetof(SPD_Struct, name), byte}

TEST(SPDStructLayout, IsExactlyOneKilobyte) {
  EXPECT_EQ(sizeof(SPD_Struct), 1024u);
}

TEST(SPDStructLayout, FieldsAreAtSpecByteOffsets) {
  const FieldOffset fields[] = {
      // Bytes 0-127: general configuration
      FIELD(bytesUsed, 0),
      FIELD(revision_BaseConfig, 1),
      FIELD(memoryType, 2),
      FIELD(moduleType, 3),
      FIELD(firstDensityPackage, 4),
      FIELD(firstAddressing, 5),
      FIELD(firstIOWitdth, 6),
      FIELD(firstBankGroups, 7),
      FIELD(secondDensityPackage, 8),
      FIELD(secondAddressing, 9),
      FIELD(secondIOWitdth, 10),
      FIELD(secondBankGroups, 11),
      FIELD(sdramBL32, 12),
      FIELD(sdramDutyCycle, 13),
      FIELD(sdramFaultHandling, 14),
      FIELD(voltageVDD, 16),
      FIELD(voltageVDDQ, 17),
      FIELD(voltageVPP, 18),
      FIELD(sdramTimming, 19),
      FIELD(minCycleTime, 20),
      FIELD(maxCycleTime, 22),
      FIELD(clSupported, 24),
      FIELD(tAA, 30),
      FIELD(tRCD, 32),
      FIELD(tRP, 34),
      FIELD(tRAS, 36),
      FIELD(tRC, 38),
      FIELD(tWR, 40),
      FIELD(tRFC1_slr, 42),
      FIELD(tRFC2_slr, 44),
      FIELD(tRFCsb_slr, 46),
      FIELD(tRFC1_dlr, 48),
      FIELD(tRFC2_dlr, 50),
      FIELD(tRFCsb_dlr, 52),
      FIELD(refreshManagementFirst, 54),
      FIELD(adaptiveRefreshManagementAFirst, 58),
      FIELD(adaptiveRefreshManagementBFirst, 62),
      FIELD(adaptiveRefreshManagementCFirst, 66),
      FIELD(tRRD_L, 70),
      FIELD(tRRD_L_lowerLimit, 72),
      FIELD(tCCD_L, 73),
      FIELD(tCCD_L_lowerLimit, 75),
      FIELD(tCCD_L_WR, 76),
      FIELD(tCCD_L_WR_lowerLimit, 78),
      FIELD(tCCD_L_WR2, 79),
      FIELD(tCCD_L_WR2_lowerLimit, 81),
      FIELD(tFAW, 82),
      FIELD(tFAW_lowerLimit, 84),
      FIELD(tCCD_L_WTR, 85),
      FIELD(tCCD_L_WTR_lowerLimit, 87),
      FIELD(tCCD_S_WTR, 88),
      FIELD(tCCD_S_WTR_lowerLimit, 90),
      FIELD(tRTP, 91),
      FIELD(tRTP_lowerLimit, 93),
      FIELD(tCCD_M, 94),
      FIELD(tCCD_M_lowerLimit, 96),
      FIELD(tCCD_M_WR, 97),
      FIELD(tCCD_M_WR_lowerLimit, 99),
      FIELD(tCCD_M_WTR, 100),
      FIELD(tCCD_M_WTR_lowerLimit, 102),
      FIELD(reserved_103_127, 103),
      // Bytes 192-447: common/standard module parameters
      FIELD(revision_CommonBytes, 192),
      FIELD(hashingSequence, 193),
      FIELD(spdHub, 194),
      FIELD(pmic0, 198),
      FIELD(pmic1, 202),
      FIELD(pmic2, 206),
      FIELD(thermalSensor, 210),
      FIELD(moduleHeight, 230),
      FIELD(moduleMaxThickness, 231),
      FIELD(refRawCard, 232),
      FIELD(dimmAttributes, 233),
      FIELD(moduleOrganization, 234),
      FIELD(memoryChannelBusWidth, 235),
      // Bytes 510-511: CRC over bytes 0-509
      FIELD(checksum, 510),
      // Bytes 512-639: manufacturing information
      FIELD(moduleManufacturer, 512),
      FIELD(manufactureLocation, 514),
      FIELD(manufactureDate, 515),
      FIELD(serialNumber, 517),
      FIELD(modulePartnumber, 521),
      FIELD(moduleRevision, 551),
      FIELD(dramManufacturer, 552),
      FIELD(dramStepping, 554),
      // Bytes 640-1023: end user section (XMP/EXPO)
      FIELD(xmpExpoBlock, 640),
  };

  for (const FieldOffset &f : fields) {
    EXPECT_EQ(f.actual, f.expected) << f.field;
  }
}

#undef FIELD

TEST(SPDStructLayout, AuxDeviceIsFourBytes) {
  // Manufacturer ID (2 bytes), device type, device revision.
  EXPECT_EQ(sizeof(AuxDevice), 4u);
  EXPECT_EQ(offsetof(AuxDevice, deviceType), 2u);
  EXPECT_EQ(offsetof(AuxDevice, revision), 3u);
}

TEST(SPDStructLayout, TwoByteFieldsAreLittleEndian) {
  SPD_Struct raw{};
  raw.tAA = 0x1234;
  const auto *bytes = reinterpret_cast<const unsigned char *>(&raw);
  EXPECT_EQ(bytes[30], 0x34);
  EXPECT_EQ(bytes[31], 0x12);
}

// ---------------------------------------------------------------------------
// Sample files in "SPD examples/". Expected values were read from the raw
// file bytes, independently of this code.
// ---------------------------------------------------------------------------

std::vector<unsigned char> readFile(const std::string &name) {
  std::ifstream file(std::string(SPD_EXAMPLES_DIR) + "/" + name, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

// DDR5SPD holds references into its own struct, so keep it on the heap and
// never copy it.
std::unique_ptr<DDR5SPD> loadSPD(const std::vector<unsigned char> &bytes) {
  SPD_Struct raw;
  std::memcpy(&raw, bytes.data(), sizeof(raw));
  return std::make_unique<DDR5SPD>(raw);
}

struct SampleFile {
  const char *name;
  unsigned short minCycleTime;
  unsigned int frequency;
  unsigned short tAA;
  unsigned short tAATicks;
  unsigned short crc;
  bool xmp;
  bool expo;
};

// Show the file name instead of raw bytes in test output.
void PrintTo(const SampleFile &sample, std::ostream *os) {
  *os << '"' << sample.name << '"';
}

class SampleFileTest : public testing::TestWithParam<SampleFile> {};

TEST_P(SampleFileTest, FileIsAFullSPD) {
  const auto bytes = readFile(GetParam().name);
  ASSERT_EQ(bytes.size(), eepromBaseSize) << "missing or truncated sample file";
}

TEST_P(SampleFileTest, DecodesCommonFields) {
  const auto bytes = readFile(GetParam().name);
  ASSERT_EQ(bytes.size(), eepromBaseSize);
  auto spd = loadSPD(bytes);

  EXPECT_EQ(spd->spdStruct.memoryType, 0x12);  // DDR5
  EXPECT_EQ(spd->getFormFactor(), FormFactor::UDIMM);
  EXPECT_EQ(spd->getDensity(), Density::_16Gb);
  EXPECT_EQ(spd->getDeviceWidth(), 8);
  EXPECT_EQ(spd->getBankGroups(), 8);
  EXPECT_EQ(spd->getBanksPerBankGroup(), 4);
  EXPECT_EQ(spd->getColumnAddresses(), 10);
  EXPECT_EQ(spd->getRowAddresses(), 16);
  EXPECT_EQ(spd->getVDD(), 110);
  EXPECT_EQ(spd->getVDDQ(), 110);
  EXPECT_EQ(spd->getVPP(), 180);
  EXPECT_TRUE(spd->isStandardTimings());
  EXPECT_EQ(spd->gettRFC1_slr(), 295);
  EXPECT_EQ(spd->gettRFC2_slr(), 160);
  EXPECT_EQ(spd->gettRFCsb_slr(), 130);
  EXPECT_EQ(spd->gettRRD_L(), 5000);
  EXPECT_EQ(spd->gettRRD_L_lowerLimit(), 8);
  EXPECT_EQ(spd->gettCCD_L_WR(), 20000);
  EXPECT_EQ(spd->gettCCD_L_WR_lowerLimit(), 32);
  EXPECT_EQ(spd->gettRTP(), 7500);
  EXPECT_EQ(spd->gettRTP_lowerLimit(), 12);
}

TEST_P(SampleFileTest, DecodesSpeedAndTimings) {
  const SampleFile &sample = GetParam();
  const auto bytes = readFile(sample.name);
  ASSERT_EQ(bytes.size(), eepromBaseSize);
  auto spd = loadSPD(bytes);

  EXPECT_EQ(spd->getMinCycleTime(), sample.minCycleTime);
  EXPECT_EQ(spd->getFrequency(), sample.frequency);
  EXPECT_EQ(spd->getMT(), sample.frequency * 2);
  EXPECT_EQ(spd->gettAA(), sample.tAA);
  EXPECT_EQ(spd->gettAA_tick(), sample.tAATicks);
}

TEST_P(SampleFileTest, ChecksumIsValid) {
  const SampleFile &sample = GetParam();
  const auto bytes = readFile(sample.name);
  ASSERT_EQ(bytes.size(), eepromBaseSize);
  auto spd = loadSPD(bytes);

  EXPECT_EQ(spd->getCRC(), sample.crc);
  EXPECT_EQ(spd->calculateJedecCRC(), sample.crc);
  EXPECT_TRUE(spd->isCRCValid());
}

TEST_P(SampleFileTest, DetectsXMPAndEXPO) {
  const SampleFile &sample = GetParam();
  const auto bytes = readFile(sample.name);
  ASSERT_EQ(bytes.size(), eepromBaseSize);
  auto spd = loadSPD(bytes);

  EXPECT_EQ(spd->isXMPPresent(), sample.xmp);
  EXPECT_EQ(spd->isEXPOPresent(), sample.expo);
}

TEST_P(SampleFileTest, SavesTheSameBytesItLoaded) {
  const auto bytes = readFile(GetParam().name);
  ASSERT_EQ(bytes.size(), eepromBaseSize);
  auto spd = loadSPD(bytes);

  const QByteArray saved = spd->getBytes();
  ASSERT_EQ(static_cast<size_t>(saved.size()), bytes.size());
  EXPECT_EQ(std::memcmp(saved.constData(), bytes.data(), bytes.size()), 0);
}

INSTANTIATE_TEST_SUITE_P(Samples, SampleFileTest,
                         testing::Values(SampleFile{"Sample DDR5 5600.spd", 357, 2800, 16428, 46, 0x9e9f, false, false},
                                         SampleFile{"Sample DDR5 5600 - XMP Only.spd", 357, 2800, 16428, 46, 0x9e9f, true, false},
                                         SampleFile{"Sample DDR5 5600 - EXPO XMP Hybrid.spd", 357, 2800, 16428, 46, 0x9e9f, true, true},
                                         SampleFile{"DDR5 XMP+EXPO.spd", 416, 2400, 16640, 40, 0x8021, true, true}),
                         [](const testing::TestParamInfo<SampleFile> &info) {
                           std::string name = info.param.name;
                           for (char &c : name) {
                             if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
                           }
                           return name;
                         });

TEST(SampleFiles, DDR5_5600SupportedCASLatencies) {
  auto spd = loadSPD(readFile("Sample DDR5 5600.spd"));
  const std::vector<int> supported = {22, 28, 30, 32, 36, 40, 42, 46, 50};  // bytes 24-25 = 0x72 0xAD
  for (int cl = 20; cl <= 98; cl += 2) {
    const bool expected = std::find(supported.begin(), supported.end(), cl) != supported.end();
    EXPECT_EQ(spd->getCLSupported(cl), expected) << "CL" << cl;
  }
}

TEST(SampleFiles, ManufacturingInformation) {
  auto spd = loadSPD(readFile("DDR5 XMP+EXPO.spd"));
  EXPECT_EQ(spd->getManufacturingYear(), 23);  // byte 515 = 0x23 (BCD)
  EXPECT_EQ(spd->getManufacturingWeek(), 37);  // byte 516 = 0x37 (BCD)
  EXPECT_EQ(spd->getPartNumber(), "UD5-6000                      ");
  EXPECT_EQ(spd->spdStruct.moduleManufacturer, 0xEF04);
  EXPECT_EQ(spd->spdStruct.dramManufacturer, 0xAD80);
}

// ---------------------------------------------------------------------------
// Accessors write the right bytes.
// ---------------------------------------------------------------------------

std::unique_ptr<DDR5SPD> emptySPD() {
  return std::make_unique<DDR5SPD>(SPD_Struct{});
}

const unsigned char *bytesOf(const DDR5SPD &spd) {
  return reinterpret_cast<const unsigned char *>(&spd.spdStruct);
}

TEST(SPDAccessors, TimingSettersWriteTheirBytes) {
  auto spd = emptySPD();
  spd->settAA(0x3039);
  spd->settRFC1_slr(0x0127);
  spd->settRRD_L(0x1388);
  spd->settRRD_L_lowerLimit(8);
  spd->settCCD_M_WTR(0xABCD);
  spd->settCCD_M_WTR_lowerLimit(0x7F);

  const unsigned char *b = bytesOf(*spd);
  EXPECT_EQ(b[30], 0x39);
  EXPECT_EQ(b[31], 0x30);
  EXPECT_EQ(b[42], 0x27);
  EXPECT_EQ(b[43], 0x01);
  EXPECT_EQ(b[70], 0x88);
  EXPECT_EQ(b[71], 0x13);
  EXPECT_EQ(b[72], 8);
  EXPECT_EQ(b[100], 0xCD);
  EXPECT_EQ(b[101], 0xAB);
  EXPECT_EQ(b[102], 0x7F);
}

TEST(SPDAccessors, EachCASLatencyIsOneBit) {
  // Bytes 24-28: bit n of the 40-bit field is CL 20 + 2n.
  for (int cl = 20; cl <= 98; cl += 2) {
    auto spd = emptySPD();
    spd->setCLSupported(cl, true);
    const int bit = (cl - 20) / 2;
    for (int i = 0; i < 5; i++) {
      const unsigned char expected = (i == bit / 8) ? (1 << (bit % 8)) : 0;
      EXPECT_EQ(bytesOf(*spd)[24 + i], expected) << "CL" << cl << " byte " << 24 + i;
    }
    EXPECT_TRUE(spd->getCLSupported(cl));
    spd->setCLSupported(cl, false);
    EXPECT_FALSE(spd->getCLSupported(cl));
  }
}

TEST(SPDAccessors, InvalidCASLatenciesAreIgnored) {
  auto spd = emptySPD();
  for (int cl : {0, 18, 21, 99, 100}) {
    spd->setCLSupported(cl, true);
    EXPECT_FALSE(spd->getCLSupported(cl)) << "CL" << cl;
  }
  for (int i = 24; i <= 28; i++) {
    EXPECT_EQ(bytesOf(*spd)[i], 0) << "byte " << i;
  }
}

TEST(SPDAccessors, FrequencyFromCycleTime) {
  auto spd = emptySPD();
  const struct {
    unsigned short cycleTime;
    unsigned int frequency;
  } speeds[] = {{625, 1600}, {416, 2400}, {357, 2800}, {312, 3200}, {277, 3600}, {250, 4000}};
  for (const auto &s : speeds) {
    spd->setMinCycleTime(s.cycleTime);
    EXPECT_EQ(spd->getFrequency(), s.frequency) << s.cycleTime << " ps";
    EXPECT_EQ(spd->getMT(), 2 * s.frequency) << s.cycleTime << " ps";
  }
}

TEST(SPDAccessors, TicksUseJEDECRounding) {
  // Standard speed bins: tAA in ps at tCKmin rounds to the bin's CL.
  auto spd = emptySPD();
  const struct {
    unsigned short cycleTime;
    unsigned short tAA;
    unsigned short cl;
  } bins[] = {{416, 16640, 40}, {357, 16428, 46}, {312, 16250, 52}};
  for (const auto &b : bins) {
    spd->setMinCycleTime(b.cycleTime);
    spd->settAA(b.tAA);
    EXPECT_EQ(spd->gettAA_tick(), b.cl) << b.tAA << " ps at " << b.cycleTime << " ps";
  }
}

TEST(SPDAccessors, TickSettersRoundTrip) {
  auto spd = emptySPD();
  spd->setMinCycleTime(357);
  for (unsigned short ticks = 1; ticks <= 183; ticks++) {
    spd->settAA_tick(ticks);
    ASSERT_EQ(spd->gettAA_tick(), ticks);
  }
  for (unsigned short ticks = 1; ticks <= 2000; ticks++) {
    spd->settRFC1_slr_tick(ticks);
    ASSERT_GE(spd->gettRFC1_slr_tick(), ticks);
  }
}

TEST(SPDAccessors, ChecksumCoversBytes0To509) {
  auto spd = emptySPD();
  spd->settAA(16428);
  spd->fixCRC();
  EXPECT_TRUE(spd->isCRCValid());

  // A change inside the covered range invalidates it...
  spd->spdStruct.reserved_448_509[61] ^= 0xFF;  // byte 509
  EXPECT_FALSE(spd->isCRCValid());
  spd->fixCRC();
  EXPECT_TRUE(spd->isCRCValid());

  // ...a change after the checksum does not.
  spd->spdStruct.moduleManufacturer = spd->spdStruct.moduleManufacturer ^ 0xFFFF;  // bytes 512-513
  EXPECT_TRUE(spd->isCRCValid());
}

TEST(SPDAccessors, ChecksumMatchesKnownValue) {
  // CRC-16/XMODEM (poly 0x1021, init 0) of 510 zero bytes is 0.
  auto spd = emptySPD();
  EXPECT_EQ(spd->calculateJedecCRC(), 0);
  spd->spdStruct.bytesUsed = 0x30;
  // Computed independently: CRC-16/XMODEM of 0x30 followed by 509 zeros.
  unsigned int crc = 0;
  for (int i = 0; i < 510; i++) {
    crc ^= (i == 0 ? 0x30 : 0) << 8;
    for (int j = 0; j < 8; j++) crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) & 0xFFFF : (crc << 1) & 0xFFFF;
  }
  EXPECT_EQ(spd->calculateJedecCRC(), crc);
}

TEST(SPDAccessors, FormFactorAndDensityKeepOtherBits) {
  auto spd = emptySPD();
  spd->spdStruct.moduleType = 0xA0;
  spd->setFormFactor(FormFactor::SODIMM);
  EXPECT_EQ(spd->spdStruct.moduleType, 0xA3);
  EXPECT_EQ(spd->getFormFactor(), FormFactor::SODIMM);

  spd->spdStruct.firstDensityPackage = 0xE0;
  spd->setDensity(Density::_32Gb);
  EXPECT_EQ(spd->spdStruct.firstDensityPackage, 0xE6);
  EXPECT_EQ(spd->getDensity(), Density::_32Gb);
}

// Byte 5: bits 7-5 column address bits (10, 11), bits 4-0 row address bits (16-18).
TEST(SPDAccessors, AddressingRoundTrips) {
  for (unsigned short columns : {10, 11}) {
    for (unsigned short rows : {16, 17, 18}) {
      auto spd = emptySPD();
      spd->setColumnAddresses(columns);
      spd->setRowAddresses(rows);
      EXPECT_EQ(spd->getColumnAddresses(), columns);
      EXPECT_EQ(spd->getRowAddresses(), rows);
      EXPECT_EQ(spd->spdStruct.firstAddressing, ((columns - 10) << 5) | (rows - 16)) << columns << "/" << rows;
    }
  }
}

// Byte 6: bits 7-5 device width (x4, x8, x16, x32).
TEST(SPDAccessors, DeviceWidthRoundTrips) {
  const unsigned short widths[] = {4, 8, 16, 32};
  for (int i = 0; i < 4; i++) {
    auto spd = emptySPD();
    spd->spdStruct.firstIOWitdth = 0x1F;  // low bits must survive
    spd->setDeviceWidth(widths[i]);
    EXPECT_EQ(spd->getDeviceWidth(), widths[i]);
    EXPECT_EQ(spd->spdStruct.firstIOWitdth, (i << 5) | 0x1F) << "x" << widths[i];
  }
}

// Byte 7: bits 7-5 bank groups (1, 2, 4, 8), bits 2-0 banks per bank group (1, 2, 4).
TEST(SPDAccessors, BankGroupsRoundTrip) {
  const unsigned short groups[] = {1, 2, 4, 8};
  const unsigned short banks[] = {1, 2, 4};
  for (int g = 0; g < 4; g++) {
    for (int b = 0; b < 3; b++) {
      auto spd = emptySPD();
      spd->setBankGroups(groups[g]);
      spd->setBanksPerBankGroup(banks[b]);
      EXPECT_EQ(spd->getBankGroups(), groups[g]);
      EXPECT_EQ(spd->getBanksPerBankGroup(), banks[b]);
      EXPECT_EQ(spd->spdStruct.firstBankGroups, (g << 5) | b) << groups[g] << " groups, " << banks[b] << " banks";
    }
  }
}

TEST(SPDAccessors, ReservedDieEncodingsReadAsZero) {
  auto spd = emptySPD();
  spd->spdStruct.firstAddressing = (2 << 5) | 3;  // column code 2, row code 3: both reserved
  spd->spdStruct.firstIOWitdth = 4 << 5;           // width code 4: reserved
  spd->spdStruct.firstBankGroups = (4 << 5) | 3;   // bank group code 4, banks code 3: reserved
  EXPECT_EQ(spd->getColumnAddresses(), 0);
  EXPECT_EQ(spd->getRowAddresses(), 0);
  EXPECT_EQ(spd->getDeviceWidth(), 0);
  EXPECT_EQ(spd->getBankGroups(), 0);
  EXPECT_EQ(spd->getBanksPerBankGroup(), 0);
}

TEST(SPDAccessors, DieSettersIgnoreValuesWithoutAnEncoding) {
  auto spd = emptySPD();
  spd->spdStruct.firstAddressing = 0x21;
  spd->spdStruct.firstIOWitdth = 0x20;
  spd->spdStruct.firstBankGroups = 0x62;
  spd->setColumnAddresses(12);
  spd->setRowAddresses(15);
  spd->setDeviceWidth(64);
  spd->setBankGroups(3);
  spd->setBanksPerBankGroup(8);
  EXPECT_EQ(spd->spdStruct.firstAddressing, 0x21);
  EXPECT_EQ(spd->spdStruct.firstIOWitdth, 0x20);
  EXPECT_EQ(spd->spdStruct.firstBankGroups, 0x62);
}

TEST(SPDAccessors, ManufacturingDateIsBCD) {
  auto spd = emptySPD();
  spd->setManufacturingYear(24);
  spd->setManufacturingWeek(9);
  EXPECT_EQ(spd->spdStruct.manufactureDate[0], 0x24);
  EXPECT_EQ(spd->spdStruct.manufactureDate[1], 0x09);
  EXPECT_EQ(spd->getManufacturingYear(), 24);
  EXPECT_EQ(spd->getManufacturingWeek(), 9);

  spd->setManufacturingWeek(60);  // clamps to week 52
  EXPECT_EQ(spd->getManufacturingWeek(), 52);
}

TEST(SPDAccessors, EveryDateValueRoundTrips) {
  for (unsigned char value = 0; value <= 99; value++) {
    const unsigned char byte = utilities::convert_to_date_byte(value);
    EXPECT_EQ(byte, ((value / 10) << 4) | (value % 10)) << int(value);
    EXPECT_EQ(utilities::convert_date_byte(byte), value) << int(value);
  }
  EXPECT_EQ(utilities::convert_to_date_byte(150), 0x99);  // clamps to 99
}

TEST(SPDAccessors, InvalidBCDDateDoesNotThrow) {
  // A dump with a non-BCD date byte must still load, not throw.
  auto spd = emptySPD();
  for (unsigned char value : {0x1A, 0xA1, 0xFF}) {
    spd->spdStruct.manufactureDate[0] = value;
    spd->spdStruct.manufactureDate[1] = value;
    EXPECT_NO_THROW(spd->getManufacturingYear()) << "year byte " << int(value);
    EXPECT_NO_THROW(spd->getManufacturingWeek()) << "week byte " << int(value);
    EXPECT_EQ(spd->getManufacturingYear(), 0) << "year byte " << int(value);  // unknown
  }
}

TEST(SPDAccessors, PartNumberRoundTrips) {
  auto spd = emptySPD();
  spd->setPartNumber("F5-6000J3038F16G");
  EXPECT_EQ(spd->getPartNumber(), "F5-6000J3038F16G");
  // The rest of the 30-byte field is cleared.
  for (size_t i = 16; i < partNumberSize; i++) {
    EXPECT_EQ(spd->spdStruct.modulePartnumber[i], 0) << "byte " << 521 + i;
  }
}

TEST(SPDAccessors, FullLengthPartNumberStaysInsideItsField) {
  auto spd = emptySPD();
  spd->spdStruct.moduleRevision = 'X';  // byte 551, right after the field
  const std::string thirty(partNumberSize, 'A');
  spd->setPartNumber(thirty + "overflow");
  EXPECT_EQ(spd->getPartNumber(), thirty);
  EXPECT_EQ(spd->spdStruct.moduleRevision, 'X');
}

// ---------------------------------------------------------------------------
// XMP checksums with EXPO present.
// ---------------------------------------------------------------------------

TEST(XMPWithEXPO, FixingXMPChecksumsLeavesEXPOBytesAlone) {
  // In a hybrid XMP+EXPO SPD, XMP profile 3 and user profile 1 share their
  // bytes with the EXPO block, so their checksums must not be written, even
  // when a dump has profile 3's enable bit set.
  auto bytes = readFile("Sample DDR5 5600 - EXPO XMP Hybrid.spd");
  ASSERT_EQ(bytes.size(), eepromBaseSize);
  bytes[offsetof(SPD_Struct, xmpExpoBlock) + offsetof(XMP_HeaderStruct, profileEnBits)] |= 1 << xmpProfile3EnableBit;
  auto spd = loadSPD(bytes);
  ASSERT_TRUE(spd->isEXPOPresent());
  ASSERT_TRUE(spd->xmpBundle.isXMP3Enabled());

  const size_t expoStart = offsetof(SPD_Struct, xmpExpoBlock) + offsetof(XMP_EXPO_Hybrid_Struct, expo_struct);
  spd->xmpBundle.fixCRCs();

  const QByteArray saved = spd->getBytes();
  EXPECT_EQ(std::memcmp(saved.constData() + expoStart, bytes.data() + expoStart, EXPOSize), 0);
}

}  // namespace
