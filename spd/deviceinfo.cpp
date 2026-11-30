#include "deviceinfo.h"

#include <bit>
#include <vector>

#include "bitfield.h"
#include "utilities.h"

namespace {

std::string typeName(const std::vector<std::string>& names, unsigned char type) {
  return type < names.size() ? names[type] : "";
}

}  // namespace

std::string revisionToString(unsigned char revision) {
  return std::to_string(revision >> 4) + "." + std::to_string(revision & 0xF);
}

DeviceInfo deviceInfo(const ddr5_structs::AuxDevice& device) {
  return {utilities::GetBit(device.deviceType, 7), utilities::GetBit(device.deviceType, 6), bitfield::bits(device.deviceType, 0, 4), device.manufacturer,
          device.revision};
}

void storeDeviceInfo(const DeviceInfo& info, ddr5_structs::AuxDevice& device) {
  if (info.manufacturer != device.manufacturer) {
    device.manufacturer = withJEP106Parity(info.manufacturer);
  }
  bitfield::setBits(device.deviceType, 7, 1, info.installed);
  bitfield::setBits(device.deviceType, 6, 1, info.secondInstalled);
  bitfield::setBits(device.deviceType, 0, 4, info.type);
  device.revision = info.revision;
}

unsigned short withJEP106Parity(const unsigned short id) {
  const unsigned char continuation = id & 0x7F;
  const unsigned char parity = std::popcount(continuation) % 2 == 0 ? 0x80 : 0x00;
  return static_cast<unsigned short>((id & 0xFF00) | parity | continuation);
}

std::string spdHubTypeName(unsigned char type) {
  return typeName({"SPD5118", "ESPD5216"}, type);
}

std::string pmicTypeName(unsigned char type) {
  return typeName({"PMIC5000", "PMIC5010", "PMIC5100", "PMIC5020", "PMIC5120", "PMIC5200", "PMIC5030"}, type);
}

std::string thermalSensorTypeName(unsigned char type) {
  return typeName({"TS5111", "TS5110", "TS5211", "TS5210"}, type);
}

std::string clockDriverTypeName(unsigned char type) {
  return typeName({"DDR5CKD01"}, type);
}

// Annex A.3 Table 116.
std::string registeringClockDriverTypeName(unsigned char type) {
  return typeName({"DDR5RCD01", "DDR5RCD02", "DDR5RCD03", "DDR5RCD04", "DDR5RCD05", "DDR5RCD06"}, type);
}

std::string dataBufferTypeName(unsigned char type) {
  return typeName({"DDR5DB01", "DDR5DB02"}, type);
}

// Annex A.4 Table 129.
std::string multiplexRegisteringClockDriverTypeName(unsigned char type) {
  return typeName({"DDR5MRCD01", "DDR5MRCD02", "DDR5MRCD03"}, type);
}

std::string multiplexDataBufferTypeName(unsigned char type) {
  return typeName({"DDR5MDB01", "DDR5MDB02", "DDR5MDB03"}, type);
}

// Annex A.5 Table 142.
std::string differentialMemoryBufferTypeName(unsigned char type) {
  return typeName({"DMB501"}, type);
}

std::string supportDeviceTypeName(const SupportDevice device, unsigned char type) {
  switch (device) {
    case SupportDevice::SPDHub:
      return spdHubTypeName(type);
    case SupportDevice::ThermalSensors:
      return thermalSensorTypeName(type);
    default:
      return pmicTypeName(type);
  }
}

std::string moduleDeviceTypeName(const ModuleDeviceRole role, unsigned char type) {
  using TypeName = std::string (*)(unsigned char);
  // Indexed by ModuleDeviceRole.
  static const TypeName names[] = {clockDriverTypeName,         clockDriverTypeName,
                                   clockDriverTypeName,         registeringClockDriverTypeName,
                                   dataBufferTypeName,          multiplexRegisteringClockDriverTypeName,
                                   multiplexDataBufferTypeName, differentialMemoryBufferTypeName};
  return names[static_cast<size_t>(role)](type);
}
