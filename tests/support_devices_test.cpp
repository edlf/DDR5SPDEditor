// Tests for editing the support device bytes 194-213 and the module devices
// in bytes 240-247 (JESD400-5D Tables 93-95 and the annexes' device tables).

#include <gtest/gtest.h>

#include <stdexcept>

#include "ddr5spd.h"
#include "test_helpers.h"

using namespace ddr5_structs;
using namespace test_helpers;

namespace {

TEST(SupportDevices, SetterWritesTheFourDeviceBytes)
{
  auto spd = emptySPD();
  spd->setSupportDevice(SupportDevice::PMIC1, {true, false, 2, 0x8A00, 0x12});  // PMIC5100 rev 1.2
  const unsigned char* b = bytesOf(*spd);
  EXPECT_EQ(b[202], 0x80);  // bank 1 with its parity bit
  EXPECT_EQ(b[203], 0x8A);
  EXPECT_EQ(b[204], 0x82);
  EXPECT_EQ(b[205], 0x12);
}

TEST(SupportDevices, EachSlotUsesItsOwnBytes)
{
  const size_t firstByte[] = {194, 198, 202, 206, 210};
  for (const SupportDevice device : {SupportDevice::SPDHub, SupportDevice::PMIC0, SupportDevice::PMIC1, SupportDevice::PMIC2, SupportDevice::ThermalSensors}) {
    auto spd = emptySPD();
    spd->setSupportDevice(device, {true, false, 1, 0, 0});
    EXPECT_EQ(bytesOf(*spd)[firstByte[static_cast<size_t>(device)] + 2], 0x81) << static_cast<int>(device);
  }
}

TEST(SupportDevices, ThermalSensorHasTwoInstalledBits)
{
  auto spd = emptySPD();
  spd->setSupportDevice(SupportDevice::ThermalSensors, {false, true, 0, 0, 0});
  EXPECT_EQ(bytesOf(*spd)[212], 0x40);
}

TEST(SupportDevices, ReservedTypeBitsSurvive)
{
  auto spd = emptySPD();
  bytesOf(*spd)[196] = 0x30;
  spd->setSupportDevice(SupportDevice::SPDHub, {true, false, 1, 0, 0});
  EXPECT_EQ(bytesOf(*spd)[196], 0xB1);
}

TEST(SupportDevices, EditingAnotherFieldKeepsTheIDBytes)
{
  auto                             spd = loadSample("Sample DDR5 5600.spd");
  const DeviceInfo                 hub = spd->getSupportDevice(SupportDevice::SPDHub);
  const std::vector<unsigned char> before(bytesOf(*spd) + 194, bytesOf(*spd) + 198);
  spd->setSupportDevice(SupportDevice::SPDHub, hub);
  EXPECT_EQ(std::vector<unsigned char>(bytesOf(*spd) + 194, bytesOf(*spd) + 198), before);
}

TEST(ModuleDevices, SetterFollowsListOrder)
{
  auto spd = emptySPD();
  spd->setFormFactor(FormFactor::LRDIMM);
  spd->setModuleDevice(1, {true, false, 1, 0xCE00, 0x20});  // data buffer, DDR5DB02
  const unsigned char* b = bytesOf(*spd);
  EXPECT_EQ(b[244], 0x80);
  EXPECT_EQ(b[245], 0xCE);
  EXPECT_EQ(b[246], 0x81);
  EXPECT_EQ(spd->getModuleDevices()[1].typeName, "DDR5DB02");
}

TEST(ModuleDevices, CAMM2SecondClockDriverIsBytes244To247)
{
  auto spd = emptySPD();
  spd->setFormFactor(FormFactor::CAMM2);
  spd->setModuleDevice(1, {true, false, 0, 0, 0x11});
  EXPECT_EQ(bytesOf(*spd)[246], 0x80);
  EXPECT_EQ(bytesOf(*spd)[247], 0x11);
}

TEST(ModuleDevices, IndexPastListThrows)
{
  auto spd = emptySPD();
  spd->setFormFactor(FormFactor::CUDIMM);
  EXPECT_THROW(spd->setModuleDevice(1, {}), std::out_of_range);
}

TEST(ModuleDevices, TypeNamesFollowRole)
{
  EXPECT_EQ(moduleDeviceTypeName(ModuleDeviceRole::RegisteringClockDriver, 5), "DDR5RCD06");
  EXPECT_EQ(moduleDeviceTypeName(ModuleDeviceRole::MultiplexDataBuffer, 0), "DDR5MDB01");
  EXPECT_EQ(moduleDeviceTypeName(ModuleDeviceRole::DifferentialMemoryBuffer, 1), "");
  EXPECT_EQ(supportDeviceTypeName(SupportDevice::PMIC2, 6), "PMIC5030");
}

}  // namespace
