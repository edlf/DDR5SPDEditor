#ifndef BITFIELD_H
#define BITFIELD_H

#include <stddef.h>

#include <algorithm>
#include <array>

// Reading and writing the bit fields that SPD bytes pack several values into.
namespace bitfield {

inline unsigned char bits(unsigned char byte, unsigned int shift, unsigned int width) {
  return (byte >> shift) & ((1u << width) - 1);
}

inline void setBits(unsigned char& byte, unsigned int shift, unsigned int width, unsigned int value) {
  const unsigned char mask = ((1u << width) - 1) << shift;
  byte = (byte & ~mask) | ((value << shift) & mask);
}

// Value of a bit-field code, or 0 if the spec reserves that code.
template <size_t N>
unsigned short decodeField(const std::array<unsigned short, N>& values, unsigned int code) {
  return code < N ? values[code] : 0;
}

// Bit-field code for a value, or -1 if the value has no encoding.
template <size_t N>
int encodeField(const std::array<unsigned short, N>& values, unsigned short value) {
  const auto it = std::find(values.begin(), values.end(), value);
  return it == values.end() ? -1 : static_cast<int>(it - values.begin());
}

}  // namespace bitfield

#endif  // BITFIELD_H
