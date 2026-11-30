#ifndef CLOCKDRIVER_H
#define CLOCKDRIVER_H

#include "ddr5spd_structs.h"

// The QCK output settings of one DDR5CKD01 clock driver: control words RW00,
// RW02 and RW03 as copied into the SPD by CUDIMM/CSODIMM (bytes 244-246) and
// CAMM2 (bytes 256-258 and 259-261) modules. RW00 bits 3-0 are set by the host
// at runtime and are left as they are.
class ClockDriverSettings {
 public:
  explicit ClockDriverSettings(ddr5_structs::ClockDriverControlStruct&);

  bool                           isQCKOutputEnabled(const ddr5_structs::QCKOutput) const;
  void                           setQCKOutputEnabled(const ddr5_structs::QCKOutput, const bool);
  ddr5_structs::QCKDriveStrength getQCKDriveStrength(const ddr5_structs::QCKOutput) const;
  void                           setQCKDriveStrength(const ddr5_structs::QCKOutput, const ddr5_structs::QCKDriveStrength);
  ddr5_structs::QCKSlewRate      getQCKSlewRate(const bool channelB) const;
  void                           setQCKSlewRate(const bool channelB, const ddr5_structs::QCKSlewRate);  // ignores Reserved

 private:
  ddr5_structs::ClockDriverControlStruct& control;
};

#endif  // CLOCKDRIVER_H
