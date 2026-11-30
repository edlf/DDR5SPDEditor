#ifndef EXPO_H
#define EXPO_H

#include <string>

#include "ddr5spd_structs.h"

class EXPO_Profile {
 public:
  EXPO_Profile(ddr5_structs::EXPO_ProfileStruct &);

  // Voltages
  unsigned short getVPP() const;
  void setVPP(const unsigned short);

  unsigned short getVDD() const;
  void setVDD(const unsigned short);

  unsigned short getVDDQ() const;
  void setVDDQ(const unsigned short);

  // Cycle + CAS
  unsigned short getMinCycleTime() const;
  void setMinCycleTime(const unsigned short);
  unsigned int getFrequency() const;
  unsigned int getMT() const;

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

  unsigned short gettCCD_L_WR() const;
  void settCCD_L_WR(const unsigned short);

  unsigned short gettCCD_L_WR2() const;
  void settCCD_L_WR2(const unsigned short);

  unsigned short gettCCD_L_WTR() const;
  void settCCD_L_WTR(const unsigned short);

  unsigned short gettCCD_S_WTR() const;
  void settCCD_S_WTR(const unsigned short);

  unsigned short gettCCD_L() const;
  void settCCD_L(const unsigned short);

  unsigned short gettRTP() const;
  void settRTP(const unsigned short);

  unsigned short gettFAW() const;
  void settFAW(const unsigned short);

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


  unsigned short getCRC() const;
  void setCRC(const unsigned short);

  void wipeProfile();
  void resetProfile();
  void copyFromXMP(const ddr5_structs::XMP_ProfileStruct &xmpProfile);

  bool hasData() const;

  ddr5_structs::EXPO_ProfileStruct getCopy() const;
  void import(const ddr5_structs::EXPO_ProfileStruct);

 private:
  ddr5_structs::EXPO_ProfileStruct &expoProfileStruct;
};

class EXPO_Bundle {
 public:
  EXPO_Bundle(ddr5_structs::EXPO_Struct &);

  void enableMagic();
  void clearMagic();
  bool isMagicPresent() const;

  bool isEXPO1Enabled() const;
  void setEXPO1Enabled(const bool);

  bool isEXPO2Enabled() const;
  void setEXPO2Enabled(const bool);

  unsigned short getCRC() const;
  void setCRC(const unsigned short);

  void fixCRC();

  void resetAndCreateSample();
  void wipe();

  EXPO_Profile profile1;
  EXPO_Profile profile2;

 private:
  ddr5_structs::EXPO_Struct &expoStruct;
};

#endif  // EXPO_H
