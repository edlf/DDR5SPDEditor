#ifndef DDR5SPD_H
#define DDR5SPD_H

#include <QByteArray>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "ddr5spd_structs.h"
#include "clockdriver.h"
#include "deviceinfo.h"
#include "errorlog.h"
#include "expo.h"
#include "registeredannex.h"
#include "sdrampackage.h"
#include "xmp3.h"

// SPD revision values for JESD400-5D (Release 1.4).
// Years are 2000-2099 (stored as 0-99); ISO years have up to 53 weeks.
constexpr unsigned short maxManufacturingYear = 99;
constexpr unsigned short maxManufacturingWeek = 53;
constexpr unsigned char  latestBaseRevision = 0x14;              // byte 1
constexpr unsigned char  latestUnbufferedModuleRevision = 0x12;  // byte 192, Annex A.2

// Which annex of JESD400-5D defines bytes 240-447 (section 4 overlay schemas).
enum class ModuleAnnex : unsigned char { SolderDown, Unbuffered, Registered, MultiplexedRank, Differential, NVDIMM_N, NVDIMM_P, CAMM2, Unknown };

// Byte 193 bits 2-0: serial numbers hashed to authenticate the module.
enum class HashingSequence : unsigned char { None = 0x0, Algorithm1 = 0x1, Reserved = 0x7 };

// Byte 231: the thickness is given separately for each side of the module.
enum class ModuleSide : unsigned char { Front, Back };

// Byte 232: JEDEC reference raw card design, coded A-AK, or ZZ for none.
struct RawCard {
  unsigned char design;    // bits 4-0; see rawCardDesignName()
  unsigned char revision;  // bits 7-5, 0-6

  bool operator==(const RawCard&) const = default;
};
constexpr unsigned char rawCardDesignNone = 0x1F;  // ZZ: no JEDEC reference design
constexpr unsigned char maxRawCardRevision = 6;

// "A", "B", ..., "AK", "ZZ", or "" for a reserved code (Table 99).
std::string rawCardDesignName(unsigned char design);

// Bytes 230-231 are coded in 1 mm steps above a baseline.
constexpr unsigned char  maxNominalHeightCode = 0x1F;  // height > 45 mm
constexpr unsigned short nominalHeightBaseline = 15;   // code 0: height <= 15 mm
constexpr unsigned char  maxThicknessCode = 0xF;       // thickness > 15 mm

constexpr unsigned char dramSteppingNotProvided = 0xFF;  // byte 554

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
  unsigned char            getManufacturingYear() const;
  void                     setManufacturingYear(const unsigned short);
  unsigned char            getManufacturingWeek() const;
  void                     setManufacturingWeek(const unsigned short);
  std::string              getPartNumber() const;
  void                     setPartNumber(const std::string);
  ddr5_structs::FormFactor getFormFactor() const;
  void                     setFormFactor(const ddr5_structs::FormFactor);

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

  // Byte 193
  HashingSequence getHashingSequence() const;
  void            setHashingSequence(const HashingSequence);

  // Byte 3 picks the annex that defines bytes 240-447: hybrid media first,
  // then the module type. Only the unbuffered annex (A.2) puts a clock driver
  // there; on an RDIMM the same bytes hold register and data buffer settings.
  ModuleAnnex getModuleAnnex() const;
  bool        usesUnbufferedAnnex() const;
  bool        isRegistered() const;               // RDIMM or LRDIMM, Annex A.3
  bool        hasRegisteringClockDriver() const;  // RDIMM, LRDIMM or MRDIMM

  // The devices bytes 240-247 describe for this module type: the clock driver
  // (CUDIMM, CSODIMM), two clock drivers (CAMM2), the (M)RCD and (M)DB
  // (RDIMM, LRDIMM, MRDIMM) or the differential memory buffer (DDIMM).
  std::vector<ModuleDevice> getModuleDevices() const;
  // index is a position in getModuleDevices(); throws std::out_of_range past it.
  void setModuleDevice(const size_t index, const DeviceInfo&);

  // Clock driver QCK settings: one clock driver on CUDIMM and CSODIMM, two on
  // CAMM2, none otherwise. Throws std::logic_error for an index past the count.
  unsigned int              getClockDriverCount() const;
  bool                      hasClockDriver() const;
  ClockDriverSettings       clockDriverSettings(const unsigned int index);
  const ClockDriverSettings clockDriverSettings(const unsigned int index) const;

  // The module-specific bytes of each annex with settings. Each throws
  // std::logic_error for other module types.
  RegisteredAnnex            registeredAnnex();  // RDIMM, LRDIMM
  const RegisteredAnnex      registeredAnnex() const;
  MultiplexedRankAnnex       multiplexedRankAnnex();  // MRDIMM
  const MultiplexedRankAnnex multiplexedRankAnnex() const;
  RCDControlWords            rcdControlWords();  // RDIMM, LRDIMM, MRDIMM
  const RCDControlWords      rcdControlWords() const;

  // Bytes 194-213. Setting a device fixes the parity bit of its manufacturer
  // ID (see withJEP106Parity).
  DeviceInfo getSupportDevice(const SupportDevice) const;
  void       setSupportDevice(const SupportDevice, const DeviceInfo&);

  // Byte 229 (JESD400-5C)
  bool isVinBulkFuseInstalled() const;
  void setVinBulkFuseInstalled(const bool);
  bool isVinBulkTVSInstalled() const;
  void setVinBulkTVSInstalled(const bool);
  bool isVinMgmtTVSInstalled() const;
  void setVinMgmtTVSInstalled(const bool);

  // Bytes 230-231: codes of the nominal height (maxNominalHeightCode) and of
  // the maximum thickness of each side (maxThicknessCode); larger codes are
  // ignored.
  unsigned char getNominalHeightCode() const;
  void          setNominalHeightCode(const unsigned char);
  unsigned char getMaximumThicknessCode(const ModuleSide) const;
  void          setMaximumThicknessCode(const ModuleSide, const unsigned char);

  // Byte 232; a reserved design or revision is ignored.
  RawCard getReferenceRawCard() const;
  void    setReferenceRawCard(const RawCard&);

  // Byte 233
  ddr5_structs::OperatingTemperatureRange getOperatingTemperatureRange() const;
  void                                    setOperatingTemperatureRange(const ddr5_structs::OperatingTemperatureRange);
  bool                                    hasHeatSpreader() const;
  void                                    setHeatSpreader(const bool);
  unsigned short                          getDRAMRows() const;  // 1-4, or 0 if undefined
  void                                    setDRAMRows(const unsigned short);

  // Byte 234. Making the module symmetrical clears the second SDRAM, which
  // symmetrical modules code as 0; making it asymmetrical starts the second
  // SDRAM as a copy of the first.
  unsigned short getPackageRanks() const;  // 1-8 per sub-channel
  void           setPackageRanks(const unsigned short);
  bool           isAsymmetrical() const;
  void           setAsymmetrical(const bool);

  // Byte 235: bus widths in bits per sub-channel; the extension holds the ECC
  // or parity bits (0 for none). Values without an encoding are ignored.
  unsigned short getSubChannels() const;  // 1, 2, 4 or 8
  void           setSubChannels(const unsigned short);
  unsigned short getPrimaryBusWidth() const;  // 8, 16, 32 or 64
  void           setPrimaryBusWidth(const unsigned short);
  unsigned short getBusWidthExtension() const;  // 0, 4 or 8
  void           setBusWidthExtension(const unsigned short);

  // Bytes 512-554: manufacturing information. Manufacturer IDs are JEP106
  // codes in SPD byte order (low byte: continuation count, high byte: code);
  // the setters fix the odd parity bit of a changed ID and keep an unchanged one. The serial
  // number reads bytes 517-520 as one big-endian number.
  unsigned short getModuleManufacturer() const;
  void           setModuleManufacturer(const unsigned short);
  unsigned char  getManufacturingLocation() const;
  void           setManufacturingLocation(const unsigned char);
  unsigned int   getSerialNumber() const;
  void           setSerialNumber(const unsigned int);
  unsigned char  getModuleRevisionCode() const;
  void           setModuleRevisionCode(const unsigned char);
  unsigned short getDRAMManufacturer() const;
  void           setDRAMManufacturer(const unsigned short);
  unsigned char  getDRAMStepping() const;  // dramSteppingNotProvided if not given
  void           setDRAMStepping(const unsigned char);

  // BIOS error logs (JESD400-5 section 21) in the end-user bytes 640-1023,
  // which XMP and EXPO also use. Returns the byte offset of each valid log.
  std::vector<size_t>   findErrorLogs() const;
  std::vector<ErrorLog> getErrorLogs() const;  // the logs at findErrorLogs(), decoded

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

  // Bytes 4-7 and 54-55, 58-59, ... (all ranks, or even ranks if asymmetrical)
  // and bytes 8-11 and 56-57, 60-61, ... (odd ranks if asymmetrical).
  SDRAMPackage firstSDRAM;
  SDRAMPackage secondSDRAM;

  // Declared first: xmpBundle asks it who owns the shared profile bytes.
  EXPO_Bundle expoBundle;
  XMP3_Bundle xmpBundle;

  QByteArray extraBytes;

 private:
  void                                                               requireAnnex(const bool available, const char* what) const;
  ddr5_structs::ClockDriverControlStruct&                            clockDriverControl(const unsigned int index);
  ddr5_structs::AuxDevice&                                           supportDeviceBytes(const SupportDevice);
  std::vector<std::pair<ModuleDeviceRole, ddr5_structs::AuxDevice*>> moduleDeviceBytes();
  std::string                                                        moduleTypeDescription() const;
  void                                                               copyFirstSDRAMToSecond();
};

#endif  // DDR5SPD_H
