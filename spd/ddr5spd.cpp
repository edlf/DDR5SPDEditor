#include "ddr5spd.h"

#include <algorithm>
#include <cstring>

#include "utilities.h"

using namespace ddr5_structs;

namespace {

// Value of a bit-field code, or 0 if the spec reserves that code.
template <size_t N>
unsigned short decodeField(const std::array<unsigned short, N> &values, unsigned int code) {
  return code < N ? values[code] : 0;
}

// Bit-field code for a value, or -1 if the value has no encoding.
template <size_t N>
int encodeField(const std::array<unsigned short, N> &values, unsigned short value) {
  const auto it = std::find(values.begin(), values.end(), value);
  return it == values.end() ? -1 : static_cast<int>(it - values.begin());
}

}  // namespace

DDR5SPD::DDR5SPD(SPD_Struct value)
    : spdStruct(value), expoBundle(spdStruct.xmpExpoBlock.hybrid.expo_struct), xmpBundle(spdStruct.xmpExpoBlock.xmpOnly, isEXPOPresentStatic(value)) {
}

DDR5SPD::DDR5SPD(SPD_Struct value, QByteArray extraBytesIn)
    : spdStruct(value),
      expoBundle(spdStruct.xmpExpoBlock.hybrid.expo_struct),
      xmpBundle(spdStruct.xmpExpoBlock.xmpOnly, isEXPOPresentStatic(value)),
      extraBytes(extraBytesIn) {
}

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
  unsigned int frequency = static_cast<unsigned int>(1.0 / (getMinCycleTime() / utilities::S10E6));
  return utilities::round_frequency(frequency);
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
  spdStruct.tRRD_L_lowerLimit = value;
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
  spdStruct.tCCD_L_lowerLimit = value;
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
  spdStruct.tCCD_L_WR_lowerLimit = value;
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
  spdStruct.tCCD_L_WR2_lowerLimit = value;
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
  spdStruct.tFAW_lowerLimit = value;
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
  spdStruct.tCCD_L_WTR_lowerLimit = value;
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
  spdStruct.tCCD_S_WTR_lowerLimit = value;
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
  spdStruct.tRTP_lowerLimit = value;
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
  spdStruct.tCCD_M_lowerLimit = value;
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
  spdStruct.tCCD_M_WR_lowerLimit = value;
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
  spdStruct.tCCD_M_WTR_lowerLimit = value;
}

// Byte 5: bits 7-5 column address bits, bits 4-0 row address bits.
// Byte 6: bits 7-5 device width. Byte 7: bits 7-5 bank groups, bits 2-0 banks
// per bank group. Getters return 0 for encodings the spec reserves; setters
// ignore values that have no encoding.
unsigned short DDR5SPD::getBanksPerBankGroup() const {
  return decodeField(banksPerBankGroupBitsMap, spdStruct.firstBankGroups & 0x7);
}

void DDR5SPD::setBanksPerBankGroup(const unsigned short value) {
  const int code = encodeField(banksPerBankGroupBitsMap, value);
  if (code >= 0) {
    spdStruct.firstBankGroups = (spdStruct.firstBankGroups & 0xF8) | code;
  }
}

unsigned short DDR5SPD::getBankGroups() const {
  return decodeField(bankGroupsBitsMap, spdStruct.firstBankGroups >> 5);
}

void DDR5SPD::setBankGroups(const unsigned short value) {
  const int code = encodeField(bankGroupsBitsMap, value);
  if (code >= 0) {
    spdStruct.firstBankGroups = (spdStruct.firstBankGroups & 0x1F) | (code << 5);
  }
}

unsigned short DDR5SPD::getColumnAddresses() const {
  return decodeField(columnAddressBitsMap, spdStruct.firstAddressing >> 5);
}

void DDR5SPD::setColumnAddresses(const unsigned short value) {
  const int code = encodeField(columnAddressBitsMap, value);
  if (code >= 0) {
    spdStruct.firstAddressing = (spdStruct.firstAddressing & 0x1F) | (code << 5);
  }
}

unsigned short DDR5SPD::getRowAddresses() const {
  return decodeField(rowAddressBitsMap, spdStruct.firstAddressing & 0x1F);
}

void DDR5SPD::setRowAddresses(const unsigned short value) {
  const int code = encodeField(rowAddressBitsMap, value);
  if (code >= 0) {
    spdStruct.firstAddressing = (spdStruct.firstAddressing & 0xE0) | code;
  }
}

unsigned short DDR5SPD::getDeviceWidth() const {
  return decodeField(deviceWidthMap, spdStruct.firstIOWitdth >> 5);
}

void DDR5SPD::setDeviceWidth(const unsigned short value) {
  const int code = encodeField(deviceWidthMap, value);
  if (code >= 0) {
    spdStruct.firstIOWitdth = (spdStruct.firstIOWitdth & 0x1F) | (code << 5);
  }
}

char DDR5SPD::getManufacturingYear() const {
  // Year is represented in hex e.g. 0x22 = 2022
  return utilities::convert_date_byte(spdStruct.manufactureDate[0]);
}

void DDR5SPD::setManufacturingYear(const char value) {
  if (value > 99) {
    spdStruct.manufactureDate[0] = utilities::convert_to_date_byte(99);
  } else {
    spdStruct.manufactureDate[0] = utilities::convert_to_date_byte(value);
  }
}

char DDR5SPD::getManufacturingWeek() const {
  return utilities::convert_date_byte(spdStruct.manufactureDate[1]);
}

void DDR5SPD::setManufacturingWeek(const char value) {
  // 52 weeks in a year
  if (value > 52) {
    spdStruct.manufactureDate[1] = utilities::convert_to_date_byte(52);
  } else {
    spdStruct.manufactureDate[1] = utilities::convert_to_date_byte(value);
  }
}

std::string DDR5SPD::getPartNumber() const {
  // The field is 30 bytes and only NUL-terminated when shorter than that.
  const char *begin = spdStruct.modulePartnumber;
  return std::string(begin, std::find(begin, begin + partNumberSize, '\0'));
}

void DDR5SPD::setPartNumber(const std::string partNumber) {
  unsigned int stringLen = partNumber.size();

  // Check if string is too big
  if (stringLen > partNumberSize) {
    stringLen = partNumberSize;
  }

  std::string str = partNumber.substr(0, stringLen);

  // Copy substring to partnumber
  for (int index = 0; index < str.size(); ++index) {
    spdStruct.modulePartnumber[index] = str[index];
  }
  // Terminate string with 0's, although JEDEC recomends spaces
  for (int index = str.size(); index < partNumberSize; ++index) {
    spdStruct.modulePartnumber[index] = 0;
  }
}

unsigned short DDR5SPD::calculateJedecCRC() const {
  return utilities::Crc16(reinterpret_cast<const unsigned char *>(&spdStruct), jedecBlockSize - 2);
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

bool DDR5SPD::isCRCValid() const {
  return (calculateJedecCRC() == spdStruct.checksum);
}

std::unique_ptr<DDR5SPD> DDR5SPD::fromBytes(const QByteArray &bytes, SPDLoadError &error) {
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
  QByteArray res(reinterpret_cast<const char *>(&spdStruct), eepromBaseSize);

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

// Byte 4: bits 4-0 density per die, bits 7-5 dies per package.
Density DDR5SPD::getDensity() const {
  const unsigned int code = spdStruct.firstDensityPackage & 0x1F;
  return code < densityMap.size() ? densityMap[code] : Density::_0Gb;
}

void DDR5SPD::setDensity(const Density value) {
  const auto it = std::find(densityMap.begin(), densityMap.end(), value);
  if (it != densityMap.end()) {
    spdStruct.firstDensityPackage = (spdStruct.firstDensityPackage & 0xE0) | static_cast<unsigned char>(it - densityMap.begin());
  }
}

unsigned short DDR5SPD::gettAA_tick() const {
  return utilities::TimeToTicksDDR5(gettAA(), getMinCycleTime());
}

void DDR5SPD::settAA_tick(const unsigned short tick) {
  settAA(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRCD_tick() const {
  return utilities::TimeToTicksDDR5(gettRCD(), getMinCycleTime());
}

void DDR5SPD::settRCD_tick(const unsigned short tick) {
  settRCD(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRP_tick() const {
  return utilities::TimeToTicksDDR5(gettRP(), getMinCycleTime());
}

void DDR5SPD::settRP_tick(const unsigned short tick) {
  settRP(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRAS_tick() const {
  return utilities::TimeToTicksDDR5(gettRAS(), getMinCycleTime());
}

void DDR5SPD::settRAS_tick(const unsigned short tick) {
  settRAS(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRC_tick() const {
  return utilities::TimeToTicksDDR5(gettRC(), getMinCycleTime());
}

void DDR5SPD::settRC_tick(const unsigned short tick) {
  settRC(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettWR_tick() const {
  return utilities::TimeToTicksDDR5(gettWR(), getMinCycleTime());
}

void DDR5SPD::settWR_tick(const unsigned short tick) {
  settWR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRFC1_slr_tick() const {
  return utilities::TimeToTicksDDR5_RFC(gettRFC1_slr(), getMinCycleTime());
}

void DDR5SPD::settRFC1_slr_tick(const unsigned short tick) {
  settRFC1_slr(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRFC2_slr_tick() const {
  return utilities::TimeToTicksDDR5_RFC(gettRFC2_slr(), getMinCycleTime());
}

void DDR5SPD::settRFC2_slr_tick(const unsigned short tick) {
  settRFC2_slr(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRFCsb_slr_tick() const {
  return utilities::TimeToTicksDDR5_RFC(gettRFCsb_slr(), getMinCycleTime());
}

void DDR5SPD::settRFCsb_slr_tick(const unsigned short tick) {
  settRFCsb_slr(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRFC1_dlr_tick() const {
  return utilities::TimeToTicksDDR5_RFC(gettRFC1_dlr(), getMinCycleTime());
}

void DDR5SPD::settRFC1_dlr_tick(const unsigned short tick) {
  settRFC1_dlr(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRFC2_dlr_tick() const {
  return utilities::TimeToTicksDDR5_RFC(gettRFC2_dlr(), getMinCycleTime());
}

void DDR5SPD::settRFC2_dlr_tick(const unsigned short tick) {
  settRFC2_dlr(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRFCsb_dlr_tick() const {
  return utilities::TimeToTicksDDR5(gettRFCsb_dlr() * 1000, getMinCycleTime());
}

void DDR5SPD::settRFCsb_dlr_tick(const unsigned short tick) {
  settRFCsb_dlr(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRRD_L_tick() const {
  return utilities::TimeToTicksDDR5(gettRRD_L(), getMinCycleTime());
}

void DDR5SPD::settRRD_L_tick(const unsigned short tick) {
  settRRD_L(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettCCD_L_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_L(), getMinCycleTime());
}

void DDR5SPD::settCCD_L_tick(const unsigned short tick) {
  settCCD_L(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettCCD_L_WR_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_L_WR(), getMinCycleTime());
}

void DDR5SPD::settCCD_L_WR_tick(unsigned short tick) {
  settCCD_L_WR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettCCD_L_WR2_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_L_WR2(), getMinCycleTime());
}

void DDR5SPD::settCCD_L_WR2_tick(const unsigned short tick) {
  settCCD_L_WR2(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettFAW_tick() const {
  return utilities::TimeToTicksDDR5(gettFAW(), getMinCycleTime());
}

void DDR5SPD::settFAW_tick(const unsigned short tick) {
  settFAW(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettCCD_L_WTR_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_L_WTR(), getMinCycleTime());
}

void DDR5SPD::settCCD_L_WTR_tick(const unsigned short tick) {
  settCCD_L_WTR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettCCD_S_WTR_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_S_WTR(), getMinCycleTime());
}

void DDR5SPD::settCCD_S_WTR_tick(const unsigned short tick) {
  settCCD_S_WTR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettRTP_tick() const {
  return utilities::TimeToTicksDDR5(gettRTP(), getMinCycleTime());
}

void DDR5SPD::settRTP_tick(const unsigned short tick) {
  settRTP(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettCCD_M_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_M(), getMinCycleTime());
}

void DDR5SPD::settCCD_M_tick(const unsigned short tick) {
  settCCD_M(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettCCD_M_WR_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_M_WR(), getMinCycleTime());
}

void DDR5SPD::settCCD_M_WR_tick(const unsigned short tick) {
  settCCD_M_WR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short DDR5SPD::gettCCD_M_WTR_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_M_WTR(), getMinCycleTime());
}

void DDR5SPD::settCCD_M_WTR_tick(const unsigned short tick) {
  settCCD_M_WTR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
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


bool DDR5SPD::isEXPOPresentStatic(const SPD_Struct &spd) {
  return (
      spd.xmpExpoBlock.hybrid.expo_struct.header.magic[0] == EXPOHeaderMagic[0] && spd.xmpExpoBlock.hybrid.expo_struct.header.magic[1] == EXPOHeaderMagic[1] &&
      spd.xmpExpoBlock.hybrid.expo_struct.header.magic[2] == EXPOHeaderMagic[2] && spd.xmpExpoBlock.hybrid.expo_struct.header.magic[3] == EXPOHeaderMagic[3]);
}

// ---------------------------------------------------------------------------
// Fields from JESD400-5D (Release 1.4). Bit layouts are in ddr5spd_structs.h.
// ---------------------------------------------------------------------------

namespace {

unsigned char bits(unsigned char byte, unsigned int shift, unsigned int width) {
  return (byte >> shift) & ((1u << width) - 1);
}

void setBits(unsigned char &byte, unsigned int shift, unsigned int width, unsigned int value) {
  const unsigned char mask = ((1u << width) - 1) << shift;
  byte = (byte & ~mask) | ((value << shift) & mask);
}

DeviceInfo deviceInfo(const AuxDevice &device) {
  return {utilities::GetBit(device.deviceType, 7), utilities::GetBit(device.deviceType, 6), bits(device.deviceType, 0, 4),
          device.manufacturer, device.revision};
}

std::string typeName(const std::vector<std::string> &names, unsigned char type) {
  return type < names.size() ? names[type] : "";
}

// Position of each QCK output's bits in bytes 244 (1 bit) and 245 (2 bits).
unsigned int qckIndex(QCKOutput output) {
  return static_cast<unsigned int>(output);
}

}  // namespace

std::string revisionToString(unsigned char revision) {
  return std::to_string(revision >> 4) + "." + std::to_string(revision & 0xF);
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

DiesPerPackage DDR5SPD::getDiesPerPackage() const {
  const unsigned char code = bits(spdStruct.firstDensityPackage, 5, 3);
  return code <= 5 ? static_cast<DiesPerPackage>(code) : DiesPerPackage::Reserved;
}

void DDR5SPD::setDiesPerPackage(const DiesPerPackage value) {
  if (value != DiesPerPackage::Reserved) {
    setBits(spdStruct.firstDensityPackage, 5, 3, static_cast<unsigned int>(value));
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
DeviceInfo DDR5SPD::getSPDHub() const {
  return deviceInfo(spdStruct.spdHub);
}

DeviceInfo DDR5SPD::getPMIC(const unsigned int index) const {
  switch (index) {
    case 0:
      return deviceInfo(spdStruct.pmic0);
    case 1:
      return deviceInfo(spdStruct.pmic1);
    case 2:
      return deviceInfo(spdStruct.pmic2);
    default:
      return {};
  }
}

DeviceInfo DDR5SPD::getThermalSensors() const {
  return deviceInfo(spdStruct.thermalSensor);
}

DeviceInfo DDR5SPD::getClockDriver() const {
  return deviceInfo(spdStruct.clockDriver);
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

// Bytes 244-246. In byte 244 a set bit disables the output.
bool DDR5SPD::isQCKOutputEnabled(const QCKOutput output) const {
  return !utilities::GetBit(spdStruct.ckdConfiguration, 4 + qckIndex(output));
}

void DDR5SPD::setQCKOutputEnabled(const QCKOutput output, const bool enabled) {
  utilities::SetBit(spdStruct.ckdConfiguration, 4 + qckIndex(output), !enabled);
}

QCKDriveStrength DDR5SPD::getQCKDriveStrength(const QCKOutput output) const {
  return static_cast<QCKDriveStrength>(bits(spdStruct.ckdQckDriveStrength, 2 * qckIndex(output), 2));
}

void DDR5SPD::setQCKDriveStrength(const QCKOutput output, const QCKDriveStrength value) {
  setBits(spdStruct.ckdQckDriveStrength, 2 * qckIndex(output), 2, static_cast<unsigned int>(value));
}

QCKSlewRate DDR5SPD::getQCKSlewRate(const bool channelB) const {
  const unsigned char code = bits(spdStruct.ckdQckSlewRate, channelB ? 4 : 0, 2);
  return code <= 1 ? static_cast<QCKSlewRate>(code) : QCKSlewRate::Reserved;
}

void DDR5SPD::setQCKSlewRate(const bool channelB, const QCKSlewRate value) {
  if (value != QCKSlewRate::Reserved) {
    setBits(spdStruct.ckdQckSlewRate, channelB ? 4 : 0, 2, static_cast<unsigned int>(value));
  }
}

// Section 21: a 24-byte log starts with "_FL_", then an error type header
// (bits 7-6 = 00 for a DRAM error log, bit 5 reserved) and, at +14, a
// timestamp packed as year(6) month(4) day(5) hour(5) minute(6) second(6).
// The date and time must be valid, which filters out chance anchor matches.
std::vector<size_t> DDR5SPD::findErrorLogs() const {
  constexpr size_t endUserStart = 640;
  constexpr size_t logSize = 24;
  const auto *spd = reinterpret_cast<const unsigned char *>(&spdStruct);
  std::vector<size_t> logs;

  for (size_t offset = endUserStart; offset + logSize <= eepromBaseSize; offset++) {
    if (spd[offset] != '_' || spd[offset + 1] != 'F' || spd[offset + 2] != 'L' || spd[offset + 3] != '_') {
      continue;
    }
    const unsigned char header = spd[offset + 4];
    if ((header & 0xE0) != 0) {
      continue;
    }
    const unsigned char *timestamp = spd + offset + 14;
    const unsigned int month = ((timestamp[0] & 0x3) << 2) | (timestamp[1] >> 6);
    const unsigned int day = (timestamp[1] >> 1) & 0x1F;
    const unsigned int hour = ((timestamp[1] & 0x1) << 4) | (timestamp[2] >> 4);
    const unsigned int minute = ((timestamp[2] & 0xF) << 2) | (timestamp[3] >> 6);
    const unsigned int second = timestamp[3] & 0x3F;
    if (month >= 1 && month <= 12 && day >= 1 && day <= 31 && hour < 24 && minute < 60 && second < 60) {
      logs.push_back(offset);
    }
  }
  return logs;
}
