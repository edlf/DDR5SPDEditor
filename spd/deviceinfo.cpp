#include "deviceinfo.h"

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
