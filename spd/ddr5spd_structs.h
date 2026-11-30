#ifndef DDR5SPD_STRUCTS_H
#define DDR5SPD_STRUCTS_H

#include <stddef.h>

#include <array>
#include <type_traits>

namespace ddr5_structs {

// JEDEC
constexpr size_t eepromBaseSize = 0x400;
constexpr size_t eepromExtendedSize = 0x800;
constexpr size_t partNumberSize = 30;
constexpr size_t jedecBlockSize = 0x200;

// XMP 3.0
constexpr size_t XMPHeaderSize = 0x40;
constexpr size_t XMPProfileSize = 0x40;
constexpr size_t maxXmpProfileName = 16;
// The CAS latencies the 5-byte CL masks (JEDEC and XMP) can mark, even values only.
constexpr unsigned short minCASLatency = 20;
constexpr unsigned short maxCASLatency = 98;

constexpr char         XMPHeaderMagic[] = {0x0C, 0x4A};
constexpr char         XMPHeaderVersion = 0x30;
constexpr unsigned int xmpProfile1EnableBit = 0;
constexpr unsigned int xmpProfile2EnableBit = 1;
constexpr unsigned int xmpProfile3EnableBit = 2;

constexpr unsigned int IntelDynamicMemoryBoostBit = 0;
constexpr unsigned int RealTimeMemoryFrequencyOCBit = 1;

// EXPO
constexpr size_t EXPOHeaderSize = 0xA;
constexpr size_t EXPOSize = 0x80;
constexpr size_t EXPOProfileSize = 0x28;
constexpr char   EXPOHeaderMagic[] = {0x45, 0x58, 0x50, 0x4F};
constexpr char   EXPORevision = 0x10;
// Header byte 5, "EXPO profile DIMM configuration" (AMD's name): one nibble
// per profile. Bit 0/4 enables profile 1/2. Bit 1/5 is set together with it in
// every known dump and probably encodes the DIMMs per channel the profile
// supports; that meaning is unconfirmed, so it is kept as found.
constexpr unsigned int expoProfile1EnableBit = 0;
constexpr unsigned int expoProfile2EnableBit = 4;
constexpr unsigned int expoProfile1DimmConfigBit = 1;
constexpr unsigned int expoProfile2DimmConfigBit = 5;
// Header byte 6, "EXPO optional block support": the profile's optional
// timings (tRRD_L to tRTP) are valid.
constexpr unsigned int expoProfile1OptionalBlockBit = 0;
constexpr unsigned int expoProfile2OptionalBlockBit = 4;

// 4 bits
enum class FormFactor : unsigned char {
  Reserved = 0x0,
  RDIMM = 0x1,
  UDIMM = 0x2,
  SODIMM = 0x3,
  LRDIMM = 0x4,
  CUDIMM = 0x5,
  CSODIMM = 0x6,
  MRDIMM = 0x7,
  CAMM2 = 0x8,
  SOCAMM2 = 0x9,  // added in JESD400-5D
  DDIMM = 0xA,
  Solder_down = 0xB,
  Reserved_12 = 0xC,
  Reserved_13 = 0xD,
  Reserved_14 = 0xE,
  Reserved_15 = 0xF
};

// 4 bits
enum class Density : unsigned char { _0Gb = 0x0, _4Gb = 0x1, _8Gb = 0x2, _12Gb = 0x3, _16Gb = 0x4, _24Gb = 0x5, _32Gb = 0x6, _48Gb = 0x7, _64Gb = 0x8 };

enum class CommandRate { Undefined, _1n, _2n, _3n };

enum class OperatingTemperatureRange : unsigned char {
  A1T = 0x0,
  A2T = 0x1,
  A3T = 0x2,
  IT = 0x3,
  ST = 0x4,
  ET = 0x5,
  RT = 0x6,
  NT = 0x7,
  XT = 0x8,
  Reserved = 0xF  // codes 9-15
};

// Byte 3 bits 7-4: hybrid memory on the module.
enum class HybridMedia : unsigned char { None = 0x0, NVDIMM_N = 0x1, NVDIMM_P = 0x2, Reserved = 0xF };

// Byte 4 bits 7-5: dies per SDRAM package.
enum class DiesPerPackage : unsigned char {
  Monolithic = 0x0,  // 1 die
  DDP = 0x1,         // 2 dies, dual-die package
  _2H_3DS = 0x2,     // 2 dies
  _4H_3DS = 0x3,     // 4 dies
  _8H_3DS = 0x4,     // 8 dies
  _16H_3DS = 0x5,    // 16 dies
  Reserved = 0xF
};

// Byte 13 bits 1-0: duty cycle adjuster support.
enum class DCAType : unsigned char { None = 0x0, SingleOrTwoPhase = 0x1, FourPhase = 0x2, Reserved = 0x3 };

// Clock driver (CUDIMM/CSODIMM) outputs: QCK0/QCK1 on channels A and B.
enum class QCKOutput : unsigned char { QCK0_A, QCK1_A, QCK0_B, QCK1_B };

// Byte 245, 2 bits per QCK output.
enum class QCKDriveStrength : unsigned char { Light = 0x0, Moderate = 0x1, Strong = 0x2, Weak = 0x3 };

// Byte 246, 2 bits per channel.
enum class QCKSlewRate : unsigned char {
  Moderate = 0x0,
  Fast = 0x1,
  Reserved = 0x3  // codes 2 and 3
};

static constexpr std::array<Density, 9> densityMap{Density::_0Gb,  Density::_4Gb,  Density::_8Gb,  Density::_12Gb, Density::_16Gb,
                                                   Density::_24Gb, Density::_32Gb, Density::_48Gb, Density::_64Gb};

static constexpr std::array<CommandRate, 4> commandRateMap{CommandRate::Undefined, CommandRate::_1n, CommandRate::_2n, CommandRate::_3n};

static constexpr std::array<FormFactor, 16> formFactorMap{FormFactor::Reserved,    FormFactor::RDIMM,       FormFactor::UDIMM,       FormFactor::SODIMM,
                                                          FormFactor::LRDIMM,      FormFactor::CUDIMM,      FormFactor::CSODIMM,     FormFactor::MRDIMM,
                                                          FormFactor::CAMM2,       FormFactor::SOCAMM2,     FormFactor::DDIMM,       FormFactor::Solder_down,
                                                          FormFactor::Reserved_12, FormFactor::Reserved_13, FormFactor::Reserved_14, FormFactor::Reserved_15};

static constexpr std::array<OperatingTemperatureRange, 9> operatingTemperatureRangeMap{
    OperatingTemperatureRange::A1T, OperatingTemperatureRange::A2T, OperatingTemperatureRange::A3T,
    OperatingTemperatureRange::IT,  OperatingTemperatureRange::ST,  OperatingTemperatureRange::ET,
    OperatingTemperatureRange::RT,  OperatingTemperatureRange::NT,  OperatingTemperatureRange::XT};

static constexpr std::array<unsigned short, 4> bankGroupsBitsMap{1, 2, 4, 8};
static constexpr std::array<unsigned short, 3> banksPerBankGroupBitsMap{1, 2, 4};
static constexpr std::array<unsigned short, 2> columnAddressBitsMap{10, 11};
static constexpr std::array<unsigned short, 3> rowAddressBitsMap{16, 17, 18};
static constexpr std::array<unsigned short, 4> deviceWidthMap{4, 8, 16, 32};

// A 16-bit SPD field. The SPD stores multi-byte values least significant
// byte first; le16 keeps that byte order in memory on any host and converts
// on access, so the structs below are a byte-exact image of the SPD whether
// the CPU is little or big endian.
struct le16 {
  unsigned char bytes[2];

  constexpr operator unsigned short() const {
    return static_cast<unsigned short>(bytes[0] | (bytes[1] << 8));
  }

  constexpr le16& operator=(unsigned short value) {
    bytes[0] = static_cast<unsigned char>(value & 0xFF);
    bytes[1] = static_cast<unsigned char>(value >> 8);
    return *this;
  }
};

static_assert(sizeof(le16) == 2, "le16 must be exactly 2 bytes");
static_assert(alignof(le16) == 1, "le16 must not add padding");
static_assert(std::is_trivially_copyable_v<le16> && std::is_standard_layout_v<le16>, "le16 must be copyable as raw bytes");

#pragma pack(push, 1)
struct AuxDevice {
  le16          manufacturer;
  unsigned char deviceType;
  unsigned char revision;
};

// Bytes 4-7 (first SDRAM) and 8-11 (second SDRAM). The second SDRAM is
// only used for odd ranks on asymmetrical modules (byte 234 bit 6).
struct SDRAMPackageStruct {
  unsigned char densityPackage;  // bits 7-5 dies per package, 4-0 density per die
  unsigned char addressing;      // bits 7-5 column address bits, 4-0 row address bits
  unsigned char ioWidth;         // bits 7-5 I/O width
  unsigned char bankGroups;      // bits 7-5 bank groups, 2-0 banks per bank group
};

// Bytes 54-69: copies of the SDRAM's MR58 and MR59 for refresh management
// (RFM) and the three adaptive refresh management (ARFM) levels.
struct RefreshManagementStruct {
  unsigned char thresholds;  // bits 7-5 RAAMMT, 4-1 RAAIMT, 0 RFM required / ARFM level supported
  unsigned char options;     // bits 7-6 RAA decrement, 5-4 ARFM level, 3 BRC support, 2-1 BRC, 0 DRFM
};

constexpr size_t refreshManagementLevels = 4;  // RFM, ARFM A, ARFM B, ARFM C
constexpr size_t sdramPackages = 2;            // first, second

// Copies of a clock driver's (DDR5CKD01) control words RW00, RW02 and RW03.
struct ClockDriverControlStruct {
  unsigned char configuration;  // RW00: bits 7-4 disable QCK1_B, QCK0_B, QCK1_A, QCK0_A
  unsigned char driveStrength;  // RW02: 2 bits per QCK output
  unsigned char slewRate;       // RW03: bits 5-4 channel B, bits 1-0 channel A
};

// Bytes 240-447 for UDIMM, SODIMM, CUDIMM and CSODIMM (Annex A.2). Only
// CUDIMM and CSODIMM have a clock driver; the others code these bytes as 0.
struct UnbufferedAnnexStruct {
  AuxDevice                clockDriver;         // 240-243
  ClockDriverControlStruct clockDriverControl;  // 244-246
  unsigned char            reserved_247_447[201];
};

// Bytes 240-447 for CAMM2 (Annex A.8): two clock drivers.
constexpr size_t camm2ClockDrivers = 2;
struct CAMM2AnnexStruct {
  AuxDevice                clockDriver[camm2ClockDrivers];  // 240-243, 244-247
  unsigned char            reserved_248_255[8];
  ClockDriverControlStruct clockDriverControl[camm2ClockDrivers];  // 256-258, 259-261
  unsigned char            reserved_262_447[186];
};

// Bytes 240-255 of RDIMM, LRDIMM and MRDIMM modules: the registering clock
// driver (RCD, or MRCD on MRDIMMs) and data buffers (DB, MDB), and copies of
// RCD control words RW08-RW0F. Data buffer fields are 0 on RDIMMs.
struct RegisterControlStruct {
  AuxDevice     registeringClockDriver;   // 240-243
  AuxDevice     dataBuffer;               // 244-247
  unsigned char clockDriverEnable;        // 248 RW08: a set bit disables the clock output
  unsigned char outputEnable;             // 249 RW09: a set bit disables the outputs
  unsigned char qckDriveStrength;         // 250 RW0A: 2 bits per QCK output
  unsigned char rw0B;                     // 251 RW0B: reserved, 0
  unsigned char commandDriveStrength;     // 252 RW0C: bits 7-6 QxCS1_n control (MRDIMM), 5-4 chip selects, 1-0 address/command
  unsigned char dataBufferDriveStrength;  // 253 RW0D: bits 4-3 BCK, 1-0 BCOM/BCS
  unsigned char outputSlewRate;           // 254 RW0E: bits 5-4 QCS, 3-2 QCA, 1-0 QCK
  unsigned char dataBufferSlewRate;       // 255 RW0F: bits 3-2 BCK, 1-0 BCOM/BCS
};

// Bytes 240-447 for RDIMM and LRDIMM (Annex A.3).
struct RegisteredAnnexStruct {
  RegisterControlStruct registers;   // 240-255
  unsigned char         dqsRttPark;  // 256 DB RW86: bits 2-0 (LRDIMM)
  unsigned char         reserved_257_447[191];
};

// Bytes 240-447 for MRDIMM (Annex A.4).
struct MultiplexedRankAnnexStruct {
  RegisterControlStruct registers;          // 240-255
  unsigned char         dutyCycleAdjuster;  // 256 MDB PG[C]RWE0: bit 0
  unsigned char         receiverType;       // 257 MDB PG[70]RWE1: bit 0
  unsigned char         reserved_258_447[190];
};

// Bytes 240-447 for DDIMM (Annex A.5).
struct DifferentialAnnexStruct {
  AuxDevice     differentialMemoryBuffer;  // 240-243
  unsigned char reserved_244_447[204];
};

union ModuleSpecificUnion {
  UnbufferedAnnexStruct      unbuffered;
  RegisteredAnnexStruct      registered;
  MultiplexedRankAnnexStruct multiplexedRank;
  DifferentialAnnexStruct    differential;
  CAMM2AnnexStruct           camm2;
};

struct CAS {
  unsigned char byte1;
  unsigned char byte2;
  unsigned char byte3;
  unsigned char byte4;
  unsigned char byte5;
};

struct XMP_HeaderStruct {
  unsigned char magic1;
  unsigned char magic2;
  unsigned char version;
  unsigned char profileEnBits;

  unsigned char unknown_04;  // 0x00
  unsigned char pmicManufacturerId[2];

  unsigned char unknown_07;  // 0x01
  unsigned char unknown_08;  // 0x03
  unsigned char unknown_09;  // 0x12
  unsigned char unknown_0A;  // 0x00
  unsigned char unknown_0B;  // 0x00
  unsigned char unknown_0C;  // 0x00
  unsigned char unknown_0D;  // 0x00

  char profileName1[maxXmpProfileName];
  char profileName2[maxXmpProfileName];
  char profileName3[maxXmpProfileName];
  le16 checksum;
};

struct XMP_ProfileStruct {
  unsigned char vpp;
  unsigned char vdd;
  unsigned char vddq;
  unsigned char unknown_03;
  unsigned char vmemctrl;
  le16          minCycleTime;
  CAS           clSupported;
  unsigned char unknown_0C;
  le16          tAA;
  le16          tRCD;
  le16          tRP;
  le16          tRAS;
  le16          tRC;
  le16          tWR;
  le16          tRFC1;
  le16          tRFC2;
  le16          tRFC;
  le16          tRRD_L;
  unsigned char tRRD_L_lowerLimit;
  le16          tCCD_L_WR;
  unsigned char tCCD_L_WR_lowerLimit;
  le16          tCCD_L_WR2;
  unsigned char tCCD_L_WR2_lowerLimit;
  le16          tCCD_L_WTR;
  unsigned char tCCD_L_WTR_lowerLimit;
  le16          tCCD_S_WTR;
  unsigned char tCCD_S_WTR_lowerLimit;
  le16          tCCD_L;
  unsigned char tCCD_L_lowerLimit;
  le16          tRTP;
  unsigned char tRTP_lowerLimit;
  le16          tFAW;
  unsigned char tFAW_lowerLimit;
  unsigned char unknown_37;
  unsigned char unknown_38;
  unsigned char unknown_39;
  unsigned char unknown_3A;
  unsigned char memory_boost_realtime_training;
  unsigned char commandRate;
  unsigned char unknown_3D;

  // Byte 0x3E-0x4F
  le16 checksum;
};

struct XMP_Struct {
  XMP_HeaderStruct  header;
  XMP_ProfileStruct profile1;
  XMP_ProfileStruct profile2;
  XMP_ProfileStruct profile3;
  XMP_ProfileStruct user_profile1;
  XMP_ProfileStruct user_profile2;
};

struct EXPO_HeaderStruct {
  unsigned char magic[4];
  unsigned char revision;  // major.minor nibbles, 0x10 = EXPO 1.0
  unsigned char dimmConfiguration;
  unsigned char optionalBlockSupport;
  unsigned char zero_7;
  unsigned char zero_8;
  unsigned char zero_9;
};

struct EXPO_ProfileStruct {
  unsigned char vdd;
  unsigned char vddq;
  unsigned char vpp;
  unsigned char unk1;
  le16          minCycleTime;
  le16          tAA;
  le16          tRCD;
  le16          tRP;
  le16          tRAS;
  le16          tRC;
  le16          tWR;
  le16          tRFC1;
  le16          tRFC2;
  le16          tRFC;
  le16          tRRD_L;
  le16          tCCD_L;
  le16          tCCD_L_WR;
  le16          tCCD_L_WR2;
  le16          tFAW;
  le16          tCCD_L_WTR;
  le16          tCCD_S_WTR;
  le16          tRTP;
};

struct EXPO_Struct {
  EXPO_HeaderStruct  header;
  EXPO_ProfileStruct profile1;
  EXPO_ProfileStruct profile2;

  // TODO: Figure out second profile + voltages
  unsigned char filler[0x24];

  // Byte 0x7E-0x7F
  le16 checksum;
};

// Hybrid XMP3/EXPO
struct XMP_EXPO_Hybrid_Struct {
  XMP_HeaderStruct  header;
  XMP_ProfileStruct profile1;
  XMP_ProfileStruct profile2;
  EXPO_Struct       expo_struct;
  XMP_ProfileStruct user_profile2;
};

union XMP_EXPO_Union {
  XMP_EXPO_Hybrid_Struct hybrid;
  XMP_Struct             xmpOnly;
};

struct SPD_Struct {
  // Start General configuration (0-127, 0x00-0x7F, Block 0,1)
  // Byte 0 to 3 Header/Type
  unsigned char bytesUsed;            // bits 6-4 SPD device size, bits 7 and 3-0 beta level
  unsigned char revision_BaseConfig;  // SPD revision for bytes 0-127, e.g. 0x14 = 1.4
  unsigned char memoryType;           // 0x12 = DDR5
  unsigned char moduleType;           // bits 3-0 module type, bits 7-4 hybrid memory
  // Byte 4-7 first SDRAM, 8-11 second SDRAM
  SDRAMPackageStruct sdramPackage[sdramPackages];
  // Byte 12 BL32 and post package repair: bit 7 sPPR granularity, bit 5
  // sPPR undo/lock, bit 4 BL32, bit 1 MBIST/mPPR
  unsigned char sdramBL32;
  // Byte 13 Duty cycle adjuster and PASR: bit 4 PASR, bits 1-0 DCA type
  unsigned char sdramDutyCycle;
  // Byte 14 PRAC, fault handling, temperature sense: bit 4 PRAC and ABO,
  // bit 3 wide temperature sense, bit 2 x4 writeback suppression, bit 1 its
  // MR selector (0 = MR9, 1 = MR15), bit 0 bounded fault
  unsigned char sdramFaultHandling;
  unsigned char reserved_15;
  // Byte 16-18 (Voltages, 1.1v)
  unsigned char voltageVDD;   // 0x00 -> 1.1v Bits 7-4 Nominal, 3-2 Operable, 1-0 Endurant
  unsigned char voltageVDDQ;  // 0x00 -> 1.1v Bits 7-4 Nominal, 3-2 Operable, 1-0 Endurant
  unsigned char voltageVPP;   // 0x00 -> 1.8v Bits 7-4 Nominal, 3-2 Operable, 1-0 Endurant
  // Byte 19
  unsigned char sdramTimming;  // Should be 0x00 for JEDEC standard timmings
  // Byte 20-21
  le16 minCycleTime;
  // Byte 22-23
  le16 maxCycleTime;
  // Byte 24-28 Cas Latencies supported
  CAS           clSupported;
  unsigned char reserved_29;
  // Byte 30-31 tAA
  le16 tAA;
  // Byte 32-33 tRCD
  le16 tRCD;
  // Byte 34-35 tRP
  le16 tRP;
  // Byte 36-37 tRAS
  le16 tRAS;
  // Byte 38-39 tRC
  le16 tRC;
  // Byte 40-41 tWR
  le16 tWR;

  // Same logical bank
  // Byte 42-43 tRFC1 (Normal Refresh Recovery Time)
  le16 tRFC1_slr;
  // Byte 44-45 tRFC2 (Fine Granularity Refresh Recovery Time)
  le16 tRFC2_slr;
  // Byte 46-47 tRFCsb (Same Bank Refresh Recovery Time)
  le16 tRFCsb_slr;

  // Different logical bank
  // Byte 48-49 tRFC1 (Normal Refresh Recovery Time)
  le16 tRFC1_dlr;
  // Byte 50-51 tRFC2 (Fine Granularity Refresh Recovery Time)
  le16 tRFC2_dlr;
  // Byte 52-53 tRFCsb (Same Bank Refresh Recovery Time)
  le16 tRFCsb_dlr;

  // Byte 54-69 refresh management, by level then by SDRAM: RFM first
  // SDRAM (54-55), RFM second SDRAM (56-57), ARFM A first SDRAM (58-59), ...
  RefreshManagementStruct refreshManagement[refreshManagementLevels][sdramPackages];

  // Byte 70-72 Activate to Activate Command Delay for Same Bank Group
  le16          tRRD_L;
  unsigned char tRRD_L_lowerLimit;

  // Byte 73-75 Read to Read Command Delay for Same Bank Group
  le16          tCCD_L;
  unsigned char tCCD_L_lowerLimit;

  // Byte 76-78 Write to Write Command Delay for Same Bank Group
  le16          tCCD_L_WR;
  unsigned char tCCD_L_WR_lowerLimit;

  // Byte 79-81 Write to Write Command Delay for Same Bank Group, Second Write
  // not RMW
  le16          tCCD_L_WR2;
  unsigned char tCCD_L_WR2_lowerLimit;

  // Byte 82-84 Four Activate Window
  le16          tFAW;
  unsigned char tFAW_lowerLimit;

  // Byte 85-87 Write to Read Command Delay for Same Bank Group
  le16          tCCD_L_WTR;
  unsigned char tCCD_L_WTR_lowerLimit;

  // Byte 88-90 Write to Read Command Delay for Different Bank Group
  le16          tCCD_S_WTR;
  unsigned char tCCD_S_WTR_lowerLimit;

  // Byte 91-93 Read to Precharge Command Delay
  le16          tRTP;
  unsigned char tRTP_lowerLimit;

  // Byte 94-96 Read to Read Command Delay for Different Bank in Same Bank
  le16          tCCD_M;
  unsigned char tCCD_M_lowerLimit;

  // Byte 97-99 Write to Write Command Delay for Different Bank in Same Bank
  // Group
  le16          tCCD_M_WR;
  unsigned char tCCD_M_WR_lowerLimit;

  // Byte 100-102 Write to Read Command Delay for Same Bank Group
  le16          tCCD_M_WTR;
  unsigned char tCCD_M_WTR_lowerLimit;

  // Byte 103-127 Reserved
  unsigned char reserved_103_127[25];

  // End General configuration

  // Block 2 - Reserved for future use
  // Reserved (128-191, 0x80-0xBF)
  unsigned char reserved_128_191[64];

  // Block 3 - Common Module Parameters/Standard Module Parameters
  // Byte 192 SPD Revision for SPD bytes 192~447
  unsigned char revision_CommonBytes;
  // Byte 193
  unsigned char hashingSequence;

  // Byte 194-197 SPD
  AuxDevice spdHub;

  // Byte 198-201 PMIC 0, 202-205 PMIC 1, 206-209 PMIC 2
  AuxDevice pmic0;
  AuxDevice pmic1;
  AuxDevice pmic2;

  // Byte 210-213 Thermal Sensor
  AuxDevice thermalSensor;

  // Byte 214-228 Reserved
  unsigned char reserved_214_228[15];
  // Byte 229 Additional support devices (JESD400-5C): bit 0 Vin_bulk fuse,
  // bit 1 Vin_bulk TVS, bit 2 Vin_mgmt TVS installed
  unsigned char additionalSupportDevices;

  // Byte 230
  unsigned char moduleHeight;
  // Byte 231
  unsigned char moduleMaxThickness;
  // Byte 232
  unsigned char refRawCard;
  // Byte 233 Bits 7-4 operating temperature range, bit 3 DRAM rows MSB,
  // bit 2 heat spreader, bits 1-0 DRAM rows LSBs
  unsigned char dimmAttributes;
  // Byte 234
  unsigned char moduleOrganization;
  // Byte 235
  unsigned char memoryChannelBusWidth;

  // Byte 236-239 Reserved
  unsigned char reserved_236_239[4];

  // Ending of block 3 + block 4/5/6

  // Bytes 240-447 depend on the module type (byte 3).
  ModuleSpecificUnion moduleSpecific;

  // ------------------------ Block 7 ------------------------
  // Reserved (448-509, 0x1C0-0x1FD)
  unsigned char reserved_448_509[62];

  // Byte 510-511 Checksum (for bytes 0-509)
  le16 checksum;
  // ---------------------- End block 7 ----------------------

  // Block 8 - Manufacturing information
  // Byte 512
  le16 moduleManufacturer;  // Mandatory
  // Byte 514
  unsigned char manufactureLocation;  // Mandatory
  // Byte 515-516
  unsigned char manufactureDate[2];  // Mandatory
  // Bytes 517-520
  unsigned char serialNumber[4];  // Mandatory
  // Bytes 521-550
  char modulePartnumber[partNumberSize];  // Mandatory
  // Byte 551
  unsigned char moduleRevision;
  // Byte 552-553 DRAM Manufacturer ID Code
  le16 dramManufacturer;  // Mandatory
  // Byte 554 DRAM stepping
  unsigned char dramStepping;

  // Block 9 - Manufacturing information

  // Bytes 555~639 (0x22B~27F): Manufacturer’s Specific Data
  unsigned char reserved_555_639[640 - 555];

  // End User bits (XMP/EXPO) 0x280 (1024 - 640)
  XMP_EXPO_Union xmpExpoBlock;
};
#pragma pack(pop)

static_assert(sizeof(SPD_Struct) == eepromBaseSize, "SPD struct size error");
static_assert(sizeof(UnbufferedAnnexStruct) == 208 && sizeof(RegisteredAnnexStruct) == 208 && sizeof(MultiplexedRankAnnexStruct) == 208 &&
                  sizeof(DifferentialAnnexStruct) == 208 && sizeof(CAMM2AnnexStruct) == 208,
              "Module specific bytes are 240-447");
static_assert(sizeof(XMP_HeaderStruct) == XMPHeaderSize, "XMP Header has to be 64 bytes in size");
static_assert(sizeof(XMP_ProfileStruct) == XMPProfileSize, "XMP Profile has to be 64 bytes in size");
static_assert(sizeof(XMP_Struct) == (sizeof(XMP_HeaderStruct) + 5 * sizeof(XMP_ProfileStruct)), "XMP Block size is incorrect");
static_assert(sizeof(EXPO_Struct) == EXPOSize, "EXPO block has to be 128 bytes in size");
static_assert(sizeof(EXPO_ProfileStruct) == EXPOProfileSize, "EXPO profile has to be 40 bytes in size");

};  // namespace ddr5_structs

#endif  // DDR5SPD_STRUCTS_H
