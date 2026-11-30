#include "sdrampackage.h"

#include <algorithm>
#include <stdexcept>
#include <string>

#include "bitfield.h"

using namespace ddr5_structs;
using bitfield::bits;
using bitfield::decodeField;
using bitfield::encodeField;
using bitfield::setBits;

SDRAMPackage::SDRAMPackage(SPD_Struct& spdIn, const size_t packageIndexIn) : spd(spdIn), packageIndex(packageIndexIn) {}

SDRAMPackageStruct& SDRAMPackage::package() {
  return spd.sdramPackage[packageIndex];
}

const SDRAMPackageStruct& SDRAMPackage::package() const {
  return spd.sdramPackage[packageIndex];
}

RefreshManagementStruct& SDRAMPackage::refreshManagement(const RefreshManagementLevel level) {
  return spd.refreshManagement[static_cast<size_t>(level)][packageIndex];
}

const RefreshManagementStruct& SDRAMPackage::refreshManagement(const RefreshManagementLevel level) const {
  return spd.refreshManagement[static_cast<size_t>(level)][packageIndex];
}

// Byte 4/8: bits 4-0 density per die, bits 7-5 dies per package.
Density SDRAMPackage::getDensity() const {
  const unsigned int code = bits(package().densityPackage, 0, 5);
  return code < densityMap.size() ? densityMap[code] : Density::_0Gb;
}

void SDRAMPackage::setDensity(const Density value) {
  const auto it = std::find(densityMap.begin(), densityMap.end(), value);
  if (it != densityMap.end()) {
    setBits(package().densityPackage, 0, 5, static_cast<unsigned int>(it - densityMap.begin()));
  }
}

DiesPerPackage SDRAMPackage::getDiesPerPackage() const {
  const unsigned char code = bits(package().densityPackage, 5, 3);
  return code <= 5 ? static_cast<DiesPerPackage>(code) : DiesPerPackage::Reserved;
}

void SDRAMPackage::setDiesPerPackage(const DiesPerPackage value) {
  if (value != DiesPerPackage::Reserved) {
    setBits(package().densityPackage, 5, 3, static_cast<unsigned int>(value));
  }
}

// Byte 5/9: bits 7-5 column address bits, bits 4-0 row address bits.
unsigned short SDRAMPackage::getColumnAddresses() const {
  return decodeField(columnAddressBitsMap, bits(package().addressing, 5, 3));
}

void SDRAMPackage::setColumnAddresses(const unsigned short value) {
  const int code = encodeField(columnAddressBitsMap, value);
  if (code >= 0) {
    setBits(package().addressing, 5, 3, code);
  }
}

unsigned short SDRAMPackage::getRowAddresses() const {
  return decodeField(rowAddressBitsMap, bits(package().addressing, 0, 5));
}

void SDRAMPackage::setRowAddresses(const unsigned short value) {
  const int code = encodeField(rowAddressBitsMap, value);
  if (code >= 0) {
    setBits(package().addressing, 0, 5, code);
  }
}

// Byte 6/10: bits 7-5 I/O width.
unsigned short SDRAMPackage::getDeviceWidth() const {
  return decodeField(deviceWidthMap, bits(package().ioWidth, 5, 3));
}

void SDRAMPackage::setDeviceWidth(const unsigned short value) {
  const int code = encodeField(deviceWidthMap, value);
  if (code >= 0) {
    setBits(package().ioWidth, 5, 3, code);
  }
}

// Byte 7/11: bits 7-5 bank groups, bits 2-0 banks per bank group.
unsigned short SDRAMPackage::getBankGroups() const {
  return decodeField(bankGroupsBitsMap, bits(package().bankGroups, 5, 3));
}

void SDRAMPackage::setBankGroups(const unsigned short value) {
  const int code = encodeField(bankGroupsBitsMap, value);
  if (code >= 0) {
    setBits(package().bankGroups, 5, 3, code);
  }
}

unsigned short SDRAMPackage::getBanksPerBankGroup() const {
  return decodeField(banksPerBankGroupBitsMap, bits(package().bankGroups, 0, 3));
}

void SDRAMPackage::setBanksPerBankGroup(const unsigned short value) {
  const int code = encodeField(banksPerBankGroupBitsMap, value);
  if (code >= 0) {
    setBits(package().bankGroups, 0, 3, code);
  }
}

// Bytes 54-69, Tables 54-60. The ARFM level field (second byte bits 5-4) is
// chosen by the host at runtime and must stay 00, so it isn't a setting.
RefreshManagementSettings SDRAMPackage::getRefreshManagement(const RefreshManagementLevel level) const {
  const RefreshManagementStruct& bytes = refreshManagement(level);
  return {bits(bytes.thresholds, 0, 1) == 1, static_cast<unsigned short>(bits(bytes.thresholds, 1, 4) * raaimtStep),
          bits(bytes.thresholds, 5, 3),      static_cast<RAADecrement>(bits(bytes.options, 6, 2)),
          bits(bytes.options, 3, 1) == 1,    static_cast<BoundedRefresh>(bits(bytes.options, 1, 2)),
          bits(bytes.options, 0, 1) == 1};
}

void SDRAMPackage::setRefreshManagement(const RefreshManagementLevel level, const RefreshManagementSettings& settings) {
  const unsigned int raaimtCode = settings.initialThreshold / raaimtStep;
  if (settings.initialThreshold % raaimtStep != 0 || raaimtCode > 0xF) {
    throw std::out_of_range("RAAIMT must be a multiple of " + std::to_string(raaimtStep) + " up to " + std::to_string(0xF * raaimtStep) + ", got " +
                            std::to_string(settings.initialThreshold));
  }
  if (settings.maximumThresholdMultiplier > 0x7) {
    throw std::out_of_range("RAAMMT multiplier must be 0-7, got " + std::to_string(settings.maximumThresholdMultiplier));
  }
  RefreshManagementStruct& bytes = refreshManagement(level);
  setBits(bytes.thresholds, 0, 1, settings.enabled);
  setBits(bytes.thresholds, 1, 4, raaimtCode);
  setBits(bytes.thresholds, 5, 3, settings.maximumThresholdMultiplier);
  setBits(bytes.options, 6, 2, static_cast<unsigned int>(settings.decrement));
  setBits(bytes.options, 3, 1, settings.onlyBRC2Supported);
  setBits(bytes.options, 1, 2, static_cast<unsigned int>(settings.boundedRefresh));
  setBits(bytes.options, 0, 1, settings.directedRefreshSupported);
}

void SDRAMPackage::clear() {
  package() = {};
  for (size_t level = 0; level < refreshManagementLevels; level++) {
    spd.refreshManagement[level][packageIndex] = {};
  }
}
