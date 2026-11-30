#include "errorlog.h"

#include "bitfield.h"
#include "utilities.h"

using bitfield::bits;
using utilities::GetBit;

namespace {

constexpr unsigned short timestampBaseYear = 2020;

// Bytes n+5 to n+13, Table 172.
DRAMErrorLocation decodeLocation(const unsigned char* bytes) {
  DRAMErrorLocation location{};
  location.cpu = bits(bytes[0], 3, 3);
  location.memoryController = static_cast<unsigned char>((bits(bytes[0], 0, 2) << 2) | bits(bytes[1], 6, 2));
  location.dimm = bits(bytes[1], 4, 1);
  location.ranksA = {!GetBit(bytes[1], 3), !GetBit(bytes[1], 2)};
  location.ranksB = {!GetBit(bytes[1], 1), !GetBit(bytes[1], 0)};
  location.pseudoChannel = GetBit(bytes[2], 7);
  location.parity = GetBit(bytes[2], 6);
  location.chipID3OrRow17 = GetBit(bytes[2], 5);
  location.chipID = bits(bytes[2], 2, 3);
  location.bankGroup = static_cast<unsigned char>((bits(bytes[2], 0, 2) << 1) | bits(bytes[3], 7, 1));
  location.bankAddress = bits(bytes[3], 5, 2);
  location.row = (bits(bytes[3], 0, 5) << 12) | (bytes[4] << 4) | bits(bytes[5], 4, 4);
  location.column = static_cast<unsigned short>(((bits(bytes[5], 0, 4) << 4) | bits(bytes[6], 4, 4)) << 3);
  // DQS9A_n is byte n+11 bit 3, down to DQS0B_n at byte n+13 bit 0: one
  // 24-bit run of active-low selects.
  const unsigned int strobes = (bits(bytes[6], 0, 4) << 16) | (bytes[7] << 8) | bytes[8];
  for (size_t dqs = 0; dqs < dqsPerSubChannel; dqs++) {
    location.devicesB[dqs] = ((strobes >> dqs) & 1) == 0;
    location.devicesA[dqs] = ((strobes >> (dqsPerSubChannel + dqs)) & 1) == 0;
  }
  return location;
}

// Byte n+18, Table 174.
ErrorLogRefresh decodeRefresh(const unsigned char byte) {
  return {GetBit(byte, 7), GetBit(byte, 5), GetBit(byte, 4), GetBit(byte, 3), bits(byte, 0, 3)};
}

// Bytes n+19 and n+20, Table 175.
ErrorLogTemperatures decodeTemperatures(const unsigned char* bytes) {
  return {bits(bytes[0], 0, 5), static_cast<unsigned char>((bits(bytes[1], 0, 2) << 3) | bits(bytes[0], 5, 3)), bits(bytes[1], 2, 5)};
}

}  // namespace

bool ErrorLogTimestamp::isValid() const {
  return month >= 1 && month <= 12 && day >= 1 && day <= 31 && hour < 24 && minute < 60 && second < 60;
}

bool hasErrorLogAnchor(const unsigned char* bytes) {
  return bytes[0] == '_' && bytes[1] == 'F' && bytes[2] == 'L' && bytes[3] == '_';
}

// Bytes n+14 to n+17 pack year(6) month(4) day(5) hour(5) minute(6) second(6).
ErrorLogTimestamp decodeErrorLogTimestamp(const unsigned char* timestamp) {
  return {static_cast<unsigned short>(timestampBaseYear + bits(timestamp[0], 2, 6)),
          static_cast<unsigned char>((bits(timestamp[0], 0, 2) << 2) | bits(timestamp[1], 6, 2)),
          bits(timestamp[1], 1, 5),
          static_cast<unsigned char>((bits(timestamp[1], 0, 1) << 4) | bits(timestamp[2], 4, 4)),
          static_cast<unsigned char>((bits(timestamp[2], 0, 4) << 2) | bits(timestamp[3], 6, 2)),
          bits(timestamp[3], 0, 6)};
}

ErrorLog decodeErrorLog(const unsigned char* bytes, const size_t offset) {
  const unsigned char header = bytes[4];
  return {offset,
          bits(header, 6, 2),
          GetBit(header, 0),
          GetBit(header, 1),
          GetBit(header, 2),
          GetBit(header, 3),
          GetBit(header, 4),
          decodeLocation(bytes + 5),
          decodeErrorLogTimestamp(bytes + 14),
          decodeRefresh(bytes[18]),
          decodeTemperatures(bytes + 19)};
}
