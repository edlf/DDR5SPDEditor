#ifndef ERRORLOG_H
#define ERRORLOG_H

#include <stddef.h>

#include <array>

// BIOS error logs in the end-user bytes 640-1023 (JESD400-5D section 21):
// 24 bytes starting with the anchor "_FL_".
constexpr size_t errorLogSize = 24;

// Bytes n+14 to n+17 (Table 173).
struct ErrorLogTimestamp {
  unsigned short year;  // 2020-2083
  unsigned char  month;
  unsigned char  day;
  unsigned char  hour;
  unsigned char  minute;
  unsigned char  second;

  // False for an impossible date or time, which marks a chance anchor match.
  bool isValid() const;
};

// Bytes n+5 to n+13 of a DRAM error log (Table 172). Active-low selects are
// decoded, so true means selected.
constexpr size_t dqsPerSubChannel = 10;
struct DRAMErrorLocation {
  unsigned char                      cpu;               // 0-7
  unsigned char                      memoryController;  // 0-15
  unsigned char                      dimm;              // 0-1
  std::array<bool, 2>                ranksA;            // CS0_A_n, CS1_A_n
  std::array<bool, 2>                ranksB;            // CS0_B_n, CS1_B_n
  bool                               pseudoChannel;
  bool                               parity;
  bool                               chipID3OrRow17;  // CID3 or R17, depending on the SDRAM
  unsigned char                      chipID;          // CID2-0
  unsigned char                      bankGroup;       // BG2-0
  unsigned char                      bankAddress;     // BA1-0
  unsigned int                       row;             // R16-0
  unsigned short                     column;          // C10-3, the low 3 bits are 0
  std::array<bool, dqsPerSubChannel> devicesA;        // DQS0A_n-DQS9A_n
  std::array<bool, dqsPerSubChannel> devicesB;        // DQS0B_n-DQS9B_n
};

// Byte n+18 (Table 174): a copy of the highest MR4 refresh settings.
struct ErrorLogRefresh {
  bool          temperatureUpdateFlag;
  bool          wideTemperatureRange;
  bool          fineGranularityRefresh;  // tRFC2 rather than tRFC1
  bool          refreshIntervalRateIndicator;
  unsigned char minimumRefreshRate;  // MR4 OP[2:0]
};

// Bytes n+19 to n+20 (Table 175): 0 if not given, else 74 °C plus the code,
// where 1 means 75 °C or lower and 31 means 105 °C or higher.
constexpr unsigned char errorLogTemperatureBase = 74;
struct ErrorLogTemperatures {
  unsigned char spdHub;
  unsigned char thermalSensor0;
  unsigned char thermalSensor1;
};

// Byte n+4 bits 7-6: the error log type; only DRAM error logs are defined.
constexpr unsigned char dramErrorLogType = 0x0;

struct ErrorLog {
  size_t        offset;  // byte offset of the anchor in the SPD
  unsigned char type;    // byte n+4 bits 7-6
  // Byte n+4 bits 4-0 (Table 171): at least one error of each kind.
  bool                 uncorrectableError;
  bool                 correctableError;
  bool                 errorCheckScrubError;
  bool                 hPPRRequired;
  bool                 pprResourceError;
  DRAMErrorLocation    location;
  ErrorLogTimestamp    timestamp;
  ErrorLogRefresh      refresh;
  ErrorLogTemperatures temperatures;
};

bool              hasErrorLogAnchor(const unsigned char* bytes);
ErrorLogTimestamp decodeErrorLogTimestamp(const unsigned char* timestamp);
// bytes is the log's first byte; offset is where that is in the SPD.
ErrorLog decodeErrorLog(const unsigned char* bytes, const size_t offset);

#endif  // ERRORLOG_H
