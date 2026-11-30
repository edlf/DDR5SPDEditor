#include "xmp3.h"

#include <cstring>

#include "utilities.h"

using namespace ddr5_structs;

XMP3_Profile::XMP3_Profile(XMP_ProfileStruct &rawXmpProfileIn) : xmpProfileStruct(rawXmpProfileIn) {
}

unsigned short XMP3_Profile::getVPP() const {
  return utilities::ConvertByteToVoltageDDR5(xmpProfileStruct.vpp);
}

void XMP3_Profile::setVPP(const unsigned short vpp) {
  xmpProfileStruct.vpp = utilities::ConvertVoltageToByteDDR5(vpp);
}

unsigned short XMP3_Profile::getVDD() const {
  return utilities::ConvertByteToVoltageDDR5(xmpProfileStruct.vdd);
}

void XMP3_Profile::setVDD(const unsigned short vdd) {
  xmpProfileStruct.vdd = utilities::ConvertVoltageToByteDDR5(vdd);
}

unsigned short XMP3_Profile::getVDDQ() const {
  return utilities::ConvertByteToVoltageDDR5(xmpProfileStruct.vddq);
}

void XMP3_Profile::setVDDQ(const unsigned short vddq) {
  xmpProfileStruct.vddq = utilities::ConvertVoltageToByteDDR5(vddq);
}

unsigned short XMP3_Profile::getVMEMCtrl() const {
  return utilities::ConvertByteToVoltageDDR5(xmpProfileStruct.vmemctrl);
}

void XMP3_Profile::setVMEMCtrl(const unsigned short vmem) {
  xmpProfileStruct.vmemctrl = utilities::ConvertVoltageToByteDDR5(vmem);
}

unsigned short XMP3_Profile::getMinCycleTime() const {
  return xmpProfileStruct.minCycleTime;
}

void XMP3_Profile::setMinCycleTime(const unsigned short value) {
  xmpProfileStruct.minCycleTime = value;
}

unsigned int XMP3_Profile::getFrequency() const {
  unsigned int frequency = static_cast<unsigned int>(1.0 / (getMinCycleTime() / utilities::S10E6));
  return utilities::round_frequency(frequency);
}

unsigned int XMP3_Profile::getMT() const {
  return getFrequency() * 2;
}

void XMP3_Profile::setCLSupported(const int cl, const bool supported) {
  utilities::SetCLSupportedDDR5(xmpProfileStruct.clSupported, cl, supported);
}

bool XMP3_Profile::getCLSupported(const int cl) const {
  return utilities::IsCLSupportedDDR5(xmpProfileStruct.clSupported, cl);
}

unsigned short XMP3_Profile::gettAA() const {
  return xmpProfileStruct.tAA;
}

void XMP3_Profile::settAA(const unsigned short value) {
  xmpProfileStruct.tAA = value;
}

unsigned short XMP3_Profile::gettRCD() const {
  return xmpProfileStruct.tRCD;
}

void XMP3_Profile::settRCD(const unsigned short value) {
  xmpProfileStruct.tRCD = value;
}

unsigned short XMP3_Profile::gettRP() const {
  return xmpProfileStruct.tRP;
}

void XMP3_Profile::settRP(const unsigned short value) {
  xmpProfileStruct.tRP = value;
}

unsigned short XMP3_Profile::gettRAS() const {
  return xmpProfileStruct.tRAS;
}

void XMP3_Profile::settRAS(const unsigned short value) {
  xmpProfileStruct.tRAS = value;
}

unsigned short XMP3_Profile::gettRC() const {
  return xmpProfileStruct.tRC;
}

void XMP3_Profile::settRC(const unsigned short value) {
  xmpProfileStruct.tRC = value;
}

unsigned short XMP3_Profile::gettWR() const {
  return xmpProfileStruct.tWR;
}

void XMP3_Profile::settWR(const unsigned short value) {
  xmpProfileStruct.tWR = value;
}

unsigned short XMP3_Profile::gettRFC1() const {
  return xmpProfileStruct.tRFC1;
}

void XMP3_Profile::settRFC1(const unsigned short value) {
  xmpProfileStruct.tRFC1 = value;
}

unsigned short XMP3_Profile::gettRFC2() const {
  return xmpProfileStruct.tRFC2;
}

void XMP3_Profile::settRFC2(const unsigned short value) {
  xmpProfileStruct.tRFC2 = value;
}

unsigned short XMP3_Profile::gettRFC() const {
  return xmpProfileStruct.tRFC;
}

void XMP3_Profile::settRFC(const unsigned short value) {
  xmpProfileStruct.tRFC = value;
}

unsigned short XMP3_Profile::gettRRD_L() const {
  return xmpProfileStruct.tRRD_L;
}

void XMP3_Profile::settRRD_L(const unsigned short value) {
  xmpProfileStruct.tRRD_L = value;
}

unsigned short XMP3_Profile::gettRRD_L_lowerLimit() const {
  return xmpProfileStruct.tRRD_L_lowerLimit;
}

void XMP3_Profile::settRRD_L_lowerLimit(const unsigned short value) {
  xmpProfileStruct.tRRD_L_lowerLimit = value;
}

unsigned short XMP3_Profile::gettCCD_L_WR() const {
  return xmpProfileStruct.tCCD_L_WR;
}

void XMP3_Profile::settCCD_L_WR(const unsigned short value) {
  xmpProfileStruct.tCCD_L_WR = value;
}

unsigned short XMP3_Profile::gettCCD_L_WR_lowerLimit() const {
  return xmpProfileStruct.tCCD_L_WR_lowerLimit;
}

void XMP3_Profile::settCCD_L_WR_lowerLimit(const unsigned short value) {
  xmpProfileStruct.tCCD_L_WR_lowerLimit = value;
}

unsigned short XMP3_Profile::gettCCD_L_WR2() const {
  return xmpProfileStruct.tCCD_L_WR2;
}

void XMP3_Profile::settCCD_L_WR2(const unsigned short value) {
  xmpProfileStruct.tCCD_L_WR2 = value;
}

unsigned short XMP3_Profile::gettCCD_L_WR2_lowerLimit() const {
  return xmpProfileStruct.tCCD_L_WR2_lowerLimit;
}

void XMP3_Profile::settCCD_L_WR2_lowerLimit(const unsigned short value) {
  xmpProfileStruct.tCCD_L_WR2_lowerLimit = value;
}

unsigned short XMP3_Profile::gettCCD_L_WTR() const {
  return xmpProfileStruct.tCCD_L_WTR;
}

void XMP3_Profile::settCCD_L_WTR(const unsigned short value) {
  xmpProfileStruct.tCCD_L_WTR = value;
}

unsigned short XMP3_Profile::gettCCD_L_WTR_lowerLimit() const {
  return xmpProfileStruct.tCCD_L_WTR_lowerLimit;
}

void XMP3_Profile::settCCD_L_WTR_lowerLimit(const unsigned short value) {
  xmpProfileStruct.tCCD_L_WTR_lowerLimit = value;
}

unsigned short XMP3_Profile::gettCCD_S_WTR() const {
  return xmpProfileStruct.tCCD_S_WTR;
}

void XMP3_Profile::settCCD_S_WTR(const unsigned short value) {
  xmpProfileStruct.tCCD_S_WTR = value;
}

unsigned short XMP3_Profile::gettCCD_S_WTR_lowerLimit() const {
  return xmpProfileStruct.tCCD_S_WTR_lowerLimit;
}

void XMP3_Profile::settCCD_S_WTR_lowerLimit(const unsigned short value) {
  xmpProfileStruct.tCCD_S_WTR_lowerLimit = value;
}

unsigned short XMP3_Profile::gettCCD_L() const {
  return xmpProfileStruct.tCCD_L;
}

void XMP3_Profile::settCCD_L(const unsigned short value) {
  xmpProfileStruct.tCCD_L = value;
}

unsigned short XMP3_Profile::gettCCD_L_lowerLimit() const {
  return xmpProfileStruct.tCCD_L_lowerLimit;
}

void XMP3_Profile::settCCD_L_lowerLimit(const unsigned short value) {
  xmpProfileStruct.tCCD_L_lowerLimit = value;
}

unsigned short XMP3_Profile::gettRTP() const {
  return xmpProfileStruct.tRTP;
}

void XMP3_Profile::settRTP(const unsigned short value) {
  xmpProfileStruct.tRTP = value;
}

unsigned short XMP3_Profile::gettRTP_lowerLimit() const {
  return xmpProfileStruct.tRTP_lowerLimit;
}

void XMP3_Profile::settRTP_lowerLimit(const unsigned short value) {
  xmpProfileStruct.tRTP_lowerLimit = value;
}

unsigned short XMP3_Profile::gettFAW() const {
  return xmpProfileStruct.tFAW;
}

void XMP3_Profile::settFAW(const unsigned short value) {
  xmpProfileStruct.tFAW = value;
}

unsigned short XMP3_Profile::gettFAW_lowerLimit() const {
  return xmpProfileStruct.tFAW_lowerLimit;
}

void XMP3_Profile::settFAW_lowerLimit(const unsigned short value) {
  xmpProfileStruct.tFAW_lowerLimit = value;
}

unsigned short XMP3_Profile::gettAA_tick() const {
  return utilities::TimeToTicksDDR5(gettAA(), getMinCycleTime());
}

void XMP3_Profile::settAA_tick(const unsigned short tick) {
  settAA(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettRCD_tick() const {
  return utilities::TimeToTicksDDR5(gettRCD(), getMinCycleTime());
}

void XMP3_Profile::settRCD_tick(const unsigned short tick) {
  settRCD(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettRP_tick() const {
  return utilities::TimeToTicksDDR5(gettRP(), getMinCycleTime());
}

void XMP3_Profile::settRP_tick(const unsigned short tick) {
  settRP(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettRAS_tick() const {
  return utilities::TimeToTicksDDR5(gettRAS(), getMinCycleTime());
}

void XMP3_Profile::settRAS_tick(const unsigned short tick) {
  settRAS(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettRC_tick() const {
  return utilities::TimeToTicksDDR5(gettRC(), getMinCycleTime());
}

void XMP3_Profile::settRC_tick(const unsigned short tick) {
  settRC(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}
unsigned short XMP3_Profile::gettWR_tick() const {
  return utilities::TimeToTicksDDR5(gettWR(), getMinCycleTime());
}
void XMP3_Profile::settWR_tick(const unsigned short tick) {
  settWR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}
unsigned short XMP3_Profile::gettRFC1_tick() const {
  return utilities::TimeToTicksDDR5(gettRFC1() * 1000, getMinCycleTime());
}
void XMP3_Profile::settRFC1_tick(const unsigned short tick) {
  settRFC1(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}
unsigned short XMP3_Profile::gettRFC2_tick() const {
  return utilities::TimeToTicksDDR5(gettRFC2() * 1000, getMinCycleTime());
}
void XMP3_Profile::settRFC2_tick(const unsigned short tick) {
  settRFC2(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}
unsigned short XMP3_Profile::gettRFC_tick() const {
  return utilities::TimeToTicksDDR5(gettRFC() * 1000, getMinCycleTime());
}
void XMP3_Profile::settRFC_tick(const unsigned short tick) {
  settRFC(utilities::TicksToNanosecondsDDR5(tick, getMinCycleTime()));
}
unsigned short XMP3_Profile::gettRRD_L_tick() const {
  return utilities::TimeToTicksDDR5(gettRRD_L(), getMinCycleTime());
}
void XMP3_Profile::settRRD_L_tick(const unsigned short tick) {
  settRRD_L(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}
unsigned short XMP3_Profile::gettCCD_L_WR_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_L_WR(), getMinCycleTime());
}
void XMP3_Profile::settCCD_L_WR_tick(const unsigned short tick) {
  settCCD_L_WR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettCCD_L_WR2_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_L_WR2(), getMinCycleTime());
}

void XMP3_Profile::settCCD_L_WR2_tick(const unsigned short tick) {
  settCCD_L_WR2(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettCCD_L_WTR_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_L_WTR(), getMinCycleTime());
}

void XMP3_Profile::settCCD_L_WTR_tick(const unsigned short tick) {
  settCCD_L_WTR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettCCD_S_WTR_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_S_WTR(), getMinCycleTime());
}

void XMP3_Profile::settCCD_S_WTR_tick(const unsigned short tick) {
  settCCD_S_WTR(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettCCD_L_tick() const {
  return utilities::TimeToTicksDDR5(gettCCD_L(), getMinCycleTime());
}

void XMP3_Profile::settCCD_L_tick(const unsigned short tick) {
  settCCD_L(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettRTP_tick() const {
  return utilities::TimeToTicksDDR5(gettRTP(), getMinCycleTime());
}

void XMP3_Profile::settRTP_tick(const unsigned short tick) {
  settRTP(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

unsigned short XMP3_Profile::gettFAW_tick() const {
  return utilities::TimeToTicksDDR5(gettFAW(), getMinCycleTime());
}

void XMP3_Profile::settFAW_tick(const unsigned short tick) {
  settFAW(utilities::TicksToTimeDDR5(tick, getMinCycleTime()));
}

bool XMP3_Profile::getIntelDynamicMemoryBoost() const {
  return utilities::GetBit(xmpProfileStruct.memory_boost_realtime_training, IntelDynamicMemoryBoostBit);
}

void XMP3_Profile::setIntelDynamicMemoryBoost(const bool value) {
  utilities::SetBit(xmpProfileStruct.memory_boost_realtime_training, IntelDynamicMemoryBoostBit, value);
}

bool XMP3_Profile::getRealTimeMemoryFrequencyOC() const {
  return utilities::GetBit(xmpProfileStruct.memory_boost_realtime_training, RealTimeMemoryFrequencyOCBit);
}

void XMP3_Profile::setRealTimeMemoryFrequencyOC(const bool value) {
  utilities::SetBit(xmpProfileStruct.memory_boost_realtime_training, RealTimeMemoryFrequencyOCBit, value);
}

CommandRate XMP3_Profile::getCommandRate() const {
  unsigned short index = (unsigned short)(xmpProfileStruct.commandRate & 0xF);

  CommandRate val = CommandRate::Undefined;
  switch (index) {
    case 0:
      val = CommandRate::Undefined;
      break;
    case 1:
      val = CommandRate::_1n;
      break;

    case 2:
      val = CommandRate::_2n;
      break;

    case 3:
      val = CommandRate::_3n;
      break;

    default:
      break;
  }

  return val;
}

void XMP3_Profile::setCommandRate(const CommandRate cr) {
  switch (cr) {
    case CommandRate::Undefined:
      xmpProfileStruct.commandRate = ((xmpProfileStruct.commandRate & 0xF0) | (0 & 0xF));
      break;

    case CommandRate::_1n:
      xmpProfileStruct.commandRate = ((xmpProfileStruct.commandRate & 0xF0) | (1 & 0xF));
      break;

    case CommandRate::_2n:
      xmpProfileStruct.commandRate = ((xmpProfileStruct.commandRate & 0xF0) | (2 & 0xF));
      break;

    case CommandRate::_3n:
      xmpProfileStruct.commandRate = ((xmpProfileStruct.commandRate & 0xF0) | (3 & 0xF));
      break;

    default:
      xmpProfileStruct.commandRate = ((xmpProfileStruct.commandRate & 0xF0) | (0 & 0xF));
      break;
  }
}

unsigned short XMP3_Profile::getCRC() const {
  return xmpProfileStruct.checksum;
}

void XMP3_Profile::setCRC(const unsigned short value) {
  xmpProfileStruct.checksum = value;
}

void XMP3_Profile::fixCRC() {
  unsigned int crc = utilities::Crc16(reinterpret_cast<unsigned char *>(&xmpProfileStruct), sizeof(XMP_ProfileStruct) - 2);
  setCRC(crc);
}

void XMP3_Profile::wipeProfile() {
  std::memset(&xmpProfileStruct, 0x0, sizeof(XMP_ProfileStruct));
}

void XMP3_Profile::resetProfile() {
  wipeProfile();

  // Create default JEDEC 6000B profile
  setVPP(180);
  setVDD(110);
  setVDDQ(110);
  setVMEMCtrl(110);

  setMinCycleTime(333);
  settAA(16000);
  settRCD(16000);
  settRP(16000);
  settRAS(32000);
  settRC(48000);
  settWR(30000);
  settRFC1(295);
  settRFC2(160);
  settRFC(130);
  settRRD_L(5000);
  settRRD_L_lowerLimit(8);
  settCCD_L_WR(20000);
  settCCD_L_WR_lowerLimit(32);
  settCCD_L_WR2(10000);
  settCCD_L_WR2_lowerLimit(16);
  settCCD_L_WTR(10000);
  settCCD_L_WTR_lowerLimit(16);
  settCCD_S_WTR(2500);
  settCCD_S_WTR_lowerLimit(4);
  settCCD_L(5000);
  settCCD_L_lowerLimit(8);
  settRTP(7500);
  settRTP_lowerLimit(12);
  settFAW(10666);
  settFAW_lowerLimit(32);
  setIntelDynamicMemoryBoost(true);
  setRealTimeMemoryFrequencyOC(true);
  setCommandRate(CommandRate::_2n);
  setCLSupported(22, true);
  setCLSupported(26, true);
  setCLSupported(28, true);
  setCLSupported(30, true);
  setCLSupported(32, true);
  setCLSupported(36, true);
  setCLSupported(40, true);
  setCLSupported(42, true);
  setCLSupported(46, true);
  setCLSupported(48, true);
  setCLSupported(50, true);
  setCLSupported(54, true);
}

bool XMP3_Profile::hasData() const {
  unsigned int crc = utilities::Crc16(reinterpret_cast<unsigned char *>(&xmpProfileStruct), sizeof(XMP_ProfileStruct) - 2);
  return crc != 0x0;
}

XMP_ProfileStruct XMP3_Profile::getCopy() const {
  return xmpProfileStruct;
}

void XMP3_Profile::import(const XMP_ProfileStruct in) {
  xmpProfileStruct = in;
}

// XMP Bundle methods
XMP3_Bundle::XMP3_Bundle(XMP_Struct &xmpBlockRef)
    : xmpStruct(xmpBlockRef),
      profile1(xmpBlockRef.profile1),
      profile2(xmpBlockRef.profile2),
      profile3(xmpBlockRef.profile3),
      profileUser1(xmpBlockRef.user_profile1),
      profileUser2(xmpBlockRef.user_profile2),
      expoCoexistence(false) {
}

XMP3_Bundle::XMP3_Bundle(XMP_Struct &xmpBlockRef, bool expo)
    : xmpStruct(xmpBlockRef),
      profile1(xmpBlockRef.profile1),
      profile2(xmpBlockRef.profile2),
      profile3(xmpBlockRef.profile3),
      profileUser1(xmpBlockRef.user_profile1),
      profileUser2(xmpBlockRef.user_profile2),
      expoCoexistence(expo) {
}

bool XMP3_Bundle::isXMP1Enabled() const {
  return utilities::GetBit(xmpStruct.header.profileEnBits, xmpProfile1EnableBit);
}

void XMP3_Bundle::setXMP1Enabled(const bool value) {
  utilities::SetBit(xmpStruct.header.profileEnBits, xmpProfile1EnableBit, value);
}

bool XMP3_Bundle::isXMP2Enabled() const {
  return utilities::GetBit(xmpStruct.header.profileEnBits, xmpProfile2EnableBit);
}

void XMP3_Bundle::setXMP2Enabled(const bool value) {
  utilities::SetBit(xmpStruct.header.profileEnBits, xmpProfile2EnableBit, value);
}

bool XMP3_Bundle::isXMP3Enabled() const {
  return utilities::GetBit(xmpStruct.header.profileEnBits, xmpProfile3EnableBit);
}

void XMP3_Bundle::setXMP3Enabled(const bool value) {
  if (expoCoexistence) {
    utilities::SetBit(xmpStruct.header.profileEnBits, xmpProfile3EnableBit, false);
  } else {
    utilities::SetBit(xmpStruct.header.profileEnBits, xmpProfile3EnableBit, value);
  }
}

bool XMP3_Bundle::isXMPUser1Present() const {
  if (expoCoexistence) {
    return false;
  }

  return profileUser1.hasData();
}

bool XMP3_Bundle::isXMPUser2Present() const {
  return profileUser2.hasData();
}

std::string XMP3_Bundle::getXMP1ProfileName() const {
  char *profileName = &(xmpStruct.header.profileName1[0]);
  return std::string(profileName);
}

void XMP3_Bundle::setXMP1ProfileName(const std::string value) {
  utilities::SetCString(value, maxXmpProfileName, &(xmpStruct.header.profileName1[0]));
}

std::string XMP3_Bundle::getXMP2ProfileName() const {
  char *profileName = &(xmpStruct.header.profileName2[0]);
  return std::string(profileName);
}

void XMP3_Bundle::setXMP2ProfileName(const std::string value) {
  utilities::SetCString(value, maxXmpProfileName, &(xmpStruct.header.profileName2[0]));
}

std::string XMP3_Bundle::getXMP3ProfileName() const {
  if (expoCoexistence) {
    return std::string("EXPO");
  } else {
    char *profileName = &(xmpStruct.header.profileName3[0]);
    return std::string(profileName);
  }
}

void XMP3_Bundle::setXMP3ProfileName(const std::string value) {
  if (!expoCoexistence) {
    utilities::SetCString(value, maxXmpProfileName, &(xmpStruct.header.profileName3[0]));
  }
}

void XMP3_Bundle::enableMagic() {
  xmpStruct.header.magic1 = XMPHeaderMagic[0];
  xmpStruct.header.magic2 = XMPHeaderMagic[1];
  xmpStruct.header.version = XMPHeaderVersion;
}

void XMP3_Bundle::clearMagic() {
  xmpStruct.header.magic1 = 0x00;
  xmpStruct.header.magic2 = 0x00;
  xmpStruct.header.version = 0x00;
}

bool XMP3_Bundle::isMagicPresent() const {
  return ((xmpStruct.header.magic1 == XMPHeaderMagic[0]) && (xmpStruct.header.magic2 == XMPHeaderMagic[1]) && (xmpStruct.header.version == XMPHeaderVersion));
}

void XMP3_Bundle::resetXMPtoSample() {
  wipe();
  enableMagic();
  profile1.resetProfile();
  setXMP1ProfileName("Profile 1");
  setXMP1Enabled(true);
  fixCRCs();
}

void XMP3_Bundle::setHeaderCRC(const unsigned short value) {
  xmpStruct.header.checksum = value;
}

void XMP3_Bundle::fixHeaderCRC() {
  unsigned int crc = utilities::Crc16(reinterpret_cast<unsigned char *>(&xmpStruct.header), sizeof(XMP_HeaderStruct) - 2);
  setHeaderCRC(crc);
}

void XMP3_Bundle::fixCRCs() {
  fixHeaderCRC();

  if (isXMP1Enabled()) {
    profile1.fixCRC();
  }

  if (isXMP2Enabled()) {
    profile2.fixCRC();
  }

  // With EXPO present, profile 3 and user profile 1 hold EXPO bytes instead.
  if (!expoCoexistence) {
    if (isXMP3Enabled()) {
      profile3.fixCRC();
    }

    if (isXMPUser1Present()) {
      profileUser1.fixCRC();
    }
  }

  if (isXMPUser2Present()) {
    profileUser2.fixCRC();
  }
}

void XMP3_Bundle::wipe() {
  if (expoCoexistence) {
    std::memset(&xmpStruct.header, 0x0, sizeof(XMP_HeaderStruct));
    std::memset(&xmpStruct.profile1, 0x0, sizeof(XMP_ProfileStruct));
    std::memset(&xmpStruct.profile2, 0x0, sizeof(XMP_ProfileStruct));
    std::memset(&xmpStruct.user_profile2, 0x0, sizeof(XMP_ProfileStruct));
  } else {
    std::memset(&xmpStruct, 0x0, sizeof(XMP_Struct));
  }
}

XMP_ProfileStruct xmpProfileFromEXPO(const EXPO_ProfileStruct &expo) {
  XMP_ProfileStruct result{};
  result.vdd = expo.vdd;
  result.vddq = expo.vddq;
  result.vpp = expo.vpp;
  result.vmemctrl = utilities::ConvertVoltageToByteDDR5(110);
  result.minCycleTime = expo.minCycleTime;

  // CAS latencies are even, so round tAA's tick count up to an even CL.
  unsigned short cl = utilities::TimeToTicksDDR5(expo.tAA, expo.minCycleTime);
  if (cl % 2 != 0) {
    cl++;
  }
  utilities::SetCLSupportedDDR5(result.clSupported, cl, true);

  result.tAA = expo.tAA;
  result.tRCD = expo.tRCD;
  result.tRP = expo.tRP;
  result.tRAS = expo.tRAS;
  result.tRC = expo.tRC;
  result.tWR = expo.tWR;
  result.tRFC1 = expo.tRFC1;
  result.tRFC2 = expo.tRFC2;
  result.tRFC = expo.tRFC;
  result.tRRD_L = expo.tRRD_L;
  result.tCCD_L = expo.tCCD_L;
  result.tCCD_L_WR = expo.tCCD_L_WR;
  result.tCCD_L_WR2 = expo.tCCD_L_WR2;
  result.tFAW = expo.tFAW;
  result.tCCD_L_WTR = expo.tCCD_L_WTR;
  result.tCCD_S_WTR = expo.tCCD_S_WTR;
  result.tRTP = expo.tRTP;

  // EXPO has no lower clock limits; use typical values.
  result.tRRD_L_lowerLimit = 8;
  result.tCCD_L_WR_lowerLimit = 32;
  result.tCCD_L_WR2_lowerLimit = 16;
  result.tCCD_L_WTR_lowerLimit = 16;
  result.tCCD_S_WTR_lowerLimit = 4;
  result.tCCD_L_lowerLimit = 8;
  result.tRTP_lowerLimit = 12;
  result.tFAW_lowerLimit = 32;

  return result;
}
