#ifndef XMP3_H
#define XMP3_H

#include <string>

#include "ddr5spd_structs.h"

class XMP3_Profile {
 public:
  XMP3_Profile(ddr5_structs::XMP_ProfileStruct &);

  // Voltages
  unsigned short getVPP() const;
  void setVPP(const unsigned short);

  unsigned short getVDD() const;
  void setVDD(const unsigned short);

  unsigned short getVDDQ() const;
  void setVDDQ(const unsigned short);

  // Unkown byte 03 (0x00)

  unsigned short getVMEMCtrl() const;
  void setVMEMCtrl(const unsigned short);

  // Cycle + CAS
  unsigned short getMinCycleTime() const;
  void setMinCycleTime(const unsigned short);
  unsigned int getFrequency() const;
  unsigned int getMT() const;

  void setCLSupported(int cl, bool supported);
  bool getCLSupported(int cl) const;

  // Timings
  unsigned short gettAA() const;
  void settAA(const unsigned short);

  unsigned short gettRCD() const;
  void settRCD(const unsigned short);

  unsigned short gettRP() const;
  void settRP(const unsigned short);

  unsigned short gettRAS() const;
  void settRAS(const unsigned short);

  unsigned short gettRC() const;
  void settRC(const unsigned short);

  unsigned short gettWR() const;
  void settWR(const unsigned short);

  unsigned short gettRFC1() const;
  void settRFC1(const unsigned short);

  unsigned short gettRFC2() const;
  void settRFC2(const unsigned short);

  unsigned short gettRFC() const;
  void settRFC(const unsigned short);

  unsigned short gettRRD_L() const;
  void settRRD_L(const unsigned short);
  unsigned short gettRRD_L_lowerLimit() const;
  void settRRD_L_lowerLimit(const unsigned short);

  unsigned short gettCCD_L_WR() const;
  void settCCD_L_WR(const unsigned short);
  unsigned short gettCCD_L_WR_lowerLimit() const;
  void settCCD_L_WR_lowerLimit(const unsigned short);

  unsigned short gettCCD_L_WR2() const;
  void settCCD_L_WR2(const unsigned short);
  unsigned short gettCCD_L_WR2_lowerLimit() const;
  void settCCD_L_WR2_lowerLimit(const unsigned short);

  unsigned short gettCCD_L_WTR() const;
  void settCCD_L_WTR(const unsigned short);
  unsigned short gettCCD_L_WTR_lowerLimit() const;
  void settCCD_L_WTR_lowerLimit(const unsigned short);

  unsigned short gettCCD_S_WTR() const;
  void settCCD_S_WTR(const unsigned short);
  unsigned short gettCCD_S_WTR_lowerLimit() const;
  void settCCD_S_WTR_lowerLimit(const unsigned short);

  unsigned short gettCCD_L() const;
  void settCCD_L(const unsigned short);
  unsigned short gettCCD_L_lowerLimit() const;
  void settCCD_L_lowerLimit(const unsigned short);

  unsigned short gettRTP() const;
  void settRTP(const unsigned short);
  unsigned short gettRTP_lowerLimit() const;
  void settRTP_lowerLimit(const unsigned short);

  unsigned short gettFAW() const;
  void settFAW(const unsigned short);
  unsigned short gettFAW_lowerLimit() const;
  void settFAW_lowerLimit(const unsigned short);

  unsigned short gettAA_tick() const;
  void settAA_tick(const unsigned short);

  unsigned short gettRCD_tick() const;
  void settRCD_tick(const unsigned short);

  unsigned short gettRP_tick() const;
  void settRP_tick(const unsigned short);

  unsigned short gettRAS_tick() const;
  void settRAS_tick(const unsigned short);

  unsigned short gettRC_tick() const;
  void settRC_tick(const unsigned short);

  unsigned short gettWR_tick() const;
  void settWR_tick(const unsigned short);

  unsigned short gettRFC1_tick() const;
  void settRFC1_tick(const unsigned short);

  unsigned short gettRFC2_tick() const;
  void settRFC2_tick(const unsigned short);

  unsigned short gettRFC_tick() const;
  void settRFC_tick(const unsigned short);

  unsigned short gettRRD_L_tick() const;
  void settRRD_L_tick(const unsigned short);

  unsigned short gettCCD_L_WR_tick() const;
  void settCCD_L_WR_tick(const unsigned short);

  unsigned short gettCCD_L_WR2_tick() const;
  void settCCD_L_WR2_tick(const unsigned short);

  unsigned short gettCCD_L_WTR_tick() const;
  void settCCD_L_WTR_tick(const unsigned short);

  unsigned short gettCCD_S_WTR_tick() const;
  void settCCD_S_WTR_tick(const unsigned short);

  unsigned short gettCCD_L_tick() const;
  void settCCD_L_tick(const unsigned short);

  unsigned short gettRTP_tick() const;
  void settRTP_tick(const unsigned short);

  unsigned short gettFAW_tick() const;
  void settFAW_tick(const unsigned short);

  // Unkown byte 07 (0x00)
  // Unkown byte 08 (0x00)
  // Unkown byte 09 (0x00)
  // Unkown byte 0A (0x00)


  bool getIntelDynamicMemoryBoost() const;
  void setIntelDynamicMemoryBoost(const bool);

  bool getRealTimeMemoryFrequencyOC() const;
  void setRealTimeMemoryFrequencyOC(const bool);

  ddr5_structs::CommandRate getCommandRate() const;
  void setCommandRate(const ddr5_structs::CommandRate);

  // Unknown byte 0D (0x00)

  unsigned short getCRC() const;
  void setCRC(const unsigned short);

  void fixCRC();

  void wipeProfile();
  void resetProfile();

  bool hasData() const;

  ddr5_structs::XMP_ProfileStruct getCopy() const;
  void import(const ddr5_structs::XMP_ProfileStruct);

 private:
  ddr5_structs::XMP_ProfileStruct &xmpProfileStruct;
};

class XMP3_Bundle {
 public:
  XMP3_Bundle(ddr5_structs::XMP_Struct &);
  XMP3_Bundle(ddr5_structs::XMP_Struct &, bool);

  bool isXMP1Enabled() const;
  void setXMP1Enabled(const bool);

  bool isXMP2Enabled() const;
  void setXMP2Enabled(const bool);

  bool isXMP3Enabled() const;
  void setXMP3Enabled(const bool);

  bool isXMPUser1Present() const;

  bool isXMPUser2Present() const;

  std::string getXMP1ProfileName() const;
  void setXMP1ProfileName(const std::string);

  std::string getXMP2ProfileName() const;
  void setXMP2ProfileName(const std::string);

  std::string getXMP3ProfileName() const;
  void setXMP3ProfileName(const std::string);

  void enableMagic();
  void clearMagic();
  bool isMagicPresent() const;
  void resetXMPtoSample();

  void setHeaderCRC(const unsigned short);

  void fixHeaderCRC();

  void fixCRCs();

  void wipe();

  XMP3_Profile profile1;
  XMP3_Profile profile2;
  XMP3_Profile profile3;
  XMP3_Profile profileUser1;
  XMP3_Profile profileUser2;

 private:
  ddr5_structs::XMP_Struct &xmpStruct;
  bool expoCoexistence;
};

// Builds an XMP profile from an EXPO profile: voltages, cycle time and
// timings are copied, VMEMCtrl is set to 1.1 V, the CL that tAA rounds to (made
// even) is marked supported, and the lower clock limits get typical values.
// Not wired to any UI action yet.
ddr5_structs::XMP_ProfileStruct xmpProfileFromEXPO(const ddr5_structs::EXPO_ProfileStruct &expo);

#endif  // XMP3_H
