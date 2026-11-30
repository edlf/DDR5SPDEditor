#ifndef DEVICEINFO_H
#define DEVICEINFO_H

#include <string>

#include "ddr5spd_structs.h"

// "1.4" for 0x14; revisions are coded as major.minor nibbles.
std::string revisionToString(unsigned char revision);

// A support device listed in bytes 194-213 (SPD hub, PMICs, thermal sensors)
// or 240-247 (clock drivers, registering clock drivers, data buffers).
struct DeviceInfo {
  bool           installed;        // device type bit 7 (thermal sensors: TS0)
  bool           secondInstalled;  // thermal sensors only: TS1 (bit 6)
  unsigned char  type;             // device type bits 3-0
  unsigned short manufacturer;     // JEP106 ID code
  unsigned char  revision;         // BCD major.minor, e.g. 0x32 = 3.2
};

DeviceInfo deviceInfo(const ddr5_structs::AuxDevice&);
// Writes info into the four device bytes. Bits 5-4 of the device type are
// reserved and kept; bit 6 is TS1 for thermal sensors and is written as given.
// A changed manufacturer ID gets its parity bit; an unchanged one is kept as
// it is, so editing another field never changes the ID bytes.
void storeDeviceInfo(const DeviceInfo& info, ddr5_structs::AuxDevice&);

// A JEP106 ID in SPD byte order (low byte: continuation count, high byte:
// code) with bit 7 of the continuation count set so that byte has an odd
// number of set bits (JESD400-5D Table 165).
unsigned short withJEP106Parity(const unsigned short id);

// Part names for the device type codes, or "" for a reserved code.
std::string spdHubTypeName(unsigned char type);
std::string pmicTypeName(unsigned char type);
std::string thermalSensorTypeName(unsigned char type);
std::string clockDriverTypeName(unsigned char type);
std::string registeringClockDriverTypeName(unsigned char type);
std::string dataBufferTypeName(unsigned char type);
std::string multiplexRegisteringClockDriverTypeName(unsigned char type);
std::string multiplexDataBufferTypeName(unsigned char type);
std::string differentialMemoryBufferTypeName(unsigned char type);

// The common support devices in bytes 194-213.
enum class SupportDevice : unsigned char { SPDHub, PMIC0, PMIC1, PMIC2, ThermalSensors };

// What a device in the module-specific bytes 240-247 is.
enum class ModuleDeviceRole : unsigned char {
  ClockDriver,  // CUDIMM, CSODIMM
  ClockDriver0,
  ClockDriver1,  // CAMM2
  RegisteringClockDriver,
  DataBuffer,  // RDIMM, LRDIMM
  MultiplexRegisteringClockDriver,
  MultiplexDataBuffer,      // MRDIMM
  DifferentialMemoryBuffer  // DDIMM
};

struct ModuleDevice {
  ModuleDeviceRole role;
  DeviceInfo       info;
  std::string      typeName;  // "" for a reserved type code
};

// Part name for a type code of that device, or "" for a reserved code.
std::string supportDeviceTypeName(const SupportDevice, unsigned char type);
std::string moduleDeviceTypeName(const ModuleDeviceRole, unsigned char type);

#endif  // DEVICEINFO_H
