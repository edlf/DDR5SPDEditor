#include "speedbins.h"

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

SpeedBinResult applySpeedBin(DDR5SPD& spd, const SpeedBin& bin) {
  SpeedBinResult result{false, false};

  spd.setMinCycleTime(bin.tCKmin);
  spd.setMaxCycleTime(bin.tCKmax);
  spd.settAA(bin.tAA);
  spd.settRCD(bin.tRCD);
  spd.settRP(bin.tRP);
  spd.settRAS(bin.tRAS);
  spd.settRC(bin.tRC);
  spd.settWR(bin.tWR);

  CAS& cas = spd.spdStruct.clSupported;
  cas.byte1 = bin.casLatencies[0];
  cas.byte2 = bin.casLatencies[1];
  cas.byte3 = bin.casLatencies[2];
  cas.byte4 = bin.casLatencies[3];
  cas.byte5 = bin.casLatencies[4];

  if (const LowerLimitTimings* lower = findLowerLimitTimings(bin.grade, bin.package)) {
    // x16 devices have a 2K page; 3DS packages are only listed with 1K pages.
    result.twoKPage = bin.package == SpeedBinPackage::Monolithic && spd.getDeviceWidth() == 16;
    const LimitedTiming& tRRD_L = result.twoKPage ? lower->tRRD_L_2K : lower->tRRD_L_1K;
    const LimitedTiming& tFAW = result.twoKPage ? lower->tFAW_2K : lower->tFAW_1K;

    spd.settRRD_L(tRRD_L.ps);
    spd.settRRD_L_lowerLimit(tRRD_L.nCK);
    spd.settCCD_L(lower->tCCD_L.ps);
    spd.settCCD_L_lowerLimit(lower->tCCD_L.nCK);
    spd.settCCD_L_WR(lower->tCCD_L_WR.ps);
    spd.settCCD_L_WR_lowerLimit(lower->tCCD_L_WR.nCK);
    spd.settCCD_L_WR2(lower->tCCD_L_WR2.ps);
    spd.settCCD_L_WR2_lowerLimit(lower->tCCD_L_WR2.nCK);
    spd.settFAW(tFAW.ps);
    spd.settFAW_lowerLimit(tFAW.nCK);
    spd.settCCD_L_WTR(lower->tCCD_L_WTR.ps);
    spd.settCCD_L_WTR_lowerLimit(lower->tCCD_L_WTR.nCK);
    spd.settCCD_S_WTR(lower->tCCD_S_WTR.ps);
    spd.settCCD_S_WTR_lowerLimit(lower->tCCD_S_WTR.nCK);
    spd.settRTP(lower->tRTP.ps);
    spd.settRTP_lowerLimit(lower->tRTP.nCK);
    spd.settCCD_M(lower->tCCD_M.ps);
    spd.settCCD_M_lowerLimit(lower->tCCD_M.nCK);
    spd.settCCD_M_WR(lower->tCCD_M_WR.ps);
    spd.settCCD_M_WR_lowerLimit(lower->tCCD_M_WR.nCK);
    spd.settCCD_M_WTR(lower->tCCD_M_WTR.ps);
    spd.settCCD_M_WTR_lowerLimit(lower->tCCD_M_WTR.nCK);
  }

  if (const RefreshTimings* refresh = findRefreshTimings(densityGb(spd.getDensity()), bin.package)) {
    spd.settRFC1_slr(refresh->tRFC1_slr);
    spd.settRFC2_slr(refresh->tRFC2_slr);
    spd.settRFCsb_slr(refresh->tRFCsb_slr);
    // Monolithic SPDs code the 3DS-only different-logical-rank values as 0.
    spd.settRFC1_dlr(refresh->tRFC1_dlr);
    spd.settRFC2_dlr(refresh->tRFC2_dlr);
    spd.settRFCsb_dlr(refresh->tRFCsb_dlr);
    result.refreshTimingsSet = true;
  }

  spd.setStandardTimings(true);
  return result;
}

}  // namespace ddr5_speedbins
