#include "profilebytes.h"

#include <cstring>
#include <stdexcept>
#include <string>

using namespace ddr5_structs;

namespace {

template <class Profile>
Profile profileFromBytes(const QByteArray &bytes, const char *kind) {
  if (static_cast<size_t>(bytes.size()) != sizeof(Profile)) {
    throw std::invalid_argument(std::string(kind) + " profile must be " + std::to_string(sizeof(Profile)) + " bytes, got " +
                                std::to_string(bytes.size()));
  }
  Profile profile;
  std::memcpy(&profile, bytes.constData(), sizeof(Profile));
  return profile;
}

template <class Profile>
QByteArray profileToBytes(const Profile &profile) {
  return QByteArray(reinterpret_cast<const char *>(&profile), sizeof(Profile));
}

}  // namespace

XMP_ProfileStruct xmpProfileFromBytes(const QByteArray &bytes) {
  return profileFromBytes<XMP_ProfileStruct>(bytes, "An XMP");
}

EXPO_ProfileStruct expoProfileFromBytes(const QByteArray &bytes) {
  return profileFromBytes<EXPO_ProfileStruct>(bytes, "An EXPO");
}

QByteArray toBytes(const XMP_ProfileStruct &profile) {
  return profileToBytes(profile);
}

QByteArray toBytes(const EXPO_ProfileStruct &profile) {
  return profileToBytes(profile);
}
