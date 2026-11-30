#include "ddr5spd.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "bitfield.h"
#include "utilities.h"

using namespace ddr5_structs;
using bitfield::bits;
using bitfield::decodeField;
using bitfield::encodeField;
using bitfield::setBits;

DDR5SPD::DDR5SPD(SPD_Struct value)
    : spdStruct(value),
      firstSDRAM(spdStruct, 0),
      secondSDRAM(spdStruct, 1),
      expoBundle(spdStruct.xmpExpoBlock.hybrid.expo_struct),
      xmpBundle(spdStruct.xmpExpoBlock.xmpOnly, expoBundle) {}

DDR5SPD::DDR5SPD(SPD_Struct value, QByteArray extraBytesIn)
    : spdStruct(value),
      firstSDRAM(spdStruct, 0),
      secondSDRAM(spdStruct, 1),
      expoBundle(spdStruct.xmpExpoBlock.hybrid.expo_struct),
      xmpBundle(spdStruct.xmpExpoBlock.xmpOnly, expoBundle),
      extraBytes(extraBytesIn) {}

unsigned short DDR5SPD::getMinCycleTime() const {
  return spdStruct.minCycleTime;
}

void DDR5SPD::setMinCycleTime(const unsigned short value) {
  spdStruct.minCycleTime = value;
}

unsigned short DDR5SPD::getMaxCycleTime() const {
  return spdStruct.maxCycleTime;
}

void DDR5SPD::setMaxCycleTime(const unsigned short value) {
  spdStruct.maxCycleTime = value;
}

unsigned int DDR5SPD::getFrequency() const {
  return utilities::CycleTimeToFrequencyDDR5(getMinCycleTime());
}

unsigned int DDR5SPD::getMT() const {
  return getFrequency() * 2;
}

void DDR5SPD::setCLSupported(const int cl, const bool supported) {
  utilities::SetCLSupportedDDR5(spdStruct.clSupported, cl, supported);
}

bool DDR5SPD::getCLSupported(const int cl) const {
  return utilities::IsCLSupportedDDR5(spdStruct.clSupported, cl);
}

unsigned short DDR5SPD::gettAA() const {
  return spdStruct.tAA;
}

void DDR5SPD::settAA(const unsigned short value) {
  spdStruct.tAA = value;
}

unsigned short DDR5SPD::gettRCD() const {
  return spdStruct.tRCD;
}

void DDR5SPD::settRCD(const unsigned short value) {
  spdStruct.tRCD = value;
}

unsigned short DDR5SPD::gettRP() const {
  return spdStruct.tRP;
}

void DDR5SPD::settRP(const unsigned short value) {
  spdStruct.tRP = value;
}

unsigned short DDR5SPD::gettRAS() const {
  return spdStruct.tRAS;
}

void DDR5SPD::settRAS(const unsigned short value) {
  spdStruct.tRAS = value;
}

unsigned short DDR5SPD::gettRC() const {
  return spdStruct.tRC;
}

void DDR5SPD::settRC(const unsigned short value) {
  spdStruct.tRC = value;
}

unsigned short DDR5SPD::gettWR() const {
  return spdStruct.tWR;
}

void DDR5SPD::settWR(const unsigned short value) {
  spdStruct.tWR = value;
}

unsigned short DDR5SPD::gettRFC1_slr() const {
  return spdStruct.tRFC1_slr;
}

void DDR5SPD::settRFC1_slr(const unsigned short value) {
  spdStruct.tRFC1_slr = value;
}

unsigned short DDR5SPD::gettRFC2_slr() const {
  return spdStruct.tRFC2_slr;
}

void DDR5SPD::settRFC2_slr(const unsigned short value) {
  spdStruct.tRFC2_slr = value;
}

unsigned short DDR5SPD::gettRFCsb_slr() const {
  return spdStruct.tRFCsb_slr;
}

void DDR5SPD::settRFCsb_slr(const unsigned short value) {
  spdStruct.tRFCsb_slr = value;
}

unsigned short DDR5SPD::gettRFC1_dlr() const {
  return spdStruct.tRFC1_dlr;
}

void DDR5SPD::settRFC1_dlr(const unsigned short value) {
  spdStruct.tRFC1_dlr = value;
}

unsigned short DDR5SPD::gettRFC2_dlr() const {
  return spdStruct.tRFC2_dlr;
}

void DDR5SPD::settRFC2_dlr(const unsigned short value) {
  spdStruct.tRFC2_dlr = value;
}

unsigned short DDR5SPD::gettRFCsb_dlr() const {
  return spdStruct.tRFCsb_dlr;
}

void DDR5SPD::settRFCsb_dlr(const unsigned short value) {
  spdStruct.tRFCsb_dlr = value;
}

unsigned short DDR5SPD::gettRRD_L() const {
  return spdStruct.tRRD_L;
}

void DDR5SPD::settRRD_L(const unsigned short value) {
  spdStruct.tRRD_L = value;
}

unsigned short DDR5SPD::gettRRD_L_lowerLimit() const {
  return spdStruct.tRRD_L_lowerLimit;
}

void DDR5SPD::settRRD_L_lowerLimit(const unsigned short value) {
  spdStruct.tRRD_L_lowerLimit = utilities::CheckedByte(value, "tRRD_L lower limit");
}

unsigned short DDR5SPD::gettCCD_L() const {
  return spdStruct.tCCD_L;
}

void DDR5SPD::settCCD_L(const unsigned short value) {
  spdStruct.tCCD_L = value;
}

unsigned short DDR5SPD::gettCCD_L_lowerLimit() const {
  return spdStruct.tCCD_L_lowerLimit;
}

void DDR5SPD::settCCD_L_lowerLimit(const unsigned short value) {
  spdStruct.tCCD_L_lowerLimit = utilities::CheckedByte(value, "tCCD_L lower limit");
}

unsigned short DDR5SPD::gettCCD_L_WR() const {
  return spdStruct.tCCD_L_WR;
}

void DDR5SPD::settCCD_L_WR(const unsigned short value) {
  spdStruct.tCCD_L_WR = value;
}

unsigned short DDR5SPD::gettCCD_L_WR_lowerLimit() const {
  return spdStruct.tCCD_L_WR_lowerLimit;
}

void DDR5SPD::settCCD_L_WR_lowerLimit(const unsigned short value) {
  spdStruct.tCCD_L_WR_lowerLimit = utilities::CheckedByte(value, "tCCD_L_WR lower limit");
}

unsigned short DDR5SPD::gettCCD_L_WR2() const {
  return spdStruct.tCCD_L_WR2;
}

void DDR5SPD::settCCD_L_WR2(const unsigned short value) {
  spdStruct.tCCD_L_WR2 = value;
}

unsigned short DDR5SPD::gettCCD_L_WR2_lowerLimit() const {
  return spdStruct.tCCD_L_WR2_lowerLimit;
}

void DDR5SPD::settCCD_L_WR2_lowerLimit(const unsigned short value) {
  spdStruct.tCCD_L_WR2_lowerLimit = utilities::CheckedByte(value, "tCCD_L_WR2 lower limit");
}

unsigned short DDR5SPD::gettFAW() const {
  return spdStruct.tFAW;
}

void DDR5SPD::settFAW(const unsigned short value) {
  spdStruct.tFAW = value;
}

unsigned short DDR5SPD::gettFAW_lowerLimit() const {
  return spdStruct.tFAW_lowerLimit;
}

void DDR5SPD::settFAW_lowerLimit(const unsigned short value) {
  spdStruct.tFAW_lowerLimit = utilities::CheckedByte(value, "tFAW lower limit");
}

unsigned short DDR5SPD::gettCCD_L_WTR() const {
  return spdStruct.tCCD_L_WTR;
}

void DDR5SPD::settCCD_L_WTR(const unsigned short value) {
  spdStruct.tCCD_L_WTR = value;
}

unsigned short DDR5SPD::gettCCD_L_WTR_lowerLimit() const {
  return spdStruct.tCCD_L_WTR_lowerLimit;
}

void DDR5SPD::settCCD_L_WTR_lowerLimit(const unsigned short value) {
  spdStruct.tCCD_L_WTR_lowerLimit = utilities::CheckedByte(value, "tCCD_L_WTR lower limit");
}

unsigned short DDR5SPD::gettCCD_S_WTR() const {
  return spdStruct.tCCD_S_WTR;
}

void DDR5SPD::settCCD_S_WTR(const unsigned short value) {
  spdStruct.tCCD_S_WTR = value;
}

unsigned short DDR5SPD::gettCCD_S_WTR_lowerLimit() const {
  return spdStruct.tCCD_S_WTR_lowerLimit;
}

void DDR5SPD::settCCD_S_WTR_lowerLimit(const unsigned short value) {
  spdStruct.tCCD_S_WTR_lowerLimit = utilities::CheckedByte(value, "tCCD_S_WTR lower limit");
}

unsigned short DDR5SPD::gettRTP() const {
  return spdStruct.tRTP;
}

void DDR5SPD::settRTP(const unsigned short value) {
  spdStruct.tRTP = value;
}

unsigned short DDR5SPD::gettRTP_lowerLimit() const {
  return spdStruct.tRTP_lowerLimit;
}

void DDR5SPD::settRTP_lowerLimit(const unsigned short value) {
  spdStruct.tRTP_lowerLimit = utilities::CheckedByte(value, "tRTP lower limit");
}

unsigned short DDR5SPD::gettCCD_M() const {
  return spdStruct.tCCD_M;
}

void DDR5SPD::settCCD_M(const unsigned short value) {
  spdStruct.tCCD_M = value;
}

unsigned short DDR5SPD::gettCCD_M_lowerLimit() const {
  return spdStruct.tCCD_M_lowerLimit;
}

void DDR5SPD::settCCD_M_lowerLimit(const unsigned short value) {
  spdStruct.tCCD_M_lowerLimit = utilities::CheckedByte(value, "tCCD_M lower limit");
}

unsigned short DDR5SPD::gettCCD_M_WR() const {
  return spdStruct.tCCD_M_WR;
}

void DDR5SPD::settCCD_M_WR(const unsigned short value) {
  spdStruct.tCCD_M_WR = value;
}

unsigned short DDR5SPD::gettCCD_M_WR_lowerLimit() const {
  return spdStruct.tCCD_M_WR_lowerLimit;
}

void DDR5SPD::settCCD_M_WR_lowerLimit(const unsigned short value) {
  spdStruct.tCCD_M_WR_lowerLimit = utilities::CheckedByte(value, "tCCD_M_WR lower limit");
}

unsigned short DDR5SPD::gettCCD_M_WTR() const {
  return spdStruct.tCCD_M_WTR;
}

void DDR5SPD::settCCD_M_WTR(const unsigned short value) {
  spdStruct.tCCD_M_WTR = value;
}

unsigned short DDR5SPD::gettCCD_M_WTR_lowerLimit() const {
  return spdStruct.tCCD_M_WTR_lowerLimit;
}

void DDR5SPD::settCCD_M_WTR_lowerLimit(const unsigned short value) {
  spdStruct.tCCD_M_WTR_lowerLimit = utilities::CheckedByte(value, "tCCD_M_WTR lower limit");
}

// Byte 5: bits 7-5 column address bits, bits 4-0 row address bits.
// Byte 6: bits 7-5 device width. Byte 7: bits 7-5 bank groups, bits 2-0 banks
// per bank group. Getters return 0 for encodings the spec reserves; setters
// ignore values that have no encoding.
unsigned char DDR5SPD::getManufacturingYear() const {
  // BCD, e.g. 0x22 = 2022
  return utilities::convert_date_byte(spdStruct.manufactureDate[0]);
}

void DDR5SPD::setManufacturingYear(const unsigned short value) {
  spdStruct.manufactureDate[0] = utilities::convert_to_date_byte(std::min<unsigned short>(value, maxManufacturingYear));
}

unsigned char DDR5SPD::getManufacturingWeek() const {
  return utilities::convert_date_byte(spdStruct.manufactureDate[1]);
}

void DDR5SPD::setManufacturingWeek(const unsigned short value) {
  spdStruct.manufactureDate[1] = utilities::convert_to_date_byte(std::min<unsigned short>(value, maxManufacturingWeek));
}

std::string DDR5SPD::getPartNumber() const {
  return utilities::GetCString(spdStruct.modulePartnumber, partNumberSize);
}

void DDR5SPD::setPartNumber(const std::string partNumber) {
  // Pads with 0s, although JEDEC recommends spaces.
  utilities::SetCString(partNumber, partNumberSize, spdStruct.modulePartnumber);
}

unsigned short DDR5SPD::calculateJedecCRC() const {
  return utilities::Crc16(reinterpret_cast<const unsigned char*>(&spdStruct), jedecBlockSize - 2);
}

unsigned short DDR5SPD::getCRC() const {
  return spdStruct.checksum;
}

void DDR5SPD::setCRC(const unsigned short value) {
  spdStruct.checksum = value;
}

void DDR5SPD::fixCRC() {
  setCRC(calculateJedecCRC());
}

void DDR5SPD::fixAllCRCs() {
  fixCRC();
  if (isXMPPresent()) {
    xmpBundle.fixCRCs();
  }
  if (isEXPOPresent()) {
    expoBundle.fixCRC();
  }
}

bool DDR5SPD::isXMPPresent() const {
  return xmpBundle.isMagicPresent();
}

bool DDR5SPD::isEXPOPresent() const {
  return expoBundle.isMagicPresent();
}

void DDR5SPD::createEXPOBlock() {
  xmpBundle.setXMP3Enabled(false);
  xmpBundle.setXMP3ProfileName("");
  expoBundle.resetAndCreateSample();
}

bool DDR5SPD::isCRCValid() const {
  return (calculateJedecCRC() == spdStruct.checksum);
}

std::unique_ptr<DDR5SPD> DDR5SPD::fromBytes(const QByteArray& bytes, SPDLoadError& error) {
  const qsizetype size = bytes.size();
  if (size != static_cast<qsizetype>(eepromBaseSize) && size != static_cast<qsizetype>(eepromExtendedSize)) {
    error = SPDLoadError::InvalidSize;
    return nullptr;
  }

  SPD_Struct raw;
  std::memcpy(&raw, bytes.constData(), sizeof(raw));
  if (raw.memoryType != 0x12) {
    error = SPDLoadError::NotDDR5;
    return nullptr;
  }

  error = SPDLoadError::None;
  return std::make_unique<DDR5SPD>(raw, bytes.mid(eepromBaseSize));
}

QByteArray DDR5SPD::getBytes() const {
  QByteArray res(reinterpret_cast<const char*>(&spdStruct), eepromBaseSize);

  if (extraBytes.length() != 0) {
    res.append(extraBytes);
  }

  return res;
}

FormFactor DDR5SPD::getFormFactor() const {
  return formFactorMap[spdStruct.moduleType & 0xF];
}

void DDR5SPD::setFormFactor(const FormFactor value) {
  int val = std::distance(formFactorMap.begin(), std::find(formFactorMap.begin(), formFactorMap.end(), value));

  spdStruct.moduleType = ((spdStruct.moduleType & 0xF0) | (val & 0xF));
}

unsigned short DDR5SPD::getVPP() const {
  if (spdStruct.voltageVPP == 0x00) {
    return 180;
  }

  return 0;
}

void DDR5SPD::setVPP(const unsigned short vpp) {
  if (vpp == 180) {
    spdStruct.voltageVPP = 0x00;
  }
}

unsigned short DDR5SPD::getVDD() const {
  if (spdStruct.voltageVDD == 0x00) {
    return 110;
  }

  return 0;
}

void DDR5SPD::setVDD(const unsigned short vdd) {
  if (vdd == 110) {
    spdStruct.voltageVDD = 0x00;
  }
}

unsigned short DDR5SPD::getVDDQ() const {
  if (spdStruct.voltageVDDQ == 0x00) {
    return 110;
  }

  return 0;
}

void DDR5SPD::setVDDQ(const unsigned short vddq) {
  if (vddq == 110) {
    spdStruct.voltageVDDQ = 0x00;
  }
}

bool DDR5SPD::isStandardTimings() const {
  return spdStruct.sdramTimming == 0x0;
}

void DDR5SPD::setStandardTimings(const bool val) {
  if (val) {
    spdStruct.sdramTimming = 0x0;
  } else {
    spdStruct.sdramTimming = 0x1;
  }
}

// ---------------------------------------------------------------------------
// Fields from JESD400-5D (Release 1.4). Bit layouts are in ddr5spd_structs.h.
// ---------------------------------------------------------------------------

unsigned short DDR5SPD::getSPDDeviceSize() const {
  switch (bits(spdStruct.bytesUsed, 4, 3)) {
    case 1:
      return 256;
    case 2:
      return 512;
    case 3:
      return 1024;
    case 4:
      return 2048;
    default:
      return 0;  // undefined or reserved
  }
}

unsigned char DDR5SPD::getBetaLevel() const {
  return (bits(spdStruct.bytesUsed, 7, 1) << 4) | bits(spdStruct.bytesUsed, 0, 4);
}

unsigned char DDR5SPD::getBaseRevision() const {
  return spdStruct.revision_BaseConfig;
}

void DDR5SPD::setBaseRevision(const unsigned char value) {
  spdStruct.revision_BaseConfig = value;
}

unsigned char DDR5SPD::getModuleRevision() const {
  return spdStruct.revision_CommonBytes;
}

void DDR5SPD::setModuleRevision(const unsigned char value) {
  spdStruct.revision_CommonBytes = value;
}

HybridMedia DDR5SPD::getHybridMedia() const {
  if (!utilities::GetBit(spdStruct.moduleType, 7)) {
    return HybridMedia::None;
  }
  switch (bits(spdStruct.moduleType, 4, 3)) {
    case 1:
      return HybridMedia::NVDIMM_N;
    case 2:
      return HybridMedia::NVDIMM_P;
    default:
      return HybridMedia::Reserved;
  }
}

void DDR5SPD::setHybridMedia(const HybridMedia value) {
  switch (value) {
    case HybridMedia::None:
      setBits(spdStruct.moduleType, 4, 4, 0x0);
      break;
    case HybridMedia::NVDIMM_N:
      setBits(spdStruct.moduleType, 4, 4, 0x9);  // hybrid bit + 001
      break;
    case HybridMedia::NVDIMM_P:
      setBits(spdStruct.moduleType, 4, 4, 0xA);  // hybrid bit + 010
      break;
    default:
      break;
  }
}

// Byte 12
bool DDR5SPD::isSPPRPerBank() const {
  return utilities::GetBit(spdStruct.sdramBL32, 7);
}

void DDR5SPD::setSPPRPerBank(const bool value) {
  utilities::SetBit(spdStruct.sdramBL32, 7, value);
}

bool DDR5SPD::isSPPRUndoLockSupported() const {
  return utilities::GetBit(spdStruct.sdramBL32, 5);
}

void DDR5SPD::setSPPRUndoLockSupported(const bool value) {
  utilities::SetBit(spdStruct.sdramBL32, 5, value);
}

bool DDR5SPD::isBL32Supported() const {
  return utilities::GetBit(spdStruct.sdramBL32, 4);
}

void DDR5SPD::setBL32Supported(const bool value) {
  utilities::SetBit(spdStruct.sdramBL32, 4, value);
}

bool DDR5SPD::isMBISTPPRSupported() const {
  return utilities::GetBit(spdStruct.sdramBL32, 1);
}

void DDR5SPD::setMBISTPPRSupported(const bool value) {
  utilities::SetBit(spdStruct.sdramBL32, 1, value);
}

// Byte 13
bool DDR5SPD::isPASRSupported() const {
  return utilities::GetBit(spdStruct.sdramDutyCycle, 4);
}

void DDR5SPD::setPASRSupported(const bool value) {
  utilities::SetBit(spdStruct.sdramDutyCycle, 4, value);
}

DCAType DDR5SPD::getDCAType() const {
  return static_cast<DCAType>(bits(spdStruct.sdramDutyCycle, 0, 2));
}

void DDR5SPD::setDCAType(const DCAType value) {
  if (value != DCAType::Reserved) {
    setBits(spdStruct.sdramDutyCycle, 0, 2, static_cast<unsigned int>(value));
  }
}

// Byte 14
bool DDR5SPD::isPRACSupported() const {
  return utilities::GetBit(spdStruct.sdramFaultHandling, 4);
}

void DDR5SPD::setPRACSupported(const bool value) {
  utilities::SetBit(spdStruct.sdramFaultHandling, 4, value);
}

bool DDR5SPD::isWideTemperatureSenseSupported() const {
  return utilities::GetBit(spdStruct.sdramFaultHandling, 3);
}

void DDR5SPD::setWideTemperatureSenseSupported(const bool value) {
  utilities::SetBit(spdStruct.sdramFaultHandling, 3, value);
}

bool DDR5SPD::isWritebackSuppressionSupported() const {
  return utilities::GetBit(spdStruct.sdramFaultHandling, 2);
}

void DDR5SPD::setWritebackSuppressionSupported(const bool value) {
  utilities::SetBit(spdStruct.sdramFaultHandling, 2, value);
}

bool DDR5SPD::isWritebackSuppressionInMR15() const {
  return utilities::GetBit(spdStruct.sdramFaultHandling, 1);
}

void DDR5SPD::setWritebackSuppressionInMR15(const bool value) {
  utilities::SetBit(spdStruct.sdramFaultHandling, 1, value);
}

bool DDR5SPD::isBoundedFaultSupported() const {
  return utilities::GetBit(spdStruct.sdramFaultHandling, 0);
}

void DDR5SPD::setBoundedFaultSupported(const bool value) {
  utilities::SetBit(spdStruct.sdramFaultHandling, 0, value);
}

// Bytes 194-213, 240-243
AuxDevice& DDR5SPD::supportDeviceBytes(const SupportDevice device) {
  AuxDevice* const devices[] = {&spdStruct.spdHub, &spdStruct.pmic0, &spdStruct.pmic1, &spdStruct.pmic2, &spdStruct.thermalSensor};
  return *devices[static_cast<size_t>(device)];
}

DeviceInfo DDR5SPD::getSupportDevice(const SupportDevice device) const {
  return deviceInfo(const_cast<DDR5SPD*>(this)->supportDeviceBytes(device));
}

void DDR5SPD::setSupportDevice(const SupportDevice device, const DeviceInfo& info) {
  storeDeviceInfo(info, supportDeviceBytes(device));
}

// Byte 229
bool DDR5SPD::isVinBulkFuseInstalled() const {
  return utilities::GetBit(spdStruct.additionalSupportDevices, 0);
}

void DDR5SPD::setVinBulkFuseInstalled(const bool value) {
  utilities::SetBit(spdStruct.additionalSupportDevices, 0, value);
}

bool DDR5SPD::isVinBulkTVSInstalled() const {
  return utilities::GetBit(spdStruct.additionalSupportDevices, 1);
}

void DDR5SPD::setVinBulkTVSInstalled(const bool value) {
  utilities::SetBit(spdStruct.additionalSupportDevices, 1, value);
}

bool DDR5SPD::isVinMgmtTVSInstalled() const {
  return utilities::GetBit(spdStruct.additionalSupportDevices, 2);
}

void DDR5SPD::setVinMgmtTVSInstalled(const bool value) {
  utilities::SetBit(spdStruct.additionalSupportDevices, 2, value);
}

// Byte 233
OperatingTemperatureRange DDR5SPD::getOperatingTemperatureRange() const {
  const unsigned char code = bits(spdStruct.dimmAttributes, 4, 4);
  return code < operatingTemperatureRangeMap.size() ? operatingTemperatureRangeMap[code] : OperatingTemperatureRange::Reserved;
}

void DDR5SPD::setOperatingTemperatureRange(const OperatingTemperatureRange value) {
  if (value != OperatingTemperatureRange::Reserved) {
    setBits(spdStruct.dimmAttributes, 4, 4, static_cast<unsigned int>(value));
  }
}

bool DDR5SPD::hasHeatSpreader() const {
  return utilities::GetBit(spdStruct.dimmAttributes, 2);
}

void DDR5SPD::setHeatSpreader(const bool value) {
  utilities::SetBit(spdStruct.dimmAttributes, 2, value);
}

// The 3-bit rows code is split: bit 3 is its MSB, bits 1-0 its LSBs.
// Codes 1, 2, 3, 4 mean 1, 2, 4, 3 rows.
unsigned short DDR5SPD::getDRAMRows() const {
  const unsigned char code = (bits(spdStruct.dimmAttributes, 3, 1) << 2) | bits(spdStruct.dimmAttributes, 0, 2);
  switch (code) {
    case 1:
      return 1;
    case 2:
      return 2;
    case 3:
      return 4;
    case 4:
      return 3;
    default:
      return 0;  // undefined or reserved
  }
}

void DDR5SPD::setDRAMRows(const unsigned short rows) {
  unsigned int code;
  switch (rows) {
    case 1:
      code = 1;
      break;
    case 2:
      code = 2;
      break;
    case 4:
      code = 3;
      break;
    case 3:
      code = 4;
      break;
    default:
      return;
  }
  setBits(spdStruct.dimmAttributes, 3, 1, code >> 2);
  setBits(spdStruct.dimmAttributes, 0, 2, code & 0x3);
}

// Byte 3: the overlay schemas in JESD400-5D section 4, indexed by module type.
namespace {
constexpr std::array<ModuleAnnex, 16> moduleAnnexByType{
    ModuleAnnex::Unknown,    ModuleAnnex::Registered,      ModuleAnnex::Unbuffered, ModuleAnnex::Unbuffered, ModuleAnnex::Registered,   ModuleAnnex::Unbuffered,
    ModuleAnnex::Unbuffered, ModuleAnnex::MultiplexedRank, ModuleAnnex::CAMM2,      ModuleAnnex::Unknown,    ModuleAnnex::Differential, ModuleAnnex::SolderDown,
    ModuleAnnex::Unknown,    ModuleAnnex::Unknown,         ModuleAnnex::Unknown,    ModuleAnnex::Unknown};
}  // namespace

ModuleAnnex DDR5SPD::getModuleAnnex() const {
  switch (getHybridMedia()) {
    case HybridMedia::None:
      return moduleAnnexByType[spdStruct.moduleType & 0xF];
    case HybridMedia::NVDIMM_N:
      return ModuleAnnex::NVDIMM_N;
    case HybridMedia::NVDIMM_P:
      return ModuleAnnex::NVDIMM_P;
    default:
      return ModuleAnnex::Unknown;
  }
}

bool DDR5SPD::usesUnbufferedAnnex() const {
  return getModuleAnnex() == ModuleAnnex::Unbuffered;
}

bool DDR5SPD::isRegistered() const {
  return getModuleAnnex() == ModuleAnnex::Registered;
}

bool DDR5SPD::hasRegisteringClockDriver() const {
  return isRegistered() || getModuleAnnex() == ModuleAnnex::MultiplexedRank;
}

// Bytes 240-243 and 244-247 of each annex that lists devices there.
std::vector<std::pair<ModuleDeviceRole, AuxDevice*>> DDR5SPD::moduleDeviceBytes() {
  ModuleSpecificUnion& annex = spdStruct.moduleSpecific;
  switch (getModuleAnnex()) {
    case ModuleAnnex::Unbuffered:
      return {
          {ModuleDeviceRole::ClockDriver, &annex.unbuffered.clockDriver}
      };
    case ModuleAnnex::CAMM2:
      return {
          {ModuleDeviceRole::ClockDriver0, &annex.camm2.clockDriver[0]},
          {ModuleDeviceRole::ClockDriver1, &annex.camm2.clockDriver[1]}
      };
    case ModuleAnnex::Registered:
      return {
          {ModuleDeviceRole::RegisteringClockDriver, &annex.registered.registers.registeringClockDriver},
          {ModuleDeviceRole::DataBuffer,             &annex.registered.registers.dataBuffer            }
      };
    case ModuleAnnex::MultiplexedRank:
      return {
          {ModuleDeviceRole::MultiplexRegisteringClockDriver, &annex.multiplexedRank.registers.registeringClockDriver},
          {ModuleDeviceRole::MultiplexDataBuffer,             &annex.multiplexedRank.registers.dataBuffer            }
      };
    case ModuleAnnex::Differential:
      return {
          {ModuleDeviceRole::DifferentialMemoryBuffer, &annex.differential.differentialMemoryBuffer}
      };
    default:
      return {};
  }
}

std::vector<ModuleDevice> DDR5SPD::getModuleDevices() const {
  std::vector<ModuleDevice> devices;
  for (const auto& [role, bytes] : const_cast<DDR5SPD*>(this)->moduleDeviceBytes()) {
    const DeviceInfo info = deviceInfo(*bytes);
    devices.push_back({role, info, moduleDeviceTypeName(role, info.type)});
  }
  return devices;
}

void DDR5SPD::setModuleDevice(const size_t index, const DeviceInfo& info) {
  const std::vector<std::pair<ModuleDeviceRole, AuxDevice*>> devices = moduleDeviceBytes();
  if (index >= devices.size()) {
    throw std::out_of_range("Module device " + std::to_string(index) + " doesn't exist; this module lists " + std::to_string(devices.size()) + "; " +
                            moduleTypeDescription());
  }
  storeDeviceInfo(info, *devices[index].second);
}

// CUDIMM/CSODIMM: bytes 244-246. CAMM2: bytes 256-258 and 259-261.
unsigned int DDR5SPD::getClockDriverCount() const {
  const FormFactor formFactor = getFormFactor();
  if (usesUnbufferedAnnex() && (formFactor == FormFactor::CUDIMM || formFactor == FormFactor::CSODIMM)) {
    return 1;
  }
  return getModuleAnnex() == ModuleAnnex::CAMM2 ? camm2ClockDrivers : 0;
}

bool DDR5SPD::hasClockDriver() const {
  return getClockDriverCount() > 0;
}

ClockDriverControlStruct& DDR5SPD::clockDriverControl(const unsigned int index) {
  requireAnnex(index < getClockDriverCount(), ("Clock driver " + std::to_string(index)).c_str());
  if (getModuleAnnex() == ModuleAnnex::CAMM2) {
    return spdStruct.moduleSpecific.camm2.clockDriverControl[index];
  }
  return spdStruct.moduleSpecific.unbuffered.clockDriverControl;
}

ClockDriverSettings DDR5SPD::clockDriverSettings(const unsigned int index) {
  return ClockDriverSettings(clockDriverControl(index));
}

// The returned settings are const, so the const_cast never lets the bytes change.
const ClockDriverSettings DDR5SPD::clockDriverSettings(const unsigned int index) const {
  return const_cast<DDR5SPD*>(this)->clockDriverSettings(index);
}

RegisteredAnnex DDR5SPD::registeredAnnex() {
  requireAnnex(isRegistered(), "Registered module bytes 240-447 (RDIMM, LRDIMM)");
  return RegisteredAnnex(spdStruct.moduleSpecific.registered);
}

const RegisteredAnnex DDR5SPD::registeredAnnex() const {
  return const_cast<DDR5SPD*>(this)->registeredAnnex();
}

MultiplexedRankAnnex DDR5SPD::multiplexedRankAnnex() {
  requireAnnex(getModuleAnnex() == ModuleAnnex::MultiplexedRank, "Multiplexed rank module bytes 240-447 (MRDIMM)");
  return MultiplexedRankAnnex(spdStruct.moduleSpecific.multiplexedRank);
}

const MultiplexedRankAnnex DDR5SPD::multiplexedRankAnnex() const {
  return const_cast<DDR5SPD*>(this)->multiplexedRankAnnex();
}

// RDIMM, LRDIMM and MRDIMM share the layout of bytes 240-255.
RCDControlWords DDR5SPD::rcdControlWords() {
  requireAnnex(hasRegisteringClockDriver(), "Registering clock driver control words (RDIMM, LRDIMM, MRDIMM)");
  ModuleSpecificUnion& annex = spdStruct.moduleSpecific;
  return RCDControlWords(isRegistered() ? annex.registered.registers : annex.multiplexedRank.registers);
}

const RCDControlWords DDR5SPD::rcdControlWords() const {
  return const_cast<DDR5SPD*>(this)->rcdControlWords();
}

void DDR5SPD::requireAnnex(const bool available, const char* what) const {
  if (!available) {
    throw std::logic_error(std::string(what) + " doesn't exist on this module; " + moduleTypeDescription());
  }
}

std::string DDR5SPD::moduleTypeDescription() const {
  return "module type code is " + std::to_string(spdStruct.moduleType & 0xF) + ", hybrid code " + std::to_string(spdStruct.moduleType >> 4);
}

// Byte 193 bits 2-0.
HashingSequence DDR5SPD::getHashingSequence() const {
  const unsigned char code = bits(spdStruct.hashingSequence, 0, 3);
  return code <= 1 ? static_cast<HashingSequence>(code) : HashingSequence::Reserved;
}

void DDR5SPD::setHashingSequence(const HashingSequence value) {
  if (value != HashingSequence::Reserved) {
    setBits(spdStruct.hashingSequence, 0, 3, static_cast<unsigned int>(value));
  }
}

// Byte 230 bits 4-0; byte 231 bits 7-4 back, bits 3-0 front.
unsigned char DDR5SPD::getNominalHeightCode() const {
  return bits(spdStruct.moduleHeight, 0, 5);
}

void DDR5SPD::setNominalHeightCode(const unsigned char code) {
  if (code <= maxNominalHeightCode) {
    setBits(spdStruct.moduleHeight, 0, 5, code);
  }
}

unsigned char DDR5SPD::getMaximumThicknessCode(const ModuleSide side) const {
  return bits(spdStruct.moduleMaxThickness, side == ModuleSide::Back ? 4 : 0, 4);
}

void DDR5SPD::setMaximumThicknessCode(const ModuleSide side, const unsigned char code) {
  if (code <= maxThicknessCode) {
    setBits(spdStruct.moduleMaxThickness, side == ModuleSide::Back ? 4 : 0, 4, code);
  }
}

// Byte 232: bits 7-5 revision, bits 4-0 design. ZZ is coded as 0xFF.
std::string rawCardDesignName(unsigned char design) {
  static const std::vector<std::string> names{"A", "B", "C", "D", "E", "F",  "G",  "H",  "J",  "K",  "L",  "M",  "N",  "P",  "R",
                                              "T", "U", "V", "W", "Y", "AA", "AB", "AC", "AD", "AE", "AF", "AG", "AH", "AJ", "AK"};
  if (design == rawCardDesignNone) {
    return "ZZ";
  }
  return design < names.size() ? names[design] : "";
}

RawCard DDR5SPD::getReferenceRawCard() const {
  return {bits(spdStruct.refRawCard, 0, 5), bits(spdStruct.refRawCard, 5, 3)};
}

void DDR5SPD::setReferenceRawCard(const RawCard& rawCard) {
  if (rawCard.design == rawCardDesignNone) {
    spdStruct.refRawCard = 0xFF;
  } else if (!rawCardDesignName(rawCard.design).empty() && rawCard.revision <= maxRawCardRevision) {
    spdStruct.refRawCard = static_cast<unsigned char>((rawCard.revision << 5) | rawCard.design);
  }
}

// Byte 234: bit 6 rank mix, bits 5-3 package ranks minus one.
unsigned short DDR5SPD::getPackageRanks() const {
  return bits(spdStruct.moduleOrganization, 3, 3) + 1;
}

void DDR5SPD::setPackageRanks(const unsigned short ranks) {
  if (ranks >= 1 && ranks <= 8) {
    setBits(spdStruct.moduleOrganization, 3, 3, ranks - 1);
  }
}

bool DDR5SPD::isAsymmetrical() const {
  return utilities::GetBit(spdStruct.moduleOrganization, 6);
}

void DDR5SPD::setAsymmetrical(const bool asymmetrical) {
  if (asymmetrical == isAsymmetrical()) {
    return;
  }
  utilities::SetBit(spdStruct.moduleOrganization, 6, asymmetrical);
  if (asymmetrical) {
    copyFirstSDRAMToSecond();
  } else {
    secondSDRAM.clear();
  }
}

void DDR5SPD::copyFirstSDRAMToSecond() {
  spdStruct.sdramPackage[1] = spdStruct.sdramPackage[0];
  for (auto& level : spdStruct.refreshManagement) {
    level[1] = level[0];
  }
}

// Byte 235: bits 7-5 sub-channels, 4-3 bus width extension, 2-0 primary width.
namespace {
constexpr std::array<unsigned short, 4> subChannelsMap{1, 2, 4, 8};
constexpr std::array<unsigned short, 3> busWidthExtensionMap{0, 4, 8};
constexpr std::array<unsigned short, 4> primaryBusWidthMap{8, 16, 32, 64};
}  // namespace

unsigned short DDR5SPD::getSubChannels() const {
  return decodeField(subChannelsMap, bits(spdStruct.memoryChannelBusWidth, 5, 3));
}

void DDR5SPD::setSubChannels(const unsigned short value) {
  const int code = encodeField(subChannelsMap, value);
  if (code >= 0) {
    setBits(spdStruct.memoryChannelBusWidth, 5, 3, code);
  }
}

unsigned short DDR5SPD::getPrimaryBusWidth() const {
  return decodeField(primaryBusWidthMap, bits(spdStruct.memoryChannelBusWidth, 0, 3));
}

void DDR5SPD::setPrimaryBusWidth(const unsigned short value) {
  const int code = encodeField(primaryBusWidthMap, value);
  if (code >= 0) {
    setBits(spdStruct.memoryChannelBusWidth, 0, 3, code);
  }
}

unsigned short DDR5SPD::getBusWidthExtension() const {
  return decodeField(busWidthExtensionMap, bits(spdStruct.memoryChannelBusWidth, 3, 2));
}

void DDR5SPD::setBusWidthExtension(const unsigned short value) {
  const int code = encodeField(busWidthExtensionMap, value);
  if (code >= 0) {
    setBits(spdStruct.memoryChannelBusWidth, 3, 2, code);
  }
}

// Bytes 512-513 and 552-553 (Tables 165 and 167) carry a parity bit.
unsigned short DDR5SPD::getModuleManufacturer() const {
  return spdStruct.moduleManufacturer;
}

void DDR5SPD::setModuleManufacturer(const unsigned short id) {
  if (id != getModuleManufacturer()) {
    spdStruct.moduleManufacturer = withJEP106Parity(id);
  }
}

unsigned char DDR5SPD::getManufacturingLocation() const {
  return spdStruct.manufactureLocation;
}

void DDR5SPD::setManufacturingLocation(const unsigned char value) {
  spdStruct.manufactureLocation = value;
}

unsigned int DDR5SPD::getSerialNumber() const {
  unsigned int serial = 0;
  for (const unsigned char byte : spdStruct.serialNumber) {
    serial = (serial << 8) | byte;
  }
  return serial;
}

void DDR5SPD::setSerialNumber(const unsigned int serial) {
  const size_t size = sizeof(spdStruct.serialNumber);
  for (size_t index = 0; index < size; index++) {
    spdStruct.serialNumber[index] = static_cast<unsigned char>(serial >> (8 * (size - 1 - index)));
  }
}

unsigned char DDR5SPD::getModuleRevisionCode() const {
  return spdStruct.moduleRevision;
}

void DDR5SPD::setModuleRevisionCode(const unsigned char value) {
  spdStruct.moduleRevision = value;
}

unsigned short DDR5SPD::getDRAMManufacturer() const {
  return spdStruct.dramManufacturer;
}

void DDR5SPD::setDRAMManufacturer(const unsigned short id) {
  if (id != getDRAMManufacturer()) {
    spdStruct.dramManufacturer = withJEP106Parity(id);
  }
}

unsigned char DDR5SPD::getDRAMStepping() const {
  return spdStruct.dramStepping;
}

void DDR5SPD::setDRAMStepping(const unsigned char value) {
  spdStruct.dramStepping = value;
}

// Section 21: a log starts with "_FL_", then an error type header (bits 7-6
// = 00 for a DRAM error log, bit 5 reserved) and, at +14, a timestamp. The
// date and time must be valid, which filters out chance anchor matches.
std::vector<size_t> DDR5SPD::findErrorLogs() const {
  constexpr size_t    endUserStart = 640;
  const auto*         spd = reinterpret_cast<const unsigned char*>(&spdStruct);
  std::vector<size_t> logs;

  for (size_t offset = endUserStart; offset + errorLogSize <= eepromBaseSize; offset++) {
    const unsigned char* log = spd + offset;
    if (hasErrorLogAnchor(log) && (log[4] & 0xE0) == 0 && decodeErrorLogTimestamp(log + 14).isValid()) {
      logs.push_back(offset);
    }
  }
  return logs;
}

std::vector<ErrorLog> DDR5SPD::getErrorLogs() const {
  const auto*           spd = reinterpret_cast<const unsigned char*>(&spdStruct);
  std::vector<ErrorLog> logs;
  for (const size_t offset : findErrorLogs()) {
    logs.push_back(decodeErrorLog(spd + offset, offset));
  }
  return logs;
}
