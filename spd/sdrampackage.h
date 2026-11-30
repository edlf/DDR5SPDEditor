#ifndef SDRAMPACKAGE_H
#define SDRAMPACKAGE_H

#include "ddr5spd_structs.h"

// Which refresh management settings: RFM (bytes 54-57) or one of the
// adaptive refresh management levels (bytes 58-69).
enum class RefreshManagementLevel : unsigned char { RFM, ARFM_A, ARFM_B, ARFM_C };

// Byte 55 bits 7-6: how much a REF command lowers the RAA counter.
enum class RAADecrement : unsigned char { RAAIMT = 0x0, HalfRAAIMT = 0x1 };

// Byte 55 bits 2-1: recommended bounded refresh configuration.
enum class BoundedRefresh : unsigned char { BRC2 = 0x0, BRC3 = 0x1, BRC4 = 0x2 };

// Refresh management settings (copies of MR58 and MR59, JESD400-5D Tables
// 54-60). Thresholds are for normal refresh mode; fine granularity refresh
// halves RAAIMT and doubles the RAAMMT multiplier. Codes the spec reserves are
// kept as they are, so reading and writing back changes nothing.
struct RefreshManagementSettings {
  bool           enabled;                     // RFM: required. ARFM: level supported.
  unsigned short initialThreshold;            // RAAIMT in activations, 32-80 in steps of 8
  unsigned char  maximumThresholdMultiplier;  // RAAMMT as a multiple of RAAIMT, 3-6
  RAADecrement   decrement;
  bool           onlyBRC2Supported;  // BRC support level
  BoundedRefresh boundedRefresh;
  bool           directedRefreshSupported;  // DRFM

  bool operator==(const RefreshManagementSettings&) const = default;
};

constexpr unsigned short raaimtStep = 8;
constexpr unsigned short minRAAIMT = 32;
constexpr unsigned short maxRAAIMT = 80;
constexpr unsigned char  minRAAMMTMultiplier = 3;
constexpr unsigned char  maxRAAMMTMultiplier = 6;

// One SDRAM type on the module: bytes 4-7 and the first SDRAM refresh
// management bytes, or bytes 8-11 and the second SDRAM ones. The second
// SDRAM only describes the odd ranks of an asymmetrical module.
class SDRAMPackage {
 public:
  SDRAMPackage(ddr5_structs::SPD_Struct& spd, const size_t packageIndex);

  ddr5_structs::Density        getDensity() const;
  void                         setDensity(const ddr5_structs::Density);
  ddr5_structs::DiesPerPackage getDiesPerPackage() const;
  void                         setDiesPerPackage(const ddr5_structs::DiesPerPackage);
  unsigned short               getColumnAddresses() const;
  void                         setColumnAddresses(const unsigned short);
  unsigned short               getRowAddresses() const;
  void                         setRowAddresses(const unsigned short);
  unsigned short               getDeviceWidth() const;
  void                         setDeviceWidth(const unsigned short);
  unsigned short               getBankGroups() const;
  void                         setBankGroups(const unsigned short);
  unsigned short               getBanksPerBankGroup() const;
  void                         setBanksPerBankGroup(const unsigned short);

  // Throws std::out_of_range if a threshold or multiplier has no encoding.
  RefreshManagementSettings getRefreshManagement(const RefreshManagementLevel) const;
  void                      setRefreshManagement(const RefreshManagementLevel, const RefreshManagementSettings&);

  // Codes every byte as 0x00, as the spec requires for an unused second SDRAM.
  void clear();

 private:
  ddr5_structs::SDRAMPackageStruct&            package();
  const ddr5_structs::SDRAMPackageStruct&      package() const;
  ddr5_structs::RefreshManagementStruct&       refreshManagement(const RefreshManagementLevel);
  const ddr5_structs::RefreshManagementStruct& refreshManagement(const RefreshManagementLevel) const;

  ddr5_structs::SPD_Struct& spd;
  const size_t              packageIndex;
};

#endif  // SDRAMPACKAGE_H
