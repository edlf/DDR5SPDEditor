#include "clockdriver.h"

#include "bitfield.h"
#include "utilities.h"

using namespace ddr5_structs;
using bitfield::bits;
using bitfield::setBits;

namespace {

// Position of each QCK output's bits in RW00 (1 bit, from bit 4) and RW02 (2 bits).
unsigned int qckIndex(const QCKOutput output) {
  return static_cast<unsigned int>(output);
}

constexpr unsigned int disableBitsStart = 4;

}  // namespace

ClockDriverSettings::ClockDriverSettings(ClockDriverControlStruct& controlIn) : control(controlIn) {}

// RW00: a set bit disables the output.
bool ClockDriverSettings::isQCKOutputEnabled(const QCKOutput output) const {
  return !utilities::GetBit(control.configuration, disableBitsStart + qckIndex(output));
}

void ClockDriverSettings::setQCKOutputEnabled(const QCKOutput output, const bool enabled) {
  utilities::SetBit(control.configuration, disableBitsStart + qckIndex(output), !enabled);
}

QCKDriveStrength ClockDriverSettings::getQCKDriveStrength(const QCKOutput output) const {
  return static_cast<QCKDriveStrength>(bits(control.driveStrength, 2 * qckIndex(output), 2));
}

void ClockDriverSettings::setQCKDriveStrength(const QCKOutput output, const QCKDriveStrength value) {
  setBits(control.driveStrength, 2 * qckIndex(output), 2, static_cast<unsigned int>(value));
}

QCKSlewRate ClockDriverSettings::getQCKSlewRate(const bool channelB) const {
  const unsigned char code = bits(control.slewRate, channelB ? 4 : 0, 2);
  return code <= 1 ? static_cast<QCKSlewRate>(code) : QCKSlewRate::Reserved;
}

void ClockDriverSettings::setQCKSlewRate(const bool channelB, const QCKSlewRate value) {
  if (value != QCKSlewRate::Reserved) {
    setBits(control.slewRate, channelB ? 4 : 0, 2, static_cast<unsigned int>(value));
  }
}
