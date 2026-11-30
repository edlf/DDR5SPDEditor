#include "registeredannex.h"

#include <array>

#include "bitfield.h"
#include "utilities.h"

using namespace ddr5_structs;
using bitfield::bits;
using bitfield::setBits;

namespace {

// Where a 2-bit field lives in bytes 248-255.
struct FieldPosition {
  unsigned char RegisterControlStruct::*byte;
  unsigned int                          shift;
};

// Indexed by RCDDriver (Tables 119, 121 and 122).
constexpr std::array<FieldPosition, 8> driverFields{
    {
     {&RegisterControlStruct::qckDriveStrength, 0},
     {&RegisterControlStruct::qckDriveStrength, 2},
     {&RegisterControlStruct::qckDriveStrength, 4},
     {&RegisterControlStruct::qckDriveStrength, 6},
     {&RegisterControlStruct::commandDriveStrength, 0},
     {&RegisterControlStruct::commandDriveStrength, 4},
     {&RegisterControlStruct::dataBufferDriveStrength, 3},
     {&RegisterControlStruct::dataBufferDriveStrength, 0},
     }
};

// Indexed by RCDSlewOutput (Tables 123 and 124).
constexpr std::array<FieldPosition, 5> slewRateFields{
    {
     {&RegisterControlStruct::outputSlewRate, 0},
     {&RegisterControlStruct::outputSlewRate, 2},
     {&RegisterControlStruct::outputSlewRate, 4},
     {&RegisterControlStruct::dataBufferSlewRate, 0},
     {&RegisterControlStruct::dataBufferSlewRate, 2},
     }
};

constexpr unsigned int twoBitField = 2;

}  // namespace

RCDControlWords::RCDControlWords(RegisterControlStruct& registersIn) : registers(registersIn) {}

// Bytes 248-249: a set bit disables.
bool RCDControlWords::isClockOutputEnabled(const RCDClockOutput output) const {
  return !utilities::GetBit(registers.clockDriverEnable, static_cast<unsigned short>(output));
}

void RCDControlWords::setClockOutputEnabled(const RCDClockOutput output, const bool enabled) {
  utilities::SetBit(registers.clockDriverEnable, static_cast<unsigned short>(output), !enabled);
}

bool RCDControlWords::isOutputEnabled(const RCDOutput output) const {
  return !utilities::GetBit(registers.outputEnable, static_cast<unsigned short>(output));
}

void RCDControlWords::setOutputEnabled(const RCDOutput output, const bool enabled) {
  utilities::SetBit(registers.outputEnable, static_cast<unsigned short>(output), !enabled);
}

RCDDriveStrength RCDControlWords::getDriveStrength(const RCDDriver driver) const {
  const FieldPosition& field = driverFields[static_cast<size_t>(driver)];
  return static_cast<RCDDriveStrength>(bits(registers.*field.byte, field.shift, twoBitField));
}

void RCDControlWords::setDriveStrength(const RCDDriver driver, const RCDDriveStrength value) {
  if (value != RCDDriveStrength::Reserved) {
    const FieldPosition& field = driverFields[static_cast<size_t>(driver)];
    setBits(registers.*field.byte, field.shift, twoBitField, static_cast<unsigned int>(value));
  }
}

RCDSlewRate RCDControlWords::getSlewRate(const RCDSlewOutput output) const {
  const FieldPosition& field = slewRateFields[static_cast<size_t>(output)];
  return static_cast<RCDSlewRate>(bits(registers.*field.byte, field.shift, twoBitField));
}

void RCDControlWords::setSlewRate(const RCDSlewOutput output, const RCDSlewRate value) {
  if (value != RCDSlewRate::Reserved) {
    const FieldPosition& field = slewRateFields[static_cast<size_t>(output)];
    setBits(registers.*field.byte, field.shift, twoBitField, static_cast<unsigned int>(value));
  }
}

RegisteredAnnex::RegisteredAnnex(RegisteredAnnexStruct& annexIn) : RCDControlWords(annexIn.registers), annex(annexIn) {}

// Byte 256 bits 2-0.
DQSRttPark RegisteredAnnex::getDQSRttPark() const {
  return static_cast<DQSRttPark>(bits(annex.dqsRttPark, 0, 3));
}

void RegisteredAnnex::setDQSRttPark(const DQSRttPark value) {
  setBits(annex.dqsRttPark, 0, 3, static_cast<unsigned int>(value));
}

MultiplexedRankAnnex::MultiplexedRankAnnex(MultiplexedRankAnnexStruct& annexIn) : RCDControlWords(annexIn.registers), annex(annexIn) {}

// Table 131: a set bit disables.
bool MultiplexedRankAnnex::isDCS1InputEnabled() const {
  return !utilities::GetBit(registers.outputEnable, 7);
}

void MultiplexedRankAnnex::setDCS1InputEnabled(const bool enabled) {
  utilities::SetBit(registers.outputEnable, 7, !enabled);
}

// Table 134.
ChipSelect1Output MultiplexedRankAnnex::getChipSelect1Output() const {
  return static_cast<ChipSelect1Output>(bits(registers.commandDriveStrength, 6, twoBitField));
}

void MultiplexedRankAnnex::setChipSelect1Output(const ChipSelect1Output value) {
  if (value != ChipSelect1Output::Reserved) {
    setBits(registers.commandDriveStrength, 6, twoBitField, static_cast<unsigned int>(value));
  }
}

// Tables 138 and 139: bit 0 of bytes 256 and 257.
unsigned char MultiplexedRankAnnex::getDutyCycleAdjusterConfiguration() const {
  return bits(annex.dutyCycleAdjuster, 0, 1);
}

void MultiplexedRankAnnex::setDutyCycleAdjusterConfiguration(const unsigned char configuration) {
  if (configuration <= 1) {
    setBits(annex.dutyCycleAdjuster, 0, 1, configuration);
  }
}

DRAMInterfaceReceiver MultiplexedRankAnnex::getDRAMInterfaceReceiver() const {
  return static_cast<DRAMInterfaceReceiver>(bits(annex.receiverType, 0, 1));
}

void MultiplexedRankAnnex::setDRAMInterfaceReceiver(const DRAMInterfaceReceiver value) {
  setBits(annex.receiverType, 0, 1, static_cast<unsigned int>(value));
}
