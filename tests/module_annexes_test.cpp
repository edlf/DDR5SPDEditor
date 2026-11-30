// Tests for the module-specific bytes of CAMM2 (JESD400-5D Annex A.8),
// MRDIMM (A.4) and DDIMM (A.5) modules, and the devices each annex lists.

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

TEST(ClockDrivers, CountPerModuleType)
{
  EXPECT_EQ(moduleOfType(FormFactor::CUDIMM)->getClockDriverCount(), 1u);
  EXPECT_EQ(moduleOfType(FormFactor::CAMM2)->getClockDriverCount(), 2u);
  EXPECT_EQ(moduleOfType(FormFactor::UDIMM)->getClockDriverCount(), 0u);
  EXPECT_EQ(moduleOfType(FormFactor::MRDIMM)->getClockDriverCount(), 0u);
}

TEST(ClockDrivers, IndexPastCountThrows)
{
  auto spd = moduleOfType(FormFactor::CUDIMM);
  EXPECT_THROW(spd->clockDriverSettings(1), std::logic_error);
}

TEST(CAMM2, ClockDriversUseBytes256To261)
{
  // Tables 159-164: driver 0 at 256-258, driver 1 at 259-261.
  auto spd = moduleOfType(FormFactor::CAMM2);
  spd->clockDriverSettings(0).setQCKOutputEnabled(QCKOutput::QCK1_B, false);
  spd->clockDriverSettings(1).setQCKDriveStrength(QCKOutput::QCK0_B, QCKDriveStrength::Weak);
  spd->clockDriverSettings(1).setQCKSlewRate(false, QCKSlewRate::Fast);
  const unsigned char* b = bytesOf(*spd);
  EXPECT_EQ(b[256], 0x80);
  EXPECT_EQ(b[260], 0x30);
  EXPECT_EQ(b[261], 0x01);
  EXPECT_EQ(b[244] | b[245] | b[246], 0);  // CUDIMM's bytes are reserved on CAMM2
}

TEST(CAMM2, HostSetConfigurationBitsSurvive)
{
  auto spd = moduleOfType(FormFactor::CAMM2);
  bytesOf(*spd)[259] = 0x0F;  // RW00 ICT and PLL mode, set by the host
  spd->clockDriverSettings(1).setQCKOutputEnabled(QCKOutput::QCK0_A, false);
  EXPECT_EQ(bytesOf(*spd)[259], 0x1F);
}

TEST(CAMM2, ListsTwoClockDrivers)
{
  auto spd = moduleOfType(FormFactor::CAMM2);
  bytesOf(*spd)[246] = 0x80;  // clock driver 1 installed, DDR5CKD01
  const std::vector<ModuleDevice> devices = spd->getModuleDevices();
  ASSERT_EQ(devices.size(), 2u);
  EXPECT_EQ(devices[0].role, ModuleDeviceRole::ClockDriver0);
  EXPECT_FALSE(devices[0].info.installed);
  EXPECT_EQ(devices[1].role, ModuleDeviceRole::ClockDriver1);
  EXPECT_EQ(devices[1].typeName, "DDR5CKD01");
}

TEST(MRDIMM, HasRegisteringClockDriverButIsNotRegistered)
{
  auto spd = moduleOfType(FormFactor::MRDIMM);
  EXPECT_TRUE(spd->hasRegisteringClockDriver());
  EXPECT_FALSE(spd->isRegistered());
  EXPECT_THROW(spd->registeredAnnex(), std::logic_error);
}

TEST(MRDIMM, SharesRDIMMControlWordLayout)
{
  auto spd = moduleOfType(FormFactor::MRDIMM);
  spd->rcdControlWords().setDriveStrength(RCDDriver::QDCK, RCDDriveStrength::Strong);
  spd->rcdControlWords().setClockOutputEnabled(RCDClockOutput::BCK, false);
  EXPECT_EQ(bytesOf(*spd)[250], 0x80);  // Table 132
  EXPECT_EQ(bytesOf(*spd)[248], 0x20);  // Table 130
}

TEST(MRDIMM, DCS1InputIsRW09Bit7)
{
  auto spd = moduleOfType(FormFactor::MRDIMM);
  spd->multiplexedRankAnnex().setDCS1InputEnabled(false);
  EXPECT_EQ(bytesOf(*spd)[249], 0x80);  // Table 131
}

TEST(MRDIMM, ChipSelect1OutputIsRW0CBits7To6)
{
  auto spd = moduleOfType(FormFactor::MRDIMM);
  spd->rcdControlWords().setDriveStrength(RCDDriver::AddressCommand, RCDDriveStrength::Moderate);
  spd->multiplexedRankAnnex().setChipSelect1Output(ChipSelect1Output::DrivenLow);
  EXPECT_EQ(bytesOf(*spd)[252], 0x81);  // Table 134
}

TEST(MRDIMM, ReservedChipSelect1OutputIsIgnored)
{
  auto spd = moduleOfType(FormFactor::MRDIMM);
  spd->multiplexedRankAnnex().setChipSelect1Output(ChipSelect1Output::Reserved);
  EXPECT_EQ(bytesOf(*spd)[252], 0x00);
}

TEST(MRDIMM, MultiplexDataBufferBytes256And257)
{
  auto spd = moduleOfType(FormFactor::MRDIMM);
  spd->multiplexedRankAnnex().setDutyCycleAdjusterConfiguration(1);
  spd->multiplexedRankAnnex().setDRAMInterfaceReceiver(DRAMInterfaceReceiver::Matched);
  EXPECT_EQ(bytesOf(*spd)[256], 0x01);  // Table 138
  EXPECT_EQ(bytesOf(*spd)[257], 0x01);  // Table 139
}

TEST(MRDIMM, ListsMultiplexDevices)
{
  auto spd = moduleOfType(FormFactor::MRDIMM);
  bytesOf(*spd)[242] = 0x82;  // installed, DDR5MRCD03
  bytesOf(*spd)[246] = 0x81;  // installed, DDR5MDB02
  const std::vector<ModuleDevice> devices = spd->getModuleDevices();
  ASSERT_EQ(devices.size(), 2u);
  EXPECT_EQ(devices[0].role, ModuleDeviceRole::MultiplexRegisteringClockDriver);
  EXPECT_EQ(devices[0].typeName, "DDR5MRCD03");
  EXPECT_EQ(devices[1].typeName, "DDR5MDB02");
}

TEST(DDIMM, ListsDifferentialMemoryBuffer)
{
  auto           spd = moduleOfType(FormFactor::DDIMM);
  unsigned char* b = bytesOf(*spd);
  b[240] = 0x80;
  b[241] = 0x2C;
  b[242] = 0x80;  // installed, DMB501 (Table 142)
  b[243] = 0x10;
  const std::vector<ModuleDevice> devices = spd->getModuleDevices();
  ASSERT_EQ(devices.size(), 1u);
  EXPECT_EQ(devices[0].role, ModuleDeviceRole::DifferentialMemoryBuffer);
  EXPECT_EQ(devices[0].typeName, "DMB501");
  EXPECT_EQ(devices[0].info.manufacturer, 0x2C80);
}

TEST(ModuleDevices, NoneForSolderDown)
{ EXPECT_TRUE(moduleOfType(FormFactor::Solder_down)->getModuleDevices().empty()); }

}  // namespace
