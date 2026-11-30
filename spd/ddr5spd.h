#ifndef DDR5SPD_H
#define DDR5SPD_H

#include <QByteArray>
#include <memory>
#include <string>
#include <vector>

#include "ddr5spd_structs.h"
#include "expo.h"
#include "xmp3.h"

// SPD revision values for JESD400-5D (Release 1.4).
// Years are 2000-2099 (stored as 0-99); ISO years have up to 53 weeks.
constexpr unsigned short maxManufacturingYear = 99;
constexpr unsigned short maxManufacturingWeek = 53;
constexpr unsigned char  latestBaseRevision = 0x14;              // byte 1
constexpr unsigned char  latestUnbufferedModuleRevision = 0x12;  // byte 192, Annex A.2

// "1.4" for 0x14; revisions are coded as major.minor nibbles.
std::string revisionToString(unsigned char revision);

// A support device listed in bytes 194-213 (SPD hub, PMICs, thermal
// sensors) or 240-243 (clock driver).
struct DeviceInfo {
  bool           installed;        // device type bit 7 (thermal sensors: TS0)
  bool           secondInstalled;  // thermal sensors only: TS1 (bit 6)
  unsigned char  type;             // device type bits 3-0
  unsigned short manufacturer;     // JEP106 ID code
  unsigned char  revision;         // BCD major.minor, e.g. 0x32 = 3.2
};

// Part names for the device type codes, or "" for a reserved code.
std::string spdHubTypeName(unsigned char type);
std::string pmicTypeName(unsigned char type);
std::string thermalSensorTypeName(unsigned char type);
std::string clockDriverTypeName(unsigned char type);

// Why bytes couldn't be read as a DDR5 SPD.
enum class SPDLoadError {
  None,
  InvalidSize,  // not 1024 or 2048 bytes
  NotDDR5,      // key byte 2 isn't 0x12
};

class DDR5SPD {
 public:
  ddr5_structs::SPD_Struct spdStruct;

  unsigned short getMinCycleTime() const;
  void           setMinCycleTime(const unsigned short);
  unsigned short getMaxCycleTime() const;
  void           setMaxCycleTime(const unsigned short);

  unsigned int getFrequency() const;
  unsigned int getMT() const;

  void setCLSupported(int cl, bool supported);
  bool getCLSupported(int cl) const;

  unsigned short           gettAA() const;
  void                     settAA(const unsigned short);
  unsigned short           gettRCD() const;
  void                     settRCD(const unsigned short);
  unsigned short           gettRP() const;
  void                     settRP(const unsigned short);
  unsigned short           gettRAS() const;
  void                     settRAS(const unsigned short);
  unsigned short           gettRC() const;
  void                     settRC(const unsigned short);
  unsigned short           gettWR() const;
  void                     settWR(const unsigned short);
  unsigned short           gettRFC1_slr() const;
  void                     settRFC1_slr(const unsigned short);
  unsigned short           gettRFC2_slr() const;
  void                     settRFC2_slr(const unsigned short);
  unsigned short           gettRFCsb_slr() const;
  void                     settRFCsb_slr(const unsigned short);
  unsigned short           gettRFC1_dlr() const;
  void                     settRFC1_dlr(const unsigned short);
  unsigned short           gettRFC2_dlr() const;
  void                     settRFC2_dlr(const unsigned short);
  unsigned short           gettRFCsb_dlr() const;
  void                     settRFCsb_dlr(const unsigned short);
  unsigned short           gettRRD_L() const;
  void                     settRRD_L(const unsigned short);
  unsigned short           gettRRD_L_lowerLimit() const;
  void                     settRRD_L_lowerLimit(const unsigned short);
  unsigned short           gettCCD_L() const;
  void                     settCCD_L(const unsigned short);
  unsigned short           gettCCD_L_lowerLimit() const;
  void                     settCCD_L_lowerLimit(const unsigned short);
  unsigned short           gettCCD_L_WR() const;
  void                     settCCD_L_WR(unsigned short);
  unsigned short           gettCCD_L_WR_lowerLimit() const;
  void                     settCCD_L_WR_lowerLimit(unsigned short);
  unsigned short           gettCCD_L_WR2() const;
  void                     settCCD_L_WR2(const unsigned short);
  unsigned short           gettCCD_L_WR2_lowerLimit() const;
  void                     settCCD_L_WR2_lowerLimit(const unsigned short);
  unsigned short           gettFAW() const;
  void                     settFAW(const unsigned short);
  unsigned short           gettFAW_lowerLimit() const;
  void                     settFAW_lowerLimit(const unsigned short);
  unsigned short           gettCCD_L_WTR() const;
  void                     settCCD_L_WTR(const unsigned short);
  unsigned short           gettCCD_L_WTR_lowerLimit() const;
  void                     settCCD_L_WTR_lowerLimit(const unsigned short);
  unsigned short           gettCCD_S_WTR() const;
  void                     settCCD_S_WTR(const unsigned short);
  unsigned short           gettCCD_S_WTR_lowerLimit() const;
  void                     settCCD_S_WTR_lowerLimit(const unsigned short);
  unsigned short           gettRTP() const;
  void                     settRTP(const unsigned short);
  unsigned short           gettRTP_lowerLimit() const;
  void                     settRTP_lowerLimit(const unsigned short);
  unsigned short           gettCCD_M() const;
  void                     settCCD_M(const unsigned short);
  unsigned short           gettCCD_M_lowerLimit() const;
  void                     settCCD_M_lowerLimit(const unsigned short);
  unsigned short           gettCCD_M_WR() const;
  void                     settCCD_M_WR(const unsigned short);
  unsigned short           gettCCD_M_WR_lowerLimit() const;
  void                     settCCD_M_WR_lowerLimit(const unsigned short);
  unsigned short           gettCCD_M_WTR() const;
  void                     settCCD_M_WTR(const unsigned short);
  unsigned short           gettCCD_M_WTR_lowerLimit() const;
  void                     settCCD_M_WTR_lowerLimit(const unsigned short);
  unsigned short           getBanksPerBankGroup() const;
  void                     setBanksPerBankGroup(const unsigned short);
  unsigned short           getBankGroups() const;
  void                     setBankGroups(const unsigned short);
  unsigned short           getColumnAddresses() const;
  void                     setColumnAddresses(const unsigned short);
  unsigned short           getRowAddresses() const;
  void                     setRowAddresses(const unsigned short);
  unsigned short           getDeviceWidth() const;
  void                     setDeviceWidth(const unsigned short);
  unsigned char            getManufacturingYear() const;
  void                     setManufacturingYear(const unsigned short);
  unsigned char            getManufacturingWeek() const;
  void                     setManufacturingWeek(const unsigned short);
  std::string              getPartNumber() const;
  void                     setPartNumber(const std::string);
  ddr5_structs::FormFactor getFormFactor() const;
  void                     setFormFactor(const ddr5_structs::FormFactor);
  ddr5_structs::Density    getDensity() const;
  void                     setDensity(const ddr5_structs::Density);

  unsigned short getVPP() const;
  void           setVPP(const unsigned short);

  unsigned short getVDD() const;
  void           setVDD(const unsigned short);

  unsigned short getVDDQ() const;
  void           setVDDQ(const unsigned short);

  bool isStandardTimings() const;
  void setStandardTimings(const bool);

  unsigned short calculateJedecCRC() const;
  unsigned short getCRC() const;
  void           setCRC(const unsigned short);
  void           fixCRC();
  // Fixes the base CRC and, when present, the XMP and EXPO checksums.
  void fixAllCRCs();

  bool isXMPPresent() const;
  bool isEXPOPresent() const;
  // Creates a sample EXPO block. It takes over the bytes of XMP profile 3 and
  // user profile 1, so XMP's profile 3 is disabled and unnamed first.
  void createEXPOBlock();
  bool isCRCValid() const;

  // Byte 0: SPD device size in bytes (0 if undefined) and beta level.
  unsigned short getSPDDeviceSize() const;
  unsigned char  getBetaLevel() const;

  // Byte 1 and 192: SPD revisions of the base and module-specific sections.
  unsigned char getBaseRevision() const;
  void          setBaseRevision(const unsigned char);
  unsigned char getModuleRevision() const;
  void          setModuleRevision(const unsigned char);

  // Byte 3 bits 7-4
  ddr5_structs::HybridMedia getHybridMedia() const;
  void                      setHybridMedia(const ddr5_structs::HybridMedia);

  // Byte 4 bits 7-5
  ddr5_structs::DiesPerPackage getDiesPerPackage() const;
  void                         setDiesPerPackage(const ddr5_structs::DiesPerPackage);

  // Byte 12-14: SDRAM features
  bool                  isSPPRPerBank() const;  // false: one repair element per bank group
  void                  setSPPRPerBank(const bool);
  bool                  isSPPRUndoLockSupported() const;
  void                  setSPPRUndoLockSupported(const bool);
  bool                  isBL32Supported() const;
  void                  setBL32Supported(const bool);
  bool                  isMBISTPPRSupported() const;
  void                  setMBISTPPRSupported(const bool);
  bool                  isPASRSupported() const;
  void                  setPASRSupported(const bool);
  ddr5_structs::DCAType getDCAType() const;
  void                  setDCAType(const ddr5_structs::DCAType);
  bool                  isPRACSupported() const;
  void                  setPRACSupported(const bool);
  bool                  isWideTemperatureSenseSupported() const;
  void                  setWideTemperatureSenseSupported(const bool);
  bool                  isWritebackSuppressionSupported() const;
  void                  setWritebackSuppressionSupported(const bool);
  bool                  isWritebackSuppressionInMR15() const;  // false: MR9
  void                  setWritebackSuppressionInMR15(const bool);
  bool                  isBoundedFaultSupported() const;
  void                  setBoundedFaultSupported(const bool);

  // Byte 3 picks the annex that defines bytes 240-447. Only the unbuffered
  // annex (A.2: UDIMM, SODIMM, CUDIMM, CSODIMM without hybrid media) puts a
  // clock driver there; on an RDIMM the same bytes hold register and data
  // buffer settings.
  bool usesUnbufferedAnnex() const;
  bool hasClockDriver() const;  // CUDIMM or CSODIMM

  // Bytes 194-213 and 240-243. The clock driver reads as not installed unless
  // the module uses the unbuffered annex.
  DeviceInfo getSPDHub() const;
  DeviceInfo getPMIC(const unsigned int index) const;  // 0-2
  DeviceInfo getThermalSensors() const;
  DeviceInfo getClockDriver() const;

  // Byte 229 (JESD400-5C)
  bool isVinBulkFuseInstalled() const;
  void setVinBulkFuseInstalled(const bool);
  bool isVinBulkTVSInstalled() const;
  void setVinBulkTVSInstalled(const bool);
  bool isVinMgmtTVSInstalled() const;
  void setVinMgmtTVSInstalled(const bool);

  // Byte 233
  ddr5_structs::OperatingTemperatureRange getOperatingTemperatureRange() const;
  void                                    setOperatingTemperatureRange(const ddr5_structs::OperatingTemperatureRange);
  bool                                    hasHeatSpreader() const;
  void                                    setHeatSpreader(const bool);
  unsigned short                          getDRAMRows() const;  // 1-4, or 0 if undefined
  void                                    setDRAMRows(const unsigned short);

  // Bytes 244-246: CUDIMM/CSODIMM clock driver output settings. The setters
  // throw std::logic_error on other module types, where these bytes belong to
  // a different annex.
  bool                           isQCKOutputEnabled(const ddr5_structs::QCKOutput) const;
  void                           setQCKOutputEnabled(const ddr5_structs::QCKOutput, const bool);
  ddr5_structs::QCKDriveStrength getQCKDriveStrength(const ddr5_structs::QCKOutput) const;
  void                           setQCKDriveStrength(const ddr5_structs::QCKOutput, const ddr5_structs::QCKDriveStrength);
  ddr5_structs::QCKSlewRate      getQCKSlewRate(const bool channelB) const;
  void                           setQCKSlewRate(const bool channelB, const ddr5_structs::QCKSlewRate);

  // BIOS error logs (JESD400-5 section 21) in the end-user bytes 640-1023,
  // which XMP and EXPO also use. Returns the byte offset of each valid log.
  std::vector<size_t> findErrorLogs() const;

  QByteArray getBytes() const;

  // Reads a 1 KB SPD dump, or a 2 KB one whose second kilobyte is kept as
  // extraBytes. Returns nullptr and sets error if it isn't a DDR5 SPD.
  static std::unique_ptr<DDR5SPD> fromBytes(const QByteArray& bytes, SPDLoadError& error);

  DDR5SPD(ddr5_structs::SPD_Struct);
  DDR5SPD(ddr5_structs::SPD_Struct, QByteArray);
  // The XMP and EXPO bundles refer to this object's own bytes; a copy would
  // keep editing the original's.
  DDR5SPD(const DDR5SPD&) = delete;
  DDR5SPD& operator=(const DDR5SPD&) = delete;

  // Declared first: xmpBundle asks it who owns the shared profile bytes.
  EXPO_Bundle expoBundle;
  XMP3_Bundle xmpBundle;

  QByteArray extraBytes;

 private:
  void requireClockDriver(const char* field) const;
};

#endif  // DDR5SPD_H
