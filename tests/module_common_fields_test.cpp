// Tests for the common module bytes 193 and 230-235 (JESD400-5D Annex A.0)
// and the manufacturing information in bytes 512-554 (section 20).

#include <gtest/gtest.h>

#include "ddr5spd.h"
#include "test_helpers.h"

using namespace ddr5_structs;
using namespace test_helpers;

namespace {

TEST(HashingSequence, Byte193Bits2To0)
{
  auto spd = emptySPD();
  bytesOf(*spd)[193] = 0xF8;  // reserved bits survive
  spd->setHashingSequence(HashingSequence::Algorithm1);
  EXPECT_EQ(bytesOf(*spd)[193], 0xF9);
}

TEST(HashingSequence, ReservedCodeReadsAsReserved)
{
  auto spd = emptySPD();
  bytesOf(*spd)[193] = 0x02;
  EXPECT_EQ(spd->getHashingSequence(), HashingSequence::Reserved);
}

TEST(Dimensions, NominalHeightIsByte230Bits4To0)
{
  auto spd = emptySPD();
  spd->setNominalHeightCode(0x11);  // Table 97: 31 < height <= 32 mm
  EXPECT_EQ(bytesOf(*spd)[230], 0x11);
}

TEST(Dimensions, NominalHeightIgnoresCodeWithoutEncoding)
{
  auto spd = emptySPD();
  spd->setNominalHeightCode(maxNominalHeightCode + 1);
  EXPECT_EQ(bytesOf(*spd)[230], 0x00);
}

TEST(Dimensions, ThicknessHasOneNibblePerSide)
{
  auto spd = emptySPD();
  spd->setMaximumThicknessCode(ModuleSide::Front, 0x2);
  spd->setMaximumThicknessCode(ModuleSide::Back, 0xF);
  EXPECT_EQ(bytesOf(*spd)[231], 0xF2);  // Table 98
}

TEST(RawCard, DesignAndRevision)
{
  auto spd = emptySPD();
  spd->setReferenceRawCard({0x14, 3});  // raw card AA, revision 3
  EXPECT_EQ(bytesOf(*spd)[232], 0x74);
  EXPECT_EQ(rawCardDesignName(spd->getReferenceRawCard().design), "AA");
}

TEST(RawCard, NoReferenceDesignIsCodedAs0xFF)
{
  auto spd = emptySPD();
  spd->setReferenceRawCard({rawCardDesignNone, 0});
  EXPECT_EQ(bytesOf(*spd)[232], 0xFF);  // Table 99 note
}

TEST(RawCard, ReservedDesignIsIgnored)
{
  auto spd = emptySPD();
  spd->setReferenceRawCard({0x1E, 0});
  EXPECT_EQ(bytesOf(*spd)[232], 0x00);
}

TEST(RawCard, DesignNamesSkipLettersTheSpecSkips)
{
  EXPECT_EQ(rawCardDesignName(0x08), "J");  // no I
  EXPECT_EQ(rawCardDesignName(0x0D), "P");  // no O
  EXPECT_EQ(rawCardDesignName(0x1D), "AK");
  EXPECT_EQ(rawCardDesignName(0x1E), "");
}

TEST(ModuleOrganization, PackageRanksAreBits5To3)
{
  auto spd = emptySPD();
  spd->setPackageRanks(2);
  EXPECT_EQ(bytesOf(*spd)[234], 0x08);  // Table 101
  EXPECT_EQ(spd->getPackageRanks(), 2);
}

TEST(ModuleOrganization, PackageRanksOutsideOneToEightAreIgnored)
{
  auto spd = emptySPD();
  spd->setPackageRanks(9);
  spd->setPackageRanks(0);
  EXPECT_EQ(spd->getPackageRanks(), 1);
}

TEST(ModuleOrganization, RankMixIsBit6)
{
  auto spd = emptySPD();
  spd->setAsymmetrical(true);
  EXPECT_EQ(bytesOf(*spd)[234], 0x40);
}

TEST(BusWidth, TwoSubChannelsOf32BitsWithEC8)
{
  // Table 105: EC8 RDIMM, 2 x (32 + 8) bits, coded 001 10 010.
  auto spd = emptySPD();
  spd->setSubChannels(2);
  spd->setPrimaryBusWidth(32);
  spd->setBusWidthExtension(8);
  EXPECT_EQ(bytesOf(*spd)[235], 0x32);
}

TEST(BusWidth, ReadsNonECCUDIMMSample)
{
  auto spd = loadSample("Sample DDR5 5600.spd");
  EXPECT_EQ(spd->getSubChannels(), 2);
  EXPECT_EQ(spd->getPrimaryBusWidth(), 32);
  EXPECT_EQ(spd->getBusWidthExtension(), 0);
}

TEST(BusWidth, ValuesWithoutEncodingAreIgnored)
{
  auto spd = emptySPD();
  spd->setSubChannels(3);
  spd->setPrimaryBusWidth(40);
  spd->setBusWidthExtension(2);
  EXPECT_EQ(bytesOf(*spd)[235], 0x00);
}

TEST(Manufacturing, ModuleManufacturerGetsOddParity)
{
  // Table 166: Fujitsu (bank 1, code 04) is 0x80 0x04.
  auto spd = emptySPD();
  spd->setModuleManufacturer(0x0400);
  EXPECT_EQ(bytesOf(*spd)[512], 0x80);
  EXPECT_EQ(bytesOf(*spd)[513], 0x04);
}

TEST(Manufacturing, ParityBitIsClearedWhenCountIsOdd)
{
  // Table 166: US Modular (bank 5, code A8) is 0x04 0xA8.
  auto spd = emptySPD();
  spd->setModuleManufacturer(0xA884);
  EXPECT_EQ(spd->getModuleManufacturer(), 0xA804);
}

TEST(Manufacturing, UnchangedManufacturerKeepsItsBytes)
{
  auto spd = emptySPD();  // 00 00: no parity bit
  spd->setModuleManufacturer(0x0000);
  EXPECT_EQ(bytesOf(*spd)[512], 0x00);
}

TEST(Manufacturing, DRAMManufacturerGetsOddParity)
{
  auto spd = emptySPD();
  spd->setDRAMManufacturer(0xCE00);  // bank 1
  EXPECT_EQ(bytesOf(*spd)[552], 0x80);
  EXPECT_EQ(bytesOf(*spd)[553], 0xCE);
}

TEST(Manufacturing, SerialNumberIsBytes517To520InOrder)
{
  auto spd = emptySPD();
  spd->setSerialNumber(0x12345678);
  const unsigned char* b = bytesOf(*spd);
  EXPECT_EQ(std::vector<unsigned char>(b + 517, b + 521), (std::vector<unsigned char>{0x12, 0x34, 0x56, 0x78}));
  EXPECT_EQ(spd->getSerialNumber(), 0x12345678u);
}

TEST(Manufacturing, SingleByteFields)
{
  auto spd = emptySPD();
  spd->setManufacturingLocation(0x0A);
  spd->setModuleRevisionCode(0x31);
  spd->setDRAMStepping(0x41);  // Table 169: stepping A
  const unsigned char* b = bytesOf(*spd);
  EXPECT_EQ(b[514], 0x0A);
  EXPECT_EQ(b[551], 0x31);
  EXPECT_EQ(b[554], 0x41);
}

}  // namespace
