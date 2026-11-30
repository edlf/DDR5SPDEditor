#ifndef REGISTEREDANNEX_H
#define REGISTEREDANNEX_H

#include "ddr5spd_structs.h"

// RCD-RW08 (byte 248) clock outputs; the value is the output's disable bit.
enum class RCDClockOutput : unsigned char { QACK = 0, QBCK = 1, QCCK = 2, QDCK = 3, BCK = 5 };

// RCD-RW09 (byte 249) output groups; the value is the group's disable bit.
enum class RCDOutput : unsigned char {
  QACA = 0,
  QBCA = 1,
  DCS1AndQxCS1 = 2,       // DCS1_n input buffer and QxCS1_n outputs
  DataBufferControl = 3,  // BCS_n, BCOM[2:0] and BRST_n: enabled on LRDIMMs, disabled on RDIMMs
  QCA13 = 4,
  QACS = 5,
  QBCS = 6
};

// RCD outputs with a drive strength field in bytes 250, 252 and 253.
enum class RCDDriver : unsigned char { QACK, QBCK, QCCK, QDCK, AddressCommand, ChipSelect, BCK, BCOMAndBCS };

// RCD outputs with a slew rate field in bytes 254 and 255.
enum class RCDSlewOutput : unsigned char { QCK, QCA, QCS, BCOMAndBCS, BCK };

enum class RCDDriveStrength : unsigned char { Light = 0x0, Moderate = 0x1, Strong = 0x2, Reserved = 0x3 };

enum class RCDSlewRate : unsigned char { Moderate = 0x0, Fast = 0x1, Slow = 0x2, Reserved = 0x3 };

// DB-RW86 (byte 256): DQS RTT_PARK termination, RZQ = 240 ohms.
enum class DQSRttPark : unsigned char { Off, RZQ_1, RZQ_2, RZQ_3, RZQ_4, RZQ_5, RZQ_6, RZQ_7 };

// MRCD-RW0C (byte 252) bits 7-6 on MRDIMMs: what the QxCS1_n outputs do.
enum class ChipSelect1Output : unsigned char { Normal = 0x0, Disabled = 0x1, DrivenLow = 0x2, Reserved = 0x3 };

// MDB-PG[70]RWE1 (byte 257) on MRDIMMs.
enum class DRAMInterfaceReceiver : unsigned char { Unmatched = 0x0, Matched = 0x1 };

// Copies of the registering clock driver's control words RW08-RW0F (bytes
// 248-255) on RDIMM, LRDIMM (Annex A.3) and MRDIMM (Annex A.4) modules.
// Setters ignore the Reserved values.
class RCDControlWords {
 public:
  explicit RCDControlWords(ddr5_structs::RegisterControlStruct&);

  bool isClockOutputEnabled(const RCDClockOutput) const;
  void setClockOutputEnabled(const RCDClockOutput, const bool);
  bool isOutputEnabled(const RCDOutput) const;
  void setOutputEnabled(const RCDOutput, const bool);

  RCDDriveStrength getDriveStrength(const RCDDriver) const;
  void             setDriveStrength(const RCDDriver, const RCDDriveStrength);
  RCDSlewRate      getSlewRate(const RCDSlewOutput) const;
  void             setSlewRate(const RCDSlewOutput, const RCDSlewRate);

 protected:
  ddr5_structs::RegisterControlStruct& registers;
};

// Bytes 240-447 of an RDIMM or LRDIMM (JESD400-5D Annex A.3).
class RegisteredAnnex : public RCDControlWords {
 public:
  explicit RegisteredAnnex(ddr5_structs::RegisteredAnnexStruct&);

  DQSRttPark getDQSRttPark() const;  // LRDIMM only
  void       setDQSRttPark(const DQSRttPark);

 private:
  ddr5_structs::RegisteredAnnexStruct& annex;
};

// Bytes 240-447 of an MRDIMM (JESD400-5D Annex A.4): the RDIMM control words
// plus the MRCD's DCS1_n input and QxCS1_n output control, and copies of two
// read-only multiplex data buffer registers.
class MultiplexedRankAnnex : public RCDControlWords {
 public:
  explicit MultiplexedRankAnnex(ddr5_structs::MultiplexedRankAnnexStruct&);

  bool                  isDCS1InputEnabled() const;  // RW09 bit 7
  void                  setDCS1InputEnabled(const bool);
  ChipSelect1Output     getChipSelect1Output() const;  // RW0C bits 7-6
  void                  setChipSelect1Output(const ChipSelect1Output);
  unsigned char         getDutyCycleAdjusterConfiguration() const;  // byte 256 bit 0: 0 or 1
  void                  setDutyCycleAdjusterConfiguration(const unsigned char);
  DRAMInterfaceReceiver getDRAMInterfaceReceiver() const;  // byte 257 bit 0
  void                  setDRAMInterfaceReceiver(const DRAMInterfaceReceiver);

 private:
  ddr5_structs::MultiplexedRankAnnexStruct& annex;
};

#endif  // REGISTEREDANNEX_H
