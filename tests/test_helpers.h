#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

// Shared helpers for the unit tests: reading the sample dumps in
// "SPD examples/" (SPD_EXAMPLES_DIR) and building SPD objects from bytes.

#include <QByteArray>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "ddr5spd.h"
#include "timingticks.h"

namespace test_helpers {

// A sample file's bytes, unsigned so they compare cleanly with byte values.
inline std::vector<unsigned char> sampleBytes(const std::string &name) {
  std::ifstream file(std::string(SPD_EXAMPLES_DIR) + "/" + name, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

// A sample file as the library reads files.
inline QByteArray sampleFile(const std::string &name) {
  const std::vector<unsigned char> bytes = sampleBytes(name);
  return QByteArray(reinterpret_cast<const char *>(bytes.data()), static_cast<qsizetype>(bytes.size()));
}

// DDR5SPD can't be copied (its bundles refer to its own bytes), so these
// return it on the heap.
inline std::unique_ptr<DDR5SPD> loadSPD(const std::vector<unsigned char> &bytes) {
  ddr5_structs::SPD_Struct raw;
  std::memcpy(&raw, bytes.data(), sizeof(raw));
  return std::make_unique<DDR5SPD>(raw);
}

inline std::unique_ptr<DDR5SPD> loadSample(const std::string &name) {
  return loadSPD(sampleBytes(name));
}

inline std::unique_ptr<DDR5SPD> emptySPD() {
  return std::make_unique<DDR5SPD>(ddr5_structs::SPD_Struct{});
}

inline constexpr TimingField<DDR5SPD> jedecTAA{&DDR5SPD::gettAA, &DDR5SPD::settAA};
inline constexpr TimingField<DDR5SPD> jedecTRFC1{&DDR5SPD::gettRFC1_slr, &DDR5SPD::settRFC1_slr, TimeUnit::Nanoseconds};

inline unsigned char *bytesOf(DDR5SPD &spd) {
  return reinterpret_cast<unsigned char *>(&spd.spdStruct);
}

inline const unsigned char *bytesOf(const DDR5SPD &spd) {
  return reinterpret_cast<const unsigned char *>(&spd.spdStruct);
}

}  // namespace test_helpers

#endif  // TEST_HELPERS_H
