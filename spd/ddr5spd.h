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
constexpr unsigned char latestBaseRevision = 0x14;            // byte 1
constexpr unsigned char latestUnbufferedModuleRevision = 0x12;  // byte 192, Annex A.2

// "1.4" for 0x14; revisions are coded as major.minor nibbles.
std::string revisionToString(unsigned char revision);

// A support device listed in bytes 194-213 (SPD hub, PMICs, thermal
// sensors) or 240-243 (clock driver).
struct DeviceInfo {
  bool installed;          // device type bit 7 (thermal sensors: TS0)
  bool secondInstalled;    // thermal sensors only: TS1 (bit 6)
  unsigned char type;      // device type bits 3-0
  unsigned short manufacturer;  // JEP106 ID code
  unsigned char revision;  // BCD major.minor, e.g. 0x32 = 3.2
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
  SPD_Struct spdStruct;

  // Raw SPD getters/setters
  const unsigned short getMinCycleTime();
  void setMinCycleTime(const unsigned short);
  const unsigned short getMaxCycleTime();
  void setMaxCycleTime(const unsigned short);

  const unsigned int getFrequency();
  const unsigned int getMT();

  void setCLSupported(int cl, bool supported);
  const bool getCLSupported(int cl);

  const unsigned short gettAA();
  void settAA(const unsigned short);
  const unsigned short gettRCD();
  void settRCD(const unsigned short);
  const unsigned short gettRP();
  void settRP(const unsigned short);
  const unsigned short gettRAS();
  void settRAS(const unsigned short);
  const unsigned short gettRC();
  void settRC(const unsigned short);
  const unsigned short gettWR();
  void settWR(const unsigned short);
  const unsigned short gettRFC1_slr();
  void settRFC1_slr(const unsigned short);
  const unsigned short gettRFC2_slr();
  void settRFC2_slr(const unsigned short);
  const unsigned short gettRFCsb_slr();
  void settRFCsb_slr(const unsigned short);
  const unsigned short gettRFC1_dlr();
  void settRFC1_dlr(const unsigned short);
  const unsigned short gettRFC2_dlr();
  void settRFC2_dlr(const unsigned short);
  const unsigned short gettRFCsb_dlr();
  void settRFCsb_dlr(const unsigned short);
  const unsigned short gettRRD_L();
  void settRRD_L(const unsigned short);
  const unsigned short gettRRD_L_lowerLimit();
  void settRRD_L_lowerLimit(const unsigned short);
  const unsigned short gettCCD_L();
  void settCCD_L(const unsigned short);
  const unsigned short gettCCD_L_lowerLimit();
  void settCCD_L_lowerLimit(const unsigned short);
  const unsigned short gettCCD_L_WR();
  void settCCD_L_WR(unsigned short);
  const unsigned short gettCCD_L_WR_lowerLimit();
  void settCCD_L_WR_lowerLimit(unsigned short);
  const unsigned short gettCCD_L_WR2();
  void settCCD_L_WR2(const unsigned short);
  const unsigned short gettCCD_L_WR2_lowerLimit();
  void settCCD_L_WR2_lowerLimit(const unsigned short);
  const unsigned short gettFAW();
  void settFAW(const unsigned short);
  const unsigned short gettFAW_lowerLimit();
  void settFAW_lowerLimit(const unsigned short);
  const unsigned short gettCCD_L_WTR();
  void settCCD_L_WTR(const unsigned short);
  const unsigned short gettCCD_L_WTR_lowerLimit();
  void settCCD_L_WTR_lowerLimit(const unsigned short);
  const unsigned short gettCCD_S_WTR();
  void settCCD_S_WTR(const unsigned short);
  const unsigned short gettCCD_S_WTR_lowerLimit();
  void settCCD_S_WTR_lowerLimit(const unsigned short);
  const unsigned short gettRTP();
  void settRTP(const unsigned short);
  const unsigned short gettRTP_lowerLimit();
  void settRTP_lowerLimit(const unsigned short);
  const unsigned short gettCCD_M();
  void settCCD_M(const unsigned short);
  const unsigned short gettCCD_M_lowerLimit();
  void settCCD_M_lowerLimit(const unsigned short);
  const unsigned short gettCCD_M_WR();
  void settCCD_M_WR(const unsigned short);
  const unsigned short gettCCD_M_WR_lowerLimit();
  void settCCD_M_WR_lowerLimit(const unsigned short);
  const unsigned short gettCCD_M_WTR();
  void settCCD_M_WTR(const unsigned short);
  const unsigned short gettCCD_M_WTR_lowerLimit();
  void settCCD_M_WTR_lowerLimit(const unsigned short);
  const unsigned short getBanksPerBankGroup();
  void setBanksPerBankGroup(const unsigned short);
  const unsigned short getBankGroups();
  void setBankGroups(const unsigned short);
  const unsigned short getColumnAddresses();
  void setColumnAddresses(const unsigned short);
  const unsigned short getRowAddresses();
  void setRowAddresses(const unsigned short);
  const unsigned short getDeviceWidth();
  void setDeviceWidth(const unsigned short);
  const char getManufacturingYear();
  void setManufacturingYear(const char);
  const char getManufacturingWeek();
  void setManufacturingWeek(const char);
  const std::string getPartNumber();
  void setPartNumber(const std::string);
  const FormFactor getFormFactor();
  void setFormFactor(const FormFactor);
  const Density getDensity();
  void setDensity(const Density);

  const unsigned short gettAA_tick();
  void settAA_tick(const unsigned short);
  const unsigned short gettRCD_tick();
  void settRCD_tick(const unsigned short);
  const unsigned short gettRP_tick();
  void settRP_tick(const unsigned short);
  const unsigned short gettRAS_tick();
  void settRAS_tick(const unsigned short);
  const unsigned short gettRC_tick();
  void settRC_tick(const unsigned short);
  const unsigned short gettWR_tick();
  void settWR_tick(const unsigned short);
  const unsigned short gettRFC1_slr_tick();
  void settRFC1_slr_tick(const unsigned short);
  const unsigned short gettRFC2_slr_tick();
  void settRFC2_slr_tick(const unsigned short);
  const unsigned short gettRFCsb_slr_tick();
  void settRFCsb_slr_tick(const unsigned short);
  const unsigned short gettRFC1_dlr_tick();
  void settRFC1_dlr_tick(const unsigned short);
  const unsigned short gettRFC2_dlr_tick();
  void settRFC2_dlr_tick(const unsigned short);
  const unsigned short gettRFCsb_dlr_tick();
  void settRFCsb_dlr_tick(const unsigned short);
  const unsigned short gettRRD_L_tick();
  void settRRD_L_tick(const unsigned short);
  const unsigned short gettCCD_L_tick();
  void settCCD_L_tick(const unsigned short);
  const unsigned short gettCCD_L_WR_tick();
  void settCCD_L_WR_tick(unsigned short);
  const unsigned short gettCCD_L_WR2_tick();
  void settCCD_L_WR2_tick(const unsigned short);
  const unsigned short gettFAW_tick();
  void settFAW_tick(const unsigned short);
  const unsigned short gettCCD_L_WTR_tick();
  void settCCD_L_WTR_tick(const unsigned short);
  const unsigned short gettCCD_S_WTR_tick();
  void settCCD_S_WTR_tick(const unsigned short);
  const unsigned short gettRTP_tick();
  void settRTP_tick(const unsigned short);
  const unsigned short gettCCD_M_tick();
  void settCCD_M_tick(const unsigned short);
  const unsigned short gettCCD_M_WR_tick();
  void settCCD_M_WR_tick(const unsigned short);
  const unsigned short gettCCD_M_WTR_tick();
  void settCCD_M_WTR_tick(const unsigned short);

  const unsigned short getVPP();
  void setVPP(const unsigned short);

  const unsigned short getVDD();
  void setVDD(const unsigned short);

  const unsigned short getVDDQ();
  void setVDDQ(const unsigned short);

  const bool isStandardTimings();
  void setStandardTimings(const bool);

  const unsigned short calculateJedecCRC();
  const unsigned short getCRC();
  void setCRC(const unsigned short);
  void fixCRC();
  // Fixes the base CRC and, when present, the XMP and EXPO checksums.
  void fixAllCRCs();

  const bool isXMPPresent();
  const bool isEXPOPresent();
  const bool isCRCValid();

  // Byte 0: SPD device size in bytes (0 if undefined) and beta level.
  const unsigned short getSPDDeviceSize();
  const unsigned char getBetaLevel();

  // Byte 1 and 192: SPD revisions of the base and module-specific sections.
  const unsigned char getBaseRevision();
  void setBaseRevision(const unsigned char);
  const unsigned char getModuleRevision();
  void setModuleRevision(const unsigned char);

  // Byte 3 bits 7-4
  const HybridMedia getHybridMedia();
  void setHybridMedia(const HybridMedia);

  // Byte 4 bits 7-5
  const DiesPerPackage getDiesPerPackage();
  void setDiesPerPackage(const DiesPerPackage);

  // Byte 12-14: SDRAM features
  const bool isSPPRPerBank();  // false: one repair element per bank group
  void setSPPRPerBank(const bool);
  const bool isSPPRUndoLockSupported();
  void setSPPRUndoLockSupported(const bool);
  const bool isBL32Supported();
  void setBL32Supported(const bool);
  const bool isMBISTPPRSupported();
  void setMBISTPPRSupported(const bool);
  const bool isPASRSupported();
  void setPASRSupported(const bool);
  const DCAType getDCAType();
  void setDCAType(const DCAType);
  const bool isPRACSupported();
  void setPRACSupported(const bool);
  const bool isWideTemperatureSenseSupported();
  void setWideTemperatureSenseSupported(const bool);
  const bool isWritebackSuppressionSupported();
  void setWritebackSuppressionSupported(const bool);
  const bool isWritebackSuppressionInMR15();  // false: MR9
  void setWritebackSuppressionInMR15(const bool);
  const bool isBoundedFaultSupported();
  void setBoundedFaultSupported(const bool);

  // Bytes 194-213 and 240-243
  const DeviceInfo getSPDHub();
  const DeviceInfo getPMIC(const unsigned int index);  // 0-2
  const DeviceInfo getThermalSensors();
  const DeviceInfo getClockDriver();

  // Byte 229 (JESD400-5C)
  const bool isVinBulkFuseInstalled();
  void setVinBulkFuseInstalled(const bool);
  const bool isVinBulkTVSInstalled();
  void setVinBulkTVSInstalled(const bool);
  const bool isVinMgmtTVSInstalled();
  void setVinMgmtTVSInstalled(const bool);

  // Byte 233
  const OperatingTemperatureRange getOperatingTemperatureRange();
  void setOperatingTemperatureRange(const OperatingTemperatureRange);
  const bool hasHeatSpreader();
  void setHeatSpreader(const bool);
  const unsigned short getDRAMRows();  // 1-4, or 0 if undefined
  void setDRAMRows(const unsigned short);

  // Bytes 244-246: CUDIMM/CSODIMM clock driver output settings
  const bool isQCKOutputEnabled(const QCKOutput);
  void setQCKOutputEnabled(const QCKOutput, const bool);
  const QCKDriveStrength getQCKDriveStrength(const QCKOutput);
  void setQCKDriveStrength(const QCKOutput, const QCKDriveStrength);
  const QCKSlewRate getQCKSlewRate(const bool channelB);
  void setQCKSlewRate(const bool channelB, const QCKSlewRate);

  // BIOS error logs (JESD400-5 section 21) in the end-user bytes 640-1023,
  // which XMP and EXPO also use. Returns the byte offset of each valid log.
  const std::vector<size_t> findErrorLogs();

  // Static methods
  static bool isXMPPresentStatic(const SPD_Struct &);
  static bool isEXPOPresentStatic(const SPD_Struct &);

  const QByteArray getBytes();

  // Reads a 1 KB SPD dump, or a 2 KB one whose second kilobyte is kept as
  // extraBytes. Returns nullptr and sets error if it isn't a DDR5 SPD.
  static std::unique_ptr<DDR5SPD> fromBytes(const QByteArray &bytes, SPDLoadError &error);

  DDR5SPD(SPD_Struct);
  DDR5SPD(SPD_Struct, QByteArray);
  // The XMP and EXPO bundles refer to this object's own bytes; a copy would
  // keep editing the original's.
  DDR5SPD(const DDR5SPD &) = delete;
  DDR5SPD &operator=(const DDR5SPD &) = delete;

  XMP3_Bundle xmpBundle;
  EXPO_Bundle expoBundle;

  QByteArray extraBytes;
};

#endif  // DDR5SPD_H
