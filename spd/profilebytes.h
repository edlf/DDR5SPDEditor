#ifndef PROFILEBYTES_H
#define PROFILEBYTES_H

// XMP 3.0 and EXPO profiles as raw bytes, the format of exported profile
// files: an XMP profile is 64 bytes, an EXPO profile 40.

#include <QByteArray>

#include "ddr5spd_structs.h"

// Throw std::invalid_argument if bytes isn't exactly one profile long.
ddr5_structs::XMP_ProfileStruct  xmpProfileFromBytes(const QByteArray& bytes);
ddr5_structs::EXPO_ProfileStruct expoProfileFromBytes(const QByteArray& bytes);

QByteArray toBytes(const ddr5_structs::XMP_ProfileStruct& profile);
QByteArray toBytes(const ddr5_structs::EXPO_ProfileStruct& profile);

#endif  // PROFILEBYTES_H
