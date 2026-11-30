// Tests for le16, the 16-bit SPD field type. The SPD stores multi-byte values
// least significant byte first; le16 must read and write that order on any
// host, so these tests check bytes, never the host's own integer layout.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "ddr5spd_structs.h"

using namespace ddr5_structs;

namespace {

// Byte order is fixed at compile time: these hold regardless of the host's
// endianness, because constant evaluation doesn't depend on it.
constexpr le16 fromBytes(unsigned char low, unsigned char high) {
  return le16{{low, high}};
}

constexpr le16 written(unsigned short value) {
  le16 field{};
  field = value;
  return field;
}

static_assert(fromBytes(0x34, 0x12) == 0x1234);
static_assert(fromBytes(0xFF, 0x00) == 0x00FF);
static_assert(fromBytes(0x00, 0xFF) == 0xFF00);
static_assert(written(0xABCD).bytes[0] == 0xCD && written(0xABCD).bytes[1] == 0xAB);

TEST(Le16, IsTwoRawBytes) {
  EXPECT_EQ(sizeof(le16), 2u);
  EXPECT_EQ(alignof(le16), 1u);
  EXPECT_TRUE(std::is_trivially_copyable_v<le16>);
  EXPECT_TRUE(std::is_standard_layout_v<le16>);
}

TEST(Le16, ReadsLowByteFirst) {
  EXPECT_EQ(fromBytes(0x34, 0x12), 0x1234);
  EXPECT_EQ(fromBytes(0x65, 0x01), 357);  // tCKmin of DDR5-5600
  EXPECT_EQ(fromBytes(0x00, 0x00), 0);
  EXPECT_EQ(fromBytes(0xFF, 0xFF), 0xFFFF);
}

TEST(Le16, WritesLowByteFirst) {
  le16 field{};
  field = 0x1234;
  EXPECT_EQ(field.bytes[0], 0x34);
  EXPECT_EQ(field.bytes[1], 0x12);
  field = 16428;  // 0x402C, tAA of DDR5-5600 CL46
  EXPECT_EQ(field.bytes[0], 0x2C);
  EXPECT_EQ(field.bytes[1], 0x40);
}

TEST(Le16, EveryValueRoundTrips) {
  for (unsigned int value = 0; value <= 0xFFFF; value++) {
    le16 field{};
    field = static_cast<unsigned short>(value);
    ASSERT_EQ(field.bytes[0], value & 0xFF) << value;
    ASSERT_EQ(field.bytes[1], value >> 8) << value;
    ASSERT_EQ(static_cast<unsigned short>(field), value) << value;
  }
}

TEST(Le16, MatchesAManualDecodeOfTheSameMemory) {
  // Copying raw bytes into an le16 and decoding them by hand must agree.
  for (unsigned int value : {0x0000u, 0x0102u, 0x8001u, 0xBEEFu, 0xFFFFu}) {
    const unsigned char raw[2] = {static_cast<unsigned char>(value & 0xFF), static_cast<unsigned char>(value >> 8)};
    le16 field;
    std::memcpy(&field, raw, sizeof(field));
    EXPECT_EQ(static_cast<unsigned short>(field), value);
  }
}

TEST(Le16, WritingAFieldTouchesOnlyItsTwoBytes) {
  // tAA is bytes 30-31; its neighbours are byte 29 (reserved) and tRCD at 32.
  SPD_Struct spd;
  std::memset(&spd, 0xA5, sizeof(spd));
  spd.tAA = 0x1234;
  const auto *b = reinterpret_cast<const unsigned char *>(&spd);
  EXPECT_EQ(b[29], 0xA5);
  EXPECT_EQ(b[30], 0x34);
  EXPECT_EQ(b[31], 0x12);
  EXPECT_EQ(b[32], 0xA5);
}

TEST(Le16, ZeroInitialisedStructsAreZero) {
  const SPD_Struct spd{};
  EXPECT_EQ(spd.minCycleTime, 0);
  EXPECT_EQ(spd.checksum, 0);
  const XMP_ProfileStruct xmp{};
  EXPECT_EQ(xmp.tAA, 0);
}

// Every 16-bit field of the SPD struct must decode to the value of its two
// bytes in the file, read by hand as low byte + 256 * high byte.
TEST(Le16, SampleFieldsMatchTheirBytes) {
  std::ifstream file(std::string(SPD_EXAMPLES_DIR) + "/DDR5 XMP+EXPO.spd", std::ios::binary);
  const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
  ASSERT_EQ(bytes.size(), eepromBaseSize);
  SPD_Struct spd;
  std::memcpy(&spd, bytes.data(), sizeof(spd));

  auto at = [&](size_t offset) { return static_cast<unsigned int>(bytes[offset] | (bytes[offset + 1] << 8)); };
  const struct {
    const char *name;
    size_t offset;
    unsigned int value;
  } fields[] = {
      {"minCycleTime", offsetof(SPD_Struct, minCycleTime), spd.minCycleTime},
      {"maxCycleTime", offsetof(SPD_Struct, maxCycleTime), spd.maxCycleTime},
      {"tAA", offsetof(SPD_Struct, tAA), spd.tAA},
      {"tRC", offsetof(SPD_Struct, tRC), spd.tRC},
      {"tRFC1_slr", offsetof(SPD_Struct, tRFC1_slr), spd.tRFC1_slr},
      {"tFAW", offsetof(SPD_Struct, tFAW), spd.tFAW},
      {"spdHub.manufacturer", offsetof(SPD_Struct, spdHub), spd.spdHub.manufacturer},
      {"pmic0.manufacturer", offsetof(SPD_Struct, pmic0), spd.pmic0.manufacturer},
      {"checksum", offsetof(SPD_Struct, checksum), spd.checksum},
      {"moduleManufacturer", offsetof(SPD_Struct, moduleManufacturer), spd.moduleManufacturer},
      {"dramManufacturer", offsetof(SPD_Struct, dramManufacturer), spd.dramManufacturer},
      {"XMP profile 1 tAA", offsetof(SPD_Struct, xmpExpoBlock) + offsetof(XMP_Struct, profile1) + offsetof(XMP_ProfileStruct, tAA),
       spd.xmpExpoBlock.xmpOnly.profile1.tAA},
      {"XMP header checksum", offsetof(SPD_Struct, xmpExpoBlock) + offsetof(XMP_HeaderStruct, checksum), spd.xmpExpoBlock.xmpOnly.header.checksum},
      {"EXPO profile 1 tAA",
       offsetof(SPD_Struct, xmpExpoBlock) + offsetof(XMP_EXPO_Hybrid_Struct, expo_struct) + offsetof(EXPO_Struct, profile1) + offsetof(EXPO_ProfileStruct, tAA),
       spd.xmpExpoBlock.hybrid.expo_struct.profile1.tAA},
  };
  for (const auto &f : fields) {
    EXPECT_EQ(f.value, at(f.offset)) << f.name;
  }
  // Spot-check known values so a decode that's wrong in both places fails too.
  EXPECT_EQ(spd.minCycleTime, 416);       // bytes 20-21 = A0 01
  EXPECT_EQ(spd.moduleManufacturer, 0xEF04);  // bytes 512-513 = 04 EF
}

}  // namespace
