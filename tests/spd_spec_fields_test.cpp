// Tests for the JESD400-5D (Release 1.4) fields: revisions, module type and
// package bits, SDRAM feature bits, support devices, DIMM attributes, the
// CUDIMM clock driver bytes, zero-timing ticks and end-user error logs.
// Byte and bit positions follow the spec's tables, cited by section.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "ddr5spd.h"
#include "test_helpers.h"
#include "ddr5spd_structs.h"
#include "utilities.h"

using namespace ddr5_structs;
using namespace test_helpers;

namespace {

std::unique_ptr<DDR5SPD> moduleSPD(FormFactor formFactor) {
  auto spd = emptySPD();
  spd->setFormFactor(formFactor);
  return spd;
}

// Annex A.3 bytes 240-256 of an RDIMM: RCD and data buffer IDs, RCD-RW08~0F
// and DB-RW86, all non-zero so any overwrite shows.
std::unique_ptr<DDR5SPD> rdimmWithRegisterBytes() {
  auto           spd = moduleSPD(FormFactor::RDIMM);
  unsigned char* b = bytesOf(*spd);
  for (size_t offset = 240; offset <= 256; offset++) {
    b[offset] = static_cast<unsigned char>(0xA0 + offset - 240);
  }
  return spd;
}

std::vector<unsigned char> moduleSpecificBytes(const DDR5SPD& spd) {
  const unsigned char* b = bytesOf(spd);
  return {b + 240, b + 448};
}

// ---------------------------------------------------------------------------
// Layout of the bytes that used to be reserved in the struct.
// ---------------------------------------------------------------------------

TEST(SpecLayout, NewFieldsAreAtSpecOffsets)
{
  EXPECT_EQ(offsetof(SPD_Struct, reserved_214_228), 214u);
  EXPECT_EQ(offsetof(SPD_Struct, additionalSupportDevices), 229u);               // section 11.5
  EXPECT_EQ(offsetof(SPD_Struct, moduleSpecific.unbuffered.clockDriver), 240u);  // Table 108
  EXPECT_EQ(offsetof(SPD_Struct, moduleSpecific.unbuffered.clockDriverControl.configuration), 244u);
  EXPECT_EQ(offsetof(SPD_Struct, moduleSpecific.unbuffered.clockDriverControl.driveStrength), 245u);
  EXPECT_EQ(offsetof(SPD_Struct, moduleSpecific.unbuffered.clockDriverControl.slewRate), 246u);
  EXPECT_EQ(offsetof(SPD_Struct, moduleSpecific.unbuffered.reserved_247_447), 247u);
  EXPECT_EQ(offsetof(SPD_Struct, reserved_448_509), 448u);
}

// ---------------------------------------------------------------------------
// Bytes 0, 1, 192: SPD device size, beta level and revisions.
// ---------------------------------------------------------------------------

TEST(SpecRevisions, FormatsMajorMinor)
{
  EXPECT_EQ(revisionToString(0x10), "1.0");
  EXPECT_EQ(revisionToString(0x14), "1.4");
  EXPECT_EQ(revisionToString(0x12), "1.2");
  EXPECT_EQ(latestBaseRevision, 0x14);              // JESD400-5D, Table 12
  EXPECT_EQ(latestUnbufferedModuleRevision, 0x12);  // Annex A.2
}

TEST(SpecRevisions, SamplesAreRevision1_0)
{
  auto spd = loadSPD(sampleBytes("Sample DDR5 5600.spd"));
  EXPECT_EQ(spd->getBaseRevision(), 0x10);
  EXPECT_EQ(spd->getModuleRevision(), 0x10);
}

TEST(SpecRevisions, SettersWriteTheRevisionBytes)
{
  auto spd = emptySPD();
  spd->setBaseRevision(latestBaseRevision);
  spd->setModuleRevision(latestUnbufferedModuleRevision);
  EXPECT_EQ(bytesOf(*spd)[1], 0x14);
  EXPECT_EQ(bytesOf(*spd)[192], 0x12);
}

TEST(SpecByte0, DeviceSizeAndBetaLevel)
{
  // Table 18: bits 6-4 size, bit 7 and bits 3-0 the 5-bit beta level.
  auto spd = emptySPD();
  const struct {
    unsigned char  byte;
    unsigned short size;
    unsigned char  beta;
  } cases[] = {
      {0x30, 1024, 0   },
      {0x10, 256,  0   },
      {0x20, 512,  0   },
      {0x40, 2048, 0   },
      {0x00, 0,    0   },
      {0x70, 0,    0   },
      {0xC5, 2048, 0x15},
      {0x3F, 1024, 0x0F}
  };
  for (const auto& testCase : cases) {
    bytesOf(*spd)[0] = testCase.byte;
    EXPECT_EQ(spd->getSPDDeviceSize(), testCase.size) << std::hex << int(testCase.byte);
    EXPECT_EQ(spd->getBetaLevel(), testCase.beta) << std::hex << int(testCase.byte);
  }

  auto sample = loadSPD(sampleBytes("Sample DDR5 5600.spd"));
  EXPECT_EQ(sample->getSPDDeviceSize(), 1024);
}

// ---------------------------------------------------------------------------
// Byte 3: module type and hybrid memory (Table 21).
// ---------------------------------------------------------------------------

TEST(SpecByte3, SOCAMM2IsModuleType9)
{
  auto spd = emptySPD();
  bytesOf(*spd)[3] = 0x09;
  EXPECT_EQ(spd->getFormFactor(), FormFactor::SOCAMM2);
  bytesOf(*spd)[3] = 0;
  spd->setFormFactor(FormFactor::SOCAMM2);
  EXPECT_EQ(bytesOf(*spd)[3], 0x09);
}

TEST(SpecByte3, HybridMediaFromSpecExamples)
{
  auto spd = emptySPD();
  bytesOf(*spd)[3] = 0x91;  // RDIMM, NVDIMM-N hybrid
  EXPECT_EQ(spd->getFormFactor(), FormFactor::RDIMM);
  EXPECT_EQ(spd->getHybridMedia(), HybridMedia::NVDIMM_N);
  bytesOf(*spd)[3] = 0x94;  // LRDIMM, NVDIMM-N hybrid
  EXPECT_EQ(spd->getFormFactor(), FormFactor::LRDIMM);
  EXPECT_EQ(spd->getHybridMedia(), HybridMedia::NVDIMM_N);
  bytesOf(*spd)[3] = 0x0B;  // solder down, not hybrid
  EXPECT_EQ(spd->getFormFactor(), FormFactor::Solder_down);
  EXPECT_EQ(spd->getHybridMedia(), HybridMedia::None);
  bytesOf(*spd)[3] = 0xB2;  // hybrid code 011 is reserved
  EXPECT_EQ(spd->getHybridMedia(), HybridMedia::Reserved);
}

TEST(SpecByte3, HybridSetterKeepsModuleType)
{
  auto spd = emptySPD();
  spd->setFormFactor(FormFactor::RDIMM);
  spd->setHybridMedia(HybridMedia::NVDIMM_P);
  EXPECT_EQ(bytesOf(*spd)[3], 0xA1);
  spd->setHybridMedia(HybridMedia::NVDIMM_N);
  EXPECT_EQ(bytesOf(*spd)[3], 0x91);
  spd->setHybridMedia(HybridMedia::None);
  EXPECT_EQ(bytesOf(*spd)[3], 0x01);
  // Setting the form factor keeps the hybrid bits.
  spd->setHybridMedia(HybridMedia::NVDIMM_N);
  spd->setFormFactor(FormFactor::LRDIMM);
  EXPECT_EQ(bytesOf(*spd)[3], 0x94);
}

// ---------------------------------------------------------------------------
// Byte 4: 5-bit density per die and dies per package (Table 22).
// ---------------------------------------------------------------------------

TEST(SpecByte4, DensityUsesFiveBits)
{
  auto spd = emptySPD();
  bytesOf(*spd)[4] = 0x14;  // code 20 is reserved; a 4-bit read would call it 16 Gb
  EXPECT_EQ(spd->firstSDRAM.getDensity(), Density::_0Gb);

  bytesOf(*spd)[4] = 0x10 | 0x60;  // reserved density bit 4 set, 4H 3DS
  spd->firstSDRAM.setDensity(Density::_16Gb);
  EXPECT_EQ(bytesOf(*spd)[4], 0x64);  // bit 4 cleared, package bits kept
}

TEST(SpecByte4, DiesPerPackageRoundTrips)
{
  const DiesPerPackage values[] = {DiesPerPackage::Monolithic, DiesPerPackage::DDP,     DiesPerPackage::_2H_3DS,
                                   DiesPerPackage::_4H_3DS,    DiesPerPackage::_8H_3DS, DiesPerPackage::_16H_3DS};
  for (int code = 0; code < 6; code++) {
    auto spd = emptySPD();
    spd->firstSDRAM.setDensity(Density::_32Gb);
    spd->firstSDRAM.setDiesPerPackage(values[code]);
    EXPECT_EQ(bytesOf(*spd)[4], (code << 5) | 0x06) << code;
    EXPECT_EQ(spd->firstSDRAM.getDiesPerPackage(), values[code]) << code;
    EXPECT_EQ(spd->firstSDRAM.getDensity(), Density::_32Gb) << code;
  }
}

TEST(SpecByte4, ReservedPackageCodes)
{
  auto spd = emptySPD();
  for (unsigned char code : {6, 7}) {
    bytesOf(*spd)[4] = code << 5;
    EXPECT_EQ(spd->firstSDRAM.getDiesPerPackage(), DiesPerPackage::Reserved) << int(code);
  }
  bytesOf(*spd)[4] = 0x24;
  spd->firstSDRAM.setDiesPerPackage(DiesPerPackage::Reserved);  // ignored
  EXPECT_EQ(bytesOf(*spd)[4], 0x24);
}

TEST(SpecByte4, SamplesAreMonolithic16Gb)
{
  auto spd = loadSPD(sampleBytes("Sample DDR5 5600.spd"));
  EXPECT_EQ(spd->firstSDRAM.getDiesPerPackage(), DiesPerPackage::Monolithic);
  EXPECT_EQ(spd->firstSDRAM.getDensity(), Density::_16Gb);
}

// ---------------------------------------------------------------------------
// Bytes 12-14: SDRAM feature bits (Tables 30-32).
// ---------------------------------------------------------------------------

struct FeatureBit {
  const char*  name;
  size_t       byte;
  unsigned int bit;
  bool (DDR5SPD::*get)() const;
  void (DDR5SPD::*set)(const bool);
};

TEST(SpecFeatures, EachFeatureIsOneBit)
{
  const FeatureBit features[] = {
      {"sPPR per bank",                 12,  7, &DDR5SPD::isSPPRPerBank,                   &DDR5SPD::setSPPRPerBank                  },
      {"sPPR undo/lock",                12,  5, &DDR5SPD::isSPPRUndoLockSupported,         &DDR5SPD::setSPPRUndoLockSupported        },
      {"BL32",                          12,  4, &DDR5SPD::isBL32Supported,                 &DDR5SPD::setBL32Supported                },
      {"MBIST/mPPR",                    12,  1, &DDR5SPD::isMBISTPPRSupported,             &DDR5SPD::setMBISTPPRSupported            },
      {"PASR",                          13,  4, &DDR5SPD::isPASRSupported,                 &DDR5SPD::setPASRSupported                },
      {"PRAC/ABO",                      14,  4, &DDR5SPD::isPRACSupported,                 &DDR5SPD::setPRACSupported                },
      {"wide temperature sense",        14,  3, &DDR5SPD::isWideTemperatureSenseSupported, &DDR5SPD::setWideTemperatureSenseSupported},
      {"writeback suppression",         14,  2, &DDR5SPD::isWritebackSuppressionSupported, &DDR5SPD::setWritebackSuppressionSupported},
      {"writeback suppression in MR15", 14,  1, &DDR5SPD::isWritebackSuppressionInMR15,    &DDR5SPD::setWritebackSuppressionInMR15   },
      {"bounded fault",                 14,  0, &DDR5SPD::isBoundedFaultSupported,         &DDR5SPD::setBoundedFaultSupported        },
      {"Vin_bulk fuse",                 229, 0, &DDR5SPD::isVinBulkFuseInstalled,          &DDR5SPD::setVinBulkFuseInstalled         },
      {"Vin_bulk TVS",                  229, 1, &DDR5SPD::isVinBulkTVSInstalled,           &DDR5SPD::setVinBulkTVSInstalled          },
      {"Vin_mgmt TVS",                  229, 2, &DDR5SPD::isVinMgmtTVSInstalled,           &DDR5SPD::setVinMgmtTVSInstalled          },
      {"heat spreader",                 233, 2, &DDR5SPD::hasHeatSpreader,                 &DDR5SPD::setHeatSpreader                 },
  };
  for (const FeatureBit& feature : features) {
    auto spd = emptySPD();
    (spd.get()->*feature.set)(true);
    EXPECT_EQ(bytesOf(*spd)[feature.byte], 1 << feature.bit) << feature.name;
    EXPECT_TRUE((spd.get()->*feature.get)()) << feature.name;

    bytesOf(*spd)[feature.byte] = 0xFF;
    (spd.get()->*feature.set)(false);
    EXPECT_EQ(bytesOf(*spd)[feature.byte], 0xFF ^ (1 << feature.bit)) << feature.name;
    EXPECT_FALSE((spd.get()->*feature.get)()) << feature.name;
  }
}

TEST(SpecFeatures, DCATypes)
{
  auto spd = emptySPD();
  bytesOf(*spd)[13] = 0x10;  // PASR set, must survive
  for (DCAType type : {DCAType::None, DCAType::SingleOrTwoPhase, DCAType::FourPhase}) {
    spd->setDCAType(type);
    EXPECT_EQ(spd->getDCAType(), type);
    EXPECT_EQ(bytesOf(*spd)[13], 0x10 | static_cast<unsigned char>(type));
  }
  spd->setDCAType(DCAType::Reserved);  // ignored
  EXPECT_EQ(spd->getDCAType(), DCAType::FourPhase);
}

TEST(SpecFeatures, SampleFeatureBits)
{
  auto spd = loadSPD(sampleBytes("DDR5 XMP+EXPO.spd"));  // bytes 12-14 = 0x20 0x02 0x00
  EXPECT_TRUE(spd->isSPPRUndoLockSupported());
  EXPECT_FALSE(spd->isBL32Supported());
  EXPECT_FALSE(spd->isSPPRPerBank());
  EXPECT_EQ(spd->getDCAType(), DCAType::FourPhase);
  EXPECT_FALSE(spd->isPASRSupported());
  EXPECT_FALSE(spd->isPRACSupported());
}

// ---------------------------------------------------------------------------
// Bytes 194-213 and 240-243: support devices (Tables 93, 94, 110).
// ---------------------------------------------------------------------------

TEST(SpecDevices, SampleSPDHubAndPMIC)
{
  // Bytes 194-197 = 80 B3 80 12, 198-201 = 8A 8C 82 12.
  auto             spd = loadSPD(sampleBytes("DDR5 XMP+EXPO.spd"));
  const DeviceInfo hub = spd->getSupportDevice(SupportDevice::SPDHub);
  EXPECT_TRUE(hub.installed);
  EXPECT_EQ(hub.type, 0);
  EXPECT_EQ(spdHubTypeName(hub.type), "SPD5118");
  EXPECT_EQ(hub.manufacturer, 0xB380);
  EXPECT_EQ(hub.revision, 0x12);

  const DeviceInfo pmic = spd->getSupportDevice(SupportDevice::PMIC0);
  EXPECT_TRUE(pmic.installed);
  EXPECT_EQ(pmicTypeName(pmic.type), "PMIC5100");
  EXPECT_EQ(pmic.manufacturer, 0x8C8A);

  EXPECT_FALSE(spd->getSupportDevice(SupportDevice::PMIC1).installed);
  EXPECT_FALSE(spd->getSupportDevice(SupportDevice::PMIC2).installed);
  EXPECT_FALSE(spd->getSupportDevice(SupportDevice::ThermalSensors).installed);
  ASSERT_EQ(spd->getModuleDevices().size(), 1u);  // a UDIMM lists its (absent) clock driver
  EXPECT_FALSE(spd->getModuleDevices()[0].info.installed);
}

TEST(SpecDevices, ThermalSensorsHaveTwoInstalledBits)
{
  auto spd = emptySPD();
  spd->spdStruct.thermalSensor.deviceType = 0xC2;  // TS0 and TS1, TS5211
  const DeviceInfo ts = spd->getSupportDevice(SupportDevice::ThermalSensors);
  EXPECT_TRUE(ts.installed);
  EXPECT_TRUE(ts.secondInstalled);
  EXPECT_EQ(thermalSensorTypeName(ts.type), "TS5211");
}

TEST(SpecDevices, TypeNames)
{
  EXPECT_EQ(spdHubTypeName(1), "ESPD5216");
  EXPECT_EQ(spdHubTypeName(2), "");
  EXPECT_EQ(pmicTypeName(0), "PMIC5000");
  EXPECT_EQ(pmicTypeName(6), "PMIC5030");
  EXPECT_EQ(pmicTypeName(7), "");
  EXPECT_EQ(thermalSensorTypeName(1), "TS5110");
  EXPECT_EQ(thermalSensorTypeName(4), "");
  EXPECT_EQ(clockDriverTypeName(0), "DDR5CKD01");
  EXPECT_EQ(clockDriverTypeName(1), "");
}

TEST(SpecDevices, ClockDriver)
{
  auto           spd = moduleSPD(FormFactor::CUDIMM);
  unsigned char* b = bytesOf(*spd);
  b[240] = 0x86;
  b[241] = 0x32;
  b[242] = 0x80;  // installed, DDR5CKD01
  b[243] = 0x10;
  ASSERT_EQ(spd->getModuleDevices().size(), 1u);
  EXPECT_EQ(spd->getModuleDevices()[0].role, ModuleDeviceRole::ClockDriver);
  const DeviceInfo ckd = spd->getModuleDevices()[0].info;
  EXPECT_TRUE(ckd.installed);
  EXPECT_EQ(clockDriverTypeName(ckd.type), "DDR5CKD01");
  EXPECT_EQ(ckd.manufacturer, 0x3286);
  EXPECT_EQ(ckd.revision, 0x10);
}

// ---------------------------------------------------------------------------
// Byte 233: DIMM attributes (Table 100).
// ---------------------------------------------------------------------------

TEST(SpecByte233, Samples)
{
  auto withSpreader = loadSPD(sampleBytes("Sample DDR5 5600.spd"));  // 0x85
  EXPECT_EQ(withSpreader->getOperatingTemperatureRange(), OperatingTemperatureRange::XT);
  EXPECT_TRUE(withSpreader->hasHeatSpreader());
  EXPECT_EQ(withSpreader->getDRAMRows(), 1);

  auto without = loadSPD(sampleBytes("DDR5 XMP+EXPO.spd"));  // 0x81
  EXPECT_EQ(without->getOperatingTemperatureRange(), OperatingTemperatureRange::XT);
  EXPECT_FALSE(without->hasHeatSpreader());
  EXPECT_EQ(without->getDRAMRows(), 1);
}

TEST(SpecByte233, DRAMRowsUseSplitBits)
{
  // Rows code is bits [3, 1, 0]: 001 = 1, 010 = 2, 011 = 4, 100 = 3 rows.
  const struct {
    unsigned short rows;
    unsigned char  bits;
  } cases[] = {
      {1, 0x01},
      {2, 0x02},
      {4, 0x03},
      {3, 0x08}
  };
  for (const auto& testCase : cases) {
    auto spd = emptySPD();
    bytesOf(*spd)[233] = 0x84;  // XT, heat spreader: must survive
    spd->setDRAMRows(testCase.rows);
    EXPECT_EQ(bytesOf(*spd)[233], 0x84 | testCase.bits) << testCase.rows << " rows";
    EXPECT_EQ(spd->getDRAMRows(), testCase.rows);
  }
  auto spd = emptySPD();
  for (unsigned char reserved : {0x00, 0x09, 0x0A, 0x0B}) {
    bytesOf(*spd)[233] = reserved;
    EXPECT_EQ(spd->getDRAMRows(), 0) << std::hex << int(reserved);
  }
  spd->setDRAMRows(5);  // no encoding: ignored
  EXPECT_EQ(bytesOf(*spd)[233], 0x0B);
}

TEST(SpecByte233, TemperatureRange)
{
  auto spd = emptySPD();
  bytesOf(*spd)[233] = 0x05;
  spd->setOperatingTemperatureRange(OperatingTemperatureRange::ET);
  EXPECT_EQ(bytesOf(*spd)[233], 0x55);
  EXPECT_EQ(spd->getOperatingTemperatureRange(), OperatingTemperatureRange::ET);
  bytesOf(*spd)[233] = 0x90;  // code 9 is reserved
  EXPECT_EQ(spd->getOperatingTemperatureRange(), OperatingTemperatureRange::Reserved);
}

// ---------------------------------------------------------------------------
// Bytes 244-246: CUDIMM/CSODIMM clock driver outputs (Tables 111-113).
// ---------------------------------------------------------------------------

TEST(SpecClockDriver, OutputEnableBits)
{
  // Byte 244 bits 4-7: QCK0_A, QCK1_A, QCK0_B, QCK1_B; a set bit disables.
  const QCKOutput outputs[] = {QCKOutput::QCK0_A, QCKOutput::QCK1_A, QCKOutput::QCK0_B, QCKOutput::QCK1_B};
  for (int outputIndex = 0; outputIndex < 4; outputIndex++) {
    auto spd = moduleSPD(FormFactor::CUDIMM);
    EXPECT_TRUE(spd->clockDriverSettings(0).isQCKOutputEnabled(outputs[outputIndex]));
    spd->clockDriverSettings(0).setQCKOutputEnabled(outputs[outputIndex], false);
    EXPECT_EQ(bytesOf(*spd)[244], 1 << (4 + outputIndex));
    EXPECT_FALSE(spd->clockDriverSettings(0).isQCKOutputEnabled(outputs[outputIndex]));
    spd->clockDriverSettings(0).setQCKOutputEnabled(outputs[outputIndex], true);
    EXPECT_EQ(bytesOf(*spd)[244], 0);
  }
}

TEST(SpecClockDriver, DriveStrengthPerOutput)
{
  // Byte 245: bits 1-0 QCK0_A, 3-2 QCK1_A, 5-4 QCK0_B, 7-6 QCK1_B.
  auto spd = moduleSPD(FormFactor::CSODIMM);
  spd->clockDriverSettings(0).setQCKDriveStrength(QCKOutput::QCK0_A, QCKDriveStrength::Moderate);
  spd->clockDriverSettings(0).setQCKDriveStrength(QCKOutput::QCK1_A, QCKDriveStrength::Strong);
  spd->clockDriverSettings(0).setQCKDriveStrength(QCKOutput::QCK0_B, QCKDriveStrength::Weak);
  spd->clockDriverSettings(0).setQCKDriveStrength(QCKOutput::QCK1_B, QCKDriveStrength::Light);
  EXPECT_EQ(bytesOf(*spd)[245], 0b00'11'10'01);
  EXPECT_EQ(spd->clockDriverSettings(0).getQCKDriveStrength(QCKOutput::QCK1_A), QCKDriveStrength::Strong);
  EXPECT_EQ(spd->clockDriverSettings(0).getQCKDriveStrength(QCKOutput::QCK0_B), QCKDriveStrength::Weak);
}

TEST(SpecClockDriver, SlewRatePerChannel)
{
  // Byte 246: bits 1-0 channel A, bits 5-4 channel B; codes 2-3 reserved.
  auto spd = moduleSPD(FormFactor::CUDIMM);
  spd->clockDriverSettings(0).setQCKSlewRate(false, QCKSlewRate::Fast);
  EXPECT_EQ(bytesOf(*spd)[246], 0x01);
  spd->clockDriverSettings(0).setQCKSlewRate(true, QCKSlewRate::Fast);
  EXPECT_EQ(bytesOf(*spd)[246], 0x11);
  spd->clockDriverSettings(0).setQCKSlewRate(false, QCKSlewRate::Moderate);
  EXPECT_EQ(bytesOf(*spd)[246], 0x10);
  EXPECT_EQ(spd->clockDriverSettings(0).getQCKSlewRate(true), QCKSlewRate::Fast);
  bytesOf(*spd)[246] = 0x02;
  EXPECT_EQ(spd->clockDriverSettings(0).getQCKSlewRate(false), QCKSlewRate::Reserved);
  spd->clockDriverSettings(0).setQCKSlewRate(false, QCKSlewRate::Reserved);  // ignored
  EXPECT_EQ(bytesOf(*spd)[246], 0x02);
}

// ---------------------------------------------------------------------------
// Section 4 overlay schemas: bytes 240-447 only hold clock driver settings on
// CUDIMM/CSODIMM, so other module types keep their own annex bytes intact.
// ---------------------------------------------------------------------------

TEST(SpecModuleAnnex, UnbufferedTypesUseAnnexA2)
{
  for (const FormFactor formFactor : {FormFactor::UDIMM, FormFactor::SODIMM, FormFactor::CUDIMM, FormFactor::CSODIMM}) {
    EXPECT_TRUE(moduleSPD(formFactor)->usesUnbufferedAnnex());
  }
}

TEST(SpecModuleAnnex, RegisteredAndOtherTypesDoNotUseAnnexA2)
{
  for (const FormFactor formFactor :
       {FormFactor::RDIMM, FormFactor::LRDIMM, FormFactor::MRDIMM, FormFactor::DDIMM, FormFactor::CAMM2, FormFactor::Solder_down, FormFactor::Reserved}) {
    EXPECT_FALSE(moduleSPD(formFactor)->usesUnbufferedAnnex());
  }
}

TEST(SpecModuleAnnex, OnlyClockedUnbufferedTypesHaveClockDriver)
{
  EXPECT_TRUE(moduleSPD(FormFactor::CUDIMM)->hasClockDriver());
  EXPECT_TRUE(moduleSPD(FormFactor::CSODIMM)->hasClockDriver());
  EXPECT_FALSE(moduleSPD(FormFactor::UDIMM)->hasClockDriver());
  EXPECT_FALSE(moduleSPD(FormFactor::RDIMM)->hasClockDriver());
}

TEST(SpecModuleAnnex, HybridCUDIMMUsesHybridAnnex)
{
  auto spd = moduleSPD(FormFactor::CUDIMM);
  spd->setHybridMedia(HybridMedia::NVDIMM_N);
  EXPECT_FALSE(spd->usesUnbufferedAnnex());
  EXPECT_FALSE(spd->hasClockDriver());
}

TEST(SpecModuleAnnex, RDIMMRegisterIsNotReportedAsClockDriver)
{
  auto spd = rdimmWithRegisterBytes();
  bytesOf(*spd)[242] = 0x80;  // RCD device type, installed
  for (const ModuleDevice& device : spd->getModuleDevices()) {
    EXPECT_NE(device.role, ModuleDeviceRole::ClockDriver);
  }
}

TEST(SpecModuleAnnex, QCKSettersThrowOnRDIMM)
{
  auto spd = rdimmWithRegisterBytes();
  EXPECT_THROW(spd->clockDriverSettings(0).setQCKOutputEnabled(QCKOutput::QCK0_A, false), std::logic_error);
  EXPECT_THROW(spd->clockDriverSettings(0).setQCKDriveStrength(QCKOutput::QCK1_B, QCKDriveStrength::Strong), std::logic_error);
  EXPECT_THROW(spd->clockDriverSettings(0).setQCKSlewRate(true, QCKSlewRate::Fast), std::logic_error);
}

TEST(SpecModuleAnnex, RejectedQCKWritesLeaveRDIMMBytesUnchanged)
{
  auto                             spd = rdimmWithRegisterBytes();
  const std::vector<unsigned char> before = moduleSpecificBytes(*spd);
  EXPECT_ANY_THROW(spd->clockDriverSettings(0).setQCKOutputEnabled(QCKOutput::QCK0_A, false));
  EXPECT_ANY_THROW(spd->clockDriverSettings(0).setQCKDriveStrength(QCKOutput::QCK0_A, QCKDriveStrength::Weak));
  EXPECT_ANY_THROW(spd->clockDriverSettings(0).setQCKSlewRate(false, QCKSlewRate::Fast));
  EXPECT_EQ(moduleSpecificBytes(*spd), before);
}

TEST(SpecModuleAnnex, QCKSettersThrowOnPlainUDIMM)
{
  auto spd = moduleSPD(FormFactor::UDIMM);
  EXPECT_THROW(spd->clockDriverSettings(0).setQCKDriveStrength(QCKOutput::QCK0_A, QCKDriveStrength::Moderate), std::logic_error);
}

TEST(SpecModuleAnnex, RDIMMBytesSurviveSaveAndReload)
{
  auto                             spd = rdimmWithRegisterBytes();
  const std::vector<unsigned char> before = moduleSpecificBytes(*spd);
  SPDLoadError                     error = SPDLoadError::None;
  bytesOf(*spd)[2] = 0x12;  // DDR5, so the bytes load back
  const auto reloaded = DDR5SPD::fromBytes(spd->getBytes(), error);
  ASSERT_NE(reloaded, nullptr);
  EXPECT_EQ(moduleSpecificBytes(*reloaded), before);
}

// ---------------------------------------------------------------------------
// Section 8.1.20: parameters of 0 ps aren't rounded to 1 clock.
// ---------------------------------------------------------------------------

TEST(SpecRounding, ZeroTimeIsZeroTicks)
{
  EXPECT_EQ(utilities::TimeToTicksDDR5(0, 357), 0);
  EXPECT_EQ(utilities::TicksToTimeDDR5(0, 357), 0);
  EXPECT_EQ(utilities::TicksToNanosecondsDDR5(0, 357), 0);

  auto spd = loadSPD(sampleBytes("Sample DDR5 5600.spd"));  // tCCD_M is 0 ps
  EXPECT_EQ(spd->gettCCD_M(), 0);
  EXPECT_EQ(ticksOf(*spd, {&DDR5SPD::gettCCD_M, &DDR5SPD::settCCD_M}), 0);
  EXPECT_EQ(ticksOf(*spd, {&DDR5SPD::gettRFC1_dlr, &DDR5SPD::settRFC1_dlr, TimeUnit::Nanoseconds}), 0);
}

TEST(SpecRounding, OnePicosecondIsOneTick)
{
  EXPECT_EQ(utilities::TimeToTicksDDR5(1, 357), 1);
  EXPECT_EQ(utilities::TicksToTimeDDR5(1, 357), 1);
}

// ---------------------------------------------------------------------------
// Section 21: BIOS error logs in the end-user bytes 640-1023.
// ---------------------------------------------------------------------------

// Writes an error log at byte offset n with the spec's example timestamp
// (March 16, 2025 20:15:44 = 0x14 0xE1 0x43 0xEC, Table 173).
void writeErrorLog(DDR5SPD& spd, size_t n, unsigned char header = 0x01) {
  unsigned char* b = bytesOf(spd);
  std::memcpy(b + n, "_FL_", 4);
  b[n + 4] = header;
  const unsigned char timestamp[] = {0x14, 0xE1, 0x43, 0xEC};
  std::memcpy(b + n + 14, timestamp, 4);
}

TEST(SpecErrorLogs, FindsValidLogs)
{
  auto spd = emptySPD();
  writeErrorLog(*spd, 700);
  writeErrorLog(*spd, 1000);  // last position a 24-byte log fits
  EXPECT_EQ(spd->findErrorLogs(), (std::vector<size_t>{700, 1000}));
}

TEST(SpecErrorLogs, IgnoresInvalidLogs)
{
  auto spd = emptySPD();
  writeErrorLog(*spd, 600);        // before the end-user section
  writeErrorLog(*spd, 700, 0x40);  // error log type 01 is reserved
  writeErrorLog(*spd, 760, 0x21);  // header bit 5 is reserved
  writeErrorLog(*spd, 1001);       // would run past byte 1023
  writeErrorLog(*spd, 820);
  bytesOf(*spd)[820 + 14] = 0x13;  // month 15
  writeErrorLog(*spd, 880);
  bytesOf(*spd)[880 + 15] &= 0xC1;  // day 0
  EXPECT_TRUE(spd->findErrorLogs().empty());
}

TEST(SpecErrorLogs, SamplesHaveNone)
{
  for (const char* name : {"Sample DDR5 5600.spd", "Sample DDR5 5600 - XMP Only.spd", "Sample DDR5 5600 - EXPO XMP Hybrid.spd", "DDR5 XMP+EXPO.spd"}) {
    EXPECT_TRUE(loadSPD(sampleBytes(name))->findErrorLogs().empty()) << name;
  }
}

}  // namespace
