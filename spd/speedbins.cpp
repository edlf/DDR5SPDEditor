#include "speedbins.h"

#include "utilities.h"

using namespace ddr5_structs;

namespace ddr5_speedbins {

const LowerLimitTimings* findLowerLimitTimings(unsigned short grade, SpeedBinPackage package) {
  for (const LowerLimitTimings& timings : lowerLimitTimings()) {
    if (timings.grade == grade && timings.package == package) {
      return &timings;
    }
  }
  return nullptr;
}

const RefreshTimings* findRefreshTimings(unsigned short densityGb, SpeedBinPackage package) {
  for (const RefreshTimings& timings : refreshTimings()) {
    if (timings.densityGb == densityGb && timings.package == package) {
      return &timings;
    }
  }
  return nullptr;
}

unsigned short densityGb(Density density) {
  switch (density) {
    case Density::_4Gb:
      return 4;
    case Density::_8Gb:
      return 8;
    case Density::_12Gb:
      return 12;
    case Density::_16Gb:
      return 16;
    case Density::_24Gb:
      return 24;
    case Density::_32Gb:
      return 32;
    case Density::_48Gb:
      return 48;
    case Density::_64Gb:
      return 64;
    default:
      return 0;
  }
}

namespace {

// JEDEC DDR5 operating voltages, in hundredths of a volt: speed bins are
// defined at these, so profiles loaded from a bin get them too.
constexpr unsigned short jedecVDD = 110;
constexpr unsigned short jedecVPP = 180;

template <class Target>
void applyCASLatencies(Target& target, const SpeedBin& bin) {
  const CAS binLatencies{bin.casLatencies[0], bin.casLatencies[1], bin.casLatencies[2], bin.casLatencies[3], bin.casLatencies[4]};
  for (unsigned short cl = minCASLatency; cl <= maxCASLatency; cl += 2) {
    target.setCLSupported(cl, utilities::IsCLSupportedDDR5(binLatencies, cl));
  }
}

// The timings with lower nCK limits. EXPO profiles have no limit fields, so
// only the times are written there.
template <class Target>
void applyLowerLimitTimings(Target& target, const LowerLimitTimings& lower, const LimitedTiming& tRRD_L, const LimitedTiming& tFAW) {
  target.settRRD_L(tRRD_L.ps);
  target.settCCD_L(lower.tCCD_L.ps);
  target.settCCD_L_WR(lower.tCCD_L_WR.ps);
  target.settCCD_L_WR2(lower.tCCD_L_WR2.ps);
  target.settFAW(tFAW.ps);
  target.settCCD_L_WTR(lower.tCCD_L_WTR.ps);
  target.settCCD_S_WTR(lower.tCCD_S_WTR.ps);
  target.settRTP(lower.tRTP.ps);
  if constexpr (requires { target.settRRD_L_lowerLimit(0); }) {
    target.settRRD_L_lowerLimit(tRRD_L.nCK);
    target.settCCD_L_lowerLimit(lower.tCCD_L.nCK);
    target.settCCD_L_WR_lowerLimit(lower.tCCD_L_WR.nCK);
    target.settCCD_L_WR2_lowerLimit(lower.tCCD_L_WR2.nCK);
    target.settFAW_lowerLimit(tFAW.nCK);
    target.settCCD_L_WTR_lowerLimit(lower.tCCD_L_WTR.nCK);
    target.settCCD_S_WTR_lowerLimit(lower.tCCD_S_WTR.nCK);
    target.settRTP_lowerLimit(lower.tRTP.nCK);
  }
  // Only the JEDEC section has the tCCD_M timings.
  if constexpr (requires { target.settCCD_M(0); }) {
    target.settCCD_M(lower.tCCD_M.ps);
    target.settCCD_M_lowerLimit(lower.tCCD_M.nCK);
    target.settCCD_M_WR(lower.tCCD_M_WR.ps);
    target.settCCD_M_WR_lowerLimit(lower.tCCD_M_WR.nCK);
    target.settCCD_M_WTR(lower.tCCD_M_WTR.ps);
    target.settCCD_M_WTR_lowerLimit(lower.tCCD_M_WTR.nCK);
  }
}

void applyRefreshTimings(DDR5SPD& spd, const RefreshTimings& refresh) {
  spd.settRFC1_slr(refresh.tRFC1_slr);
  spd.settRFC2_slr(refresh.tRFC2_slr);
  spd.settRFCsb_slr(refresh.tRFCsb_slr);
  // Monolithic SPDs code the 3DS-only different-logical-rank values as 0.
  spd.settRFC1_dlr(refresh.tRFC1_dlr);
  spd.settRFC2_dlr(refresh.tRFC2_dlr);
  spd.settRFCsb_dlr(refresh.tRFCsb_dlr);
}

// Profiles have one set of refresh times: the single-rank ones.
template <class Profile>
void applyRefreshTimings(Profile& profile, const RefreshTimings& refresh) {
  profile.settRFC1(refresh.tRFC1_slr);
  profile.settRFC2(refresh.tRFC2_slr);
  profile.settRFC(refresh.tRFCsb_slr);
}

// What every target shares: the bin's cycle time and timings, with tRRD_L,
// tFAW and tRFC chosen for the module's organization and density.
template <class Target>
SpeedBinResult applyTimings(Target& target, const SpeedBin& bin, const DDR5SPD& module) {
  SpeedBinResult result{false, false};

  target.setMinCycleTime(bin.tCKmin);
  target.settAA(bin.tAA);
  target.settRCD(bin.tRCD);
  target.settRP(bin.tRP);
  target.settRAS(bin.tRAS);
  target.settRC(bin.tRC);
  target.settWR(bin.tWR);

  if (const LowerLimitTimings* lower = findLowerLimitTimings(bin.grade, bin.package)) {
    // x16 devices have a 2K page; 3DS packages are only listed with 1K pages.
    result.twoKPage = bin.package == SpeedBinPackage::Monolithic && module.firstSDRAM.getDeviceWidth() == 16;
    applyLowerLimitTimings(target, *lower, result.twoKPage ? lower->tRRD_L_2K : lower->tRRD_L_1K, result.twoKPage ? lower->tFAW_2K : lower->tFAW_1K);
  }

  if (const RefreshTimings* refresh = findRefreshTimings(densityGb(module.firstSDRAM.getDensity()), bin.package)) {
    applyRefreshTimings(target, *refresh);
    result.refreshTimingsSet = true;
  }
  return result;
}

}  // namespace

SpeedBinResult applySpeedBin(DDR5SPD& spd, const SpeedBin& bin) {
  const SpeedBinResult result = applyTimings(spd, bin, spd);
  spd.setMaxCycleTime(bin.tCKmax);
  applyCASLatencies(spd, bin);
  spd.setStandardTimings(true);
  return result;
}

SpeedBinResult applySpeedBin(XMP3_Profile& profile, const SpeedBin& bin, const DDR5SPD& module) {
  const SpeedBinResult result = applyTimings(profile, bin, module);
  applyCASLatencies(profile, bin);
  profile.setVDD(jedecVDD);
  profile.setVDDQ(jedecVDD);
  profile.setVPP(jedecVPP);
  profile.setVMEMCtrl(jedecVDD);
  return result;
}

SpeedBinResult applySpeedBin(EXPO_Profile& profile, const SpeedBin& bin, const DDR5SPD& module) {
  const SpeedBinResult result = applyTimings(profile, bin, module);
  profile.setVDD(jedecVDD);
  profile.setVDDQ(jedecVDD);
  profile.setVPP(jedecVPP);
  return result;
}

}  // namespace ddr5_speedbins
