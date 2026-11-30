// Tests for decoding BIOS error logs (JESD400-5D section 21, Tables 171-175).

#include <gtest/gtest.h>

#include <array>

#include "ddr5spd.h"
#include "errorlog.h"
#include "test_helpers.h"

using namespace test_helpers;

namespace {

// The spec's example timestamp: March 16, 2025 at 20:15:44 (Table 173).
constexpr std::array<unsigned char, 4> exampleTimestamp{0x14, 0xE1, 0x43, 0xEC};

std::array<unsigned char, errorLogSize> logWith(const std::array<unsigned char, 9>& location) {
  std::array<unsigned char, errorLogSize> log{'_', 'F', 'L', '_', 0x00};
  std::copy(location.begin(), location.end(), log.begin() + 5);
  std::copy(exampleTimestamp.begin(), exampleTimestamp.end(), log.begin() + 14);
  return log;
}

// All active-low selects inactive: no rank and no device selected.
constexpr std::array<unsigned char, 9> nothingSelected{0x00, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF};

TEST(ErrorLog, DecodesSpecTimestampExample)
{
  const ErrorLogTimestamp time = decodeErrorLogTimestamp(exampleTimestamp.data());
  EXPECT_EQ(time.year, 2025);
  EXPECT_EQ(time.month, 3);
  EXPECT_EQ(time.day, 16);
  EXPECT_EQ(time.hour, 20);
  EXPECT_EQ(time.minute, 15);
  EXPECT_EQ(time.second, 44);
}

TEST(ErrorLog, HeaderFlags)
{
  std::array<unsigned char, errorLogSize> log = logWith(nothingSelected);
  log[4] = 0x15;  // uncorrectable, ECS, PPR resource
  const ErrorLog decoded = decodeErrorLog(log.data(), 640);
  EXPECT_EQ(decoded.type, dramErrorLogType);
  EXPECT_TRUE(decoded.uncorrectableError);
  EXPECT_FALSE(decoded.correctableError);
  EXPECT_TRUE(decoded.errorCheckScrubError);
  EXPECT_FALSE(decoded.hPPRRequired);
  EXPECT_TRUE(decoded.pprResourceError);
}

TEST(ErrorLog, CPUControllerAndDIMM)
{
  // CPU 5, controller 0b1011, DIMM 1.
  const ErrorLog decoded = decodeErrorLog(logWith({0x2A, 0xDF, 0, 0, 0, 0, 0x0F, 0xFF, 0xFF}).data(), 640);
  EXPECT_EQ(decoded.location.cpu, 5);
  EXPECT_EQ(decoded.location.memoryController, 0xB);
  EXPECT_EQ(decoded.location.dimm, 1);
}

TEST(ErrorLog, RankSelectsAreActiveLow)
{
  // CS1_A_n and CS0_B_n low: rank 1 on A and rank 0 on B.
  const DRAMErrorLocation location = decodeErrorLog(logWith({0, 0x09, 0, 0, 0, 0, 0x0F, 0xFF, 0xFF}).data(), 640).location;
  EXPECT_EQ(location.ranksA, (std::array<bool, 2>{false, true}));
  EXPECT_EQ(location.ranksB, (std::array<bool, 2>{true, false}));
}

TEST(ErrorLog, Address)
{
  // PS, CID 5, BG 0b101, BA 2, row 0x1ABCD, column 0x5A8.
  const DRAMErrorLocation location = decodeErrorLog(logWith({0, 0x0F, 0x96, 0xDA, 0xBC, 0xDB, 0x5F, 0xFF, 0xFF}).data(), 640).location;
  EXPECT_TRUE(location.pseudoChannel);
  EXPECT_EQ(location.chipID, 5);
  EXPECT_EQ(location.bankGroup, 5);
  EXPECT_EQ(location.bankAddress, 2);
  EXPECT_EQ(location.row, 0x1ABCDu);
  EXPECT_EQ(location.column, 0x5A8);
}

TEST(ErrorLog, DeviceSelectsAreActiveLow)
{
  // DQS9A_n (byte n+11 bit 3) and DQS0B_n (byte n+13 bit 0) low.
  const DRAMErrorLocation            location = decodeErrorLog(logWith({0, 0x0F, 0, 0, 0, 0, 0x07, 0xFF, 0xFE}).data(), 640).location;
  std::array<bool, dqsPerSubChannel> onlyLast{};
  onlyLast[9] = true;
  std::array<bool, dqsPerSubChannel> onlyFirst{};
  onlyFirst[0] = true;
  EXPECT_EQ(location.devicesA, onlyLast);
  EXPECT_EQ(location.devicesB, onlyFirst);
}

TEST(ErrorLog, Temperatures)
{
  std::array<unsigned char, errorLogSize> log = logWith(nothingSelected);
  log[19] = 0xA3;  // TS0 LSbs 101, SPD hub 00011
  log[20] = 0x7E;  // TS1 11111, TS0 MSbs 10
  const ErrorLogTemperatures temperatures = decodeErrorLog(log.data(), 640).temperatures;
  EXPECT_EQ(temperatures.spdHub, 3);
  EXPECT_EQ(temperatures.thermalSensor0, 0x15);
  EXPECT_EQ(temperatures.thermalSensor1, 0x1F);
}

TEST(ErrorLog, RefreshSettings)
{
  std::array<unsigned char, errorLogSize> log = logWith(nothingSelected);
  log[18] = 0xBB;  // TUF, wide range, tRFC2, rate indicator, rate code 3
  const ErrorLogRefresh refresh = decodeErrorLog(log.data(), 640).refresh;
  EXPECT_TRUE(refresh.temperatureUpdateFlag);
  EXPECT_TRUE(refresh.wideTemperatureRange);
  EXPECT_TRUE(refresh.fineGranularityRefresh);
  EXPECT_TRUE(refresh.refreshIntervalRateIndicator);
  EXPECT_EQ(refresh.minimumRefreshRate, 3);
}

TEST(ErrorLog, SPDReturnsDecodedLogsAtTheirOffsets)
{
  auto                                          spd = emptySPD();
  const std::array<unsigned char, errorLogSize> log = logWith(nothingSelected);
  std::copy(log.begin(), log.end(), bytesOf(*spd) + 800);
  const std::vector<ErrorLog> logs = spd->getErrorLogs();
  ASSERT_EQ(logs.size(), 1u);
  EXPECT_EQ(logs[0].offset, 800u);
  EXPECT_EQ(logs[0].timestamp.year, 2025);
}

}  // namespace
