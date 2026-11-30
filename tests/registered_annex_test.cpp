// Tests for the RDIMM/LRDIMM module specific bytes 240-256 (JESD400-5D Annex
// A.3, Tables 115-125) and when they are available.

#include <gtest/gtest.h>

#include <stdexcept>

#include "ddr5spd.h"
#include "test_helpers.h"

using namespace ddr5_structs;
using namespace test_helpers;

namespace {

std::unique_ptr<DDR5SPD> moduleOfType(FormFactor formFactor) {
  auto spd = emptySPD();
  spd->setFormFactor(formFactor);
  return spd;
}

TEST(RegisteredAnnex, RDIMMAndLRDIMMAreRegistered)
{
  EXPECT_TRUE(moduleOfType(FormFactor::RDIMM)->isRegistered());
  EXPECT_TRUE(moduleOfType(FormFactor::LRDIMM)->isRegistered());
}

TEST(RegisteredAnnex, OtherTypesAreNotRegistered)
{
  for (const FormFactor formFactor : {FormFactor::UDIMM, FormFactor::CUDIMM, FormFactor::MRDIMM, FormFactor::DDIMM, FormFactor::CAMM2}) {
    EXPECT_FALSE(moduleOfType(formFactor)->isRegistered());
  }
}

TEST(RegisteredAnnex, HybridRDIMMUsesNVDIMMAnnex)
{
  auto spd = moduleOfType(FormFactor::RDIMM);
  spd->setHybridMedia(HybridMedia::NVDIMM_P);
  EXPECT_EQ(spd->getModuleAnnex(), ModuleAnnex::NVDIMM_P);
}

TEST(RegisteredAnnex, ThrowsForUnbufferedModule)
{
  auto spd = moduleOfType(FormFactor::CUDIMM);
  EXPECT_THROW(spd->registeredAnnex(), std::logic_error);
}

TEST(RegisteredAnnex, ReadsDevices)
{
  auto           spd = moduleOfType(FormFactor::LRDIMM);
  unsigned char* b = bytesOf(*spd);
  b[240] = 0x80;
  b[241] = 0xCE;
  b[242] = 0x82;  // installed, DDR5RCD03
  b[243] = 0x11;
  b[246] = 0x81;  // installed, DDR5DB02
  const std::vector<ModuleDevice> devices = spd->getModuleDevices();
  ASSERT_EQ(devices.size(), 2u);
  EXPECT_EQ(devices[0].role, ModuleDeviceRole::RegisteringClockDriver);
  EXPECT_EQ(devices[0].typeName, "DDR5RCD03");
  EXPECT_EQ(devices[0].info.manufacturer, 0xCE80);
  EXPECT_EQ(devices[1].typeName, "DDR5DB02");
}

TEST(RegisteredAnnex, ClockOutputDisableBits)
{
  // Table 117: bits 0-3 QACK-QDCK, bit 5 BCK; a set bit disables.
  auto spd = moduleOfType(FormFactor::RDIMM);
  spd->registeredAnnex().setClockOutputEnabled(RCDClockOutput::QCCK, false);
  spd->registeredAnnex().setClockOutputEnabled(RCDClockOutput::BCK, false);
  EXPECT_EQ(bytesOf(*spd)[248], 0x24);
}

TEST(RegisteredAnnex, OutputEnableBits)
{
  // Table 118: RDIMMs disable the data buffer control outputs (bit 3).
  auto spd = moduleOfType(FormFactor::RDIMM);
  spd->registeredAnnex().setOutputEnabled(RCDOutput::DataBufferControl, false);
  spd->registeredAnnex().setOutputEnabled(RCDOutput::QBCS, false);
  EXPECT_EQ(bytesOf(*spd)[249], 0x48);
  EXPECT_FALSE(spd->registeredAnnex().isOutputEnabled(RCDOutput::QBCS));
}

TEST(RegisteredAnnex, DriveStrengthFields)
{
  auto spd = moduleOfType(FormFactor::LRDIMM);
  spd->registeredAnnex().setDriveStrength(RCDDriver::QDCK, RCDDriveStrength::Strong);
  spd->registeredAnnex().setDriveStrength(RCDDriver::QACK, RCDDriveStrength::Moderate);
  spd->registeredAnnex().setDriveStrength(RCDDriver::ChipSelect, RCDDriveStrength::Strong);
  spd->registeredAnnex().setDriveStrength(RCDDriver::AddressCommand, RCDDriveStrength::Moderate);
  spd->registeredAnnex().setDriveStrength(RCDDriver::BCK, RCDDriveStrength::Moderate);
  spd->registeredAnnex().setDriveStrength(RCDDriver::BCOMAndBCS, RCDDriveStrength::Strong);
  const unsigned char* b = bytesOf(*spd);
  EXPECT_EQ(b[250], 0x81);  // Table 119
  EXPECT_EQ(b[252], 0x21);  // Table 121
  EXPECT_EQ(b[253], 0x0A);  // Table 122
}

TEST(RegisteredAnnex, SlewRateFields)
{
  auto spd = moduleOfType(FormFactor::LRDIMM);
  spd->registeredAnnex().setSlewRate(RCDSlewOutput::QCK, RCDSlewRate::Fast);
  spd->registeredAnnex().setSlewRate(RCDSlewOutput::QCS, RCDSlewRate::Slow);
  spd->registeredAnnex().setSlewRate(RCDSlewOutput::BCK, RCDSlewRate::Fast);
  EXPECT_EQ(bytesOf(*spd)[254], 0x21);  // Table 123
  EXPECT_EQ(bytesOf(*spd)[255], 0x04);  // Table 124
}

TEST(RegisteredAnnex, ReservedValuesAreIgnored)
{
  auto spd = moduleOfType(FormFactor::RDIMM);
  spd->registeredAnnex().setDriveStrength(RCDDriver::QBCK, RCDDriveStrength::Reserved);
  spd->registeredAnnex().setSlewRate(RCDSlewOutput::QCA, RCDSlewRate::Reserved);
  EXPECT_EQ(bytesOf(*spd)[250] | bytesOf(*spd)[254], 0);
}

TEST(RegisteredAnnex, DQSRttPark)
{
  auto spd = moduleOfType(FormFactor::LRDIMM);
  bytesOf(*spd)[256] = 0xF8;  // reserved bits survive
  spd->registeredAnnex().setDQSRttPark(DQSRttPark::RZQ_5);
  EXPECT_EQ(bytesOf(*spd)[256], 0xFD);  // Table 125
}

TEST(RegisteredAnnex, ConstAccessReadsTheSameBytes)
{
  auto spd = moduleOfType(FormFactor::RDIMM);
  spd->registeredAnnex().setDQSRttPark(DQSRttPark::RZQ_2);
  const DDR5SPD& view = *spd;
  EXPECT_EQ(view.registeredAnnex().getDQSRttPark(), DQSRttPark::RZQ_2);
}

}  // namespace
