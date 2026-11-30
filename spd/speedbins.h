#ifndef SPEEDBINS_H
#define SPEEDBINS_H

// JEDEC DDR5 speed bins: the example SPD codes of JESD400-5D section 9 for
// every standard bin (DDR5-3200 to DDR5-9200; AN, B, BN, C; monolithic and
// 3DS packages), and a way to load one into the JEDEC section of an SPD or
// into an XMP or EXPO profile.

#include <array>
#include <vector>

#include "ddr5spd.h"

namespace ddr5_speedbins {

enum class SpeedBinPackage { Monolithic, ThreeDS };

struct SpeedBin {
  const char*                  name;   // e.g. "5600BN"
  unsigned short               grade;  // data rate, e.g. 5600
  SpeedBinPackage              package;
  unsigned short               tCKmin;  // ps
  unsigned short               tCKmax;
  unsigned short               tAA;
  unsigned short               tRCD;
  unsigned short               tRP;
  unsigned short               tRAS;
  unsigned short               tRC;
  unsigned short               tWR;
  std::array<unsigned char, 5> casLatencies;  // SPD bytes 24-28
};

// A timing in ps with its lower limit in clocks.
struct LimitedTiming {
  unsigned short ps;
  unsigned char  nCK;
};

// Timings with lower nCK limits; they depend on the speed grade, not the bin.
// tRRD_L and tFAW differ by page size (x4/x8: 1K, x16: 2K).
struct LowerLimitTimings {
  unsigned short  grade;
  SpeedBinPackage package;
  LimitedTiming   tRRD_L_1K, tRRD_L_2K, tCCD_L, tCCD_L_WR, tCCD_L_WR2, tFAW_1K, tFAW_2K, tCCD_L_WTR, tCCD_S_WTR, tRTP, tCCD_M, tCCD_M_WR, tCCD_M_WTR;
};

// Refresh recovery times (ns) by die density. Different-logical-rank (dlr)
// values only exist for 3DS packages.
struct RefreshTimings {
  unsigned short  densityGb;
  SpeedBinPackage package;
  unsigned short  tRFC1_slr, tRFC2_slr, tRFCsb_slr, tRFC1_dlr, tRFC2_dlr, tRFCsb_dlr;
};

// All bins, sorted by grade, then package, then bin (AN, B, BN, C).
const std::vector<SpeedBin>&          speedBins();
const std::vector<LowerLimitTimings>& lowerLimitTimings();
const std::vector<RefreshTimings>&    refreshTimings();

// nullptr if the spec has no entry.
const LowerLimitTimings* findLowerLimitTimings(unsigned short grade, SpeedBinPackage package);
const RefreshTimings*    findRefreshTimings(unsigned short densityGb, SpeedBinPackage package);

// Die density in Gb from byte 4, or 0 if none/reserved.
unsigned short densityGb(ddr5_structs::Density density);

struct SpeedBinResult {
  bool refreshTimingsSet;  // false: the SPD's density has no tRFC entry (only 8-32 Gb do)
  bool twoKPage;           // tRRD_L and tFAW used the 2K page values (x16 devices)
};

// Loads a bin into the JEDEC section: cycle times, core timings, the CAS
// latency mask, the timings with lower nCK limits for its grade, tRFC for the
// SPD's density, and marks the timings as standard (byte 19). Everything else
// (density, organization, XMP, EXPO, ...) is left alone.
SpeedBinResult applySpeedBin(DDR5SPD& spd, const SpeedBin& bin);

// Loads a bin into an XMP or EXPO profile: cycle time, core timings, the
// timings with lower limits (XMP also gets the limits and the CAS latency
// mask), tRFC for the module's density, and the JEDEC voltages the bins are
// defined at (1.1 V VDD/VDDQ/VMEMCTRL, 1.8 V VPP). module supplies the
// organization and density; the profile's other fields are left alone.
SpeedBinResult applySpeedBin(XMP3_Profile& profile, const SpeedBin& bin, const DDR5SPD& module);
SpeedBinResult applySpeedBin(EXPO_Profile& profile, const SpeedBin& bin, const DDR5SPD& module);

}  // namespace ddr5_speedbins

#endif  // SPEEDBINS_H
