#include "utilities.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace utilities {

unsigned short Crc16(const unsigned char bytes[], unsigned int length) {
  unsigned int crc = 0;

  for (unsigned int byteIndex = 0; byteIndex < length; byteIndex++) {
    crc ^= bytes[byteIndex] << 8;
    for (unsigned int bit = 0; bit < 8; bit++) {
      if ((crc & 0x8000) == 0x8000) {
        crc = (crc << 1) ^ 0x1021;
      } else {
        crc <<= 1;
      }
    }
  }

  return (crc & 0xFFFF);
}

// JESD400-5 Rounding Algorithm (section 8.1.20). Parameters of 0 ps aren't
// rounded: they stay 0 clocks.
unsigned short TimeToTicksDDR5(const unsigned int picoseconds, const unsigned int minCycleTime) {
  if (minCycleTime == 0 || picoseconds == 0) {
    return 0;
  }

  // Everything scaled by 1000 and in 64 bits: nanosecond timings arrive here
  // multiplied by 1000 and would overflow 32 bits past about 4.3 us.
  const unsigned long long corrected = static_cast<unsigned long long>(picoseconds) * (1000 - correctionFactor);
  // Adding 1 (scaled) and truncating rounds up to the next whole clock.
  const unsigned long long ticks = (corrected / minCycleTime + 1000) / 1000;
  return static_cast<unsigned short>(std::min(ticks, 65535ULL));
}

unsigned short TicksToTimeDDR5(const unsigned int ticks, const unsigned int minCycleTime) {
  if (minCycleTime == 0 || ticks == 0) {
    return 0;
  }

  double frequency = (1.0 / (minCycleTime));
  double time = (S10E6 * ticks - S10E6) / ((1000 - correctionFactor) * frequency);

  // Round up
  time += 1000.0;

  // Timings are 16-bit picosecond fields: saturate instead of wrapping.
  return static_cast<unsigned short>(std::min(time / 1000, 65535.0));
}

unsigned short TicksToNanosecondsDDR5(const unsigned int ticks, const unsigned int minCycleTime) {
  if (minCycleTime == 0 || ticks == 0) {
    return 0;
  }

  // Start from the exact picosecond inverse, then step to the smallest whole
  // nanosecond value that converts back to at least `ticks`.
  const double           picoseconds = (ticks - 1) * minCycleTime * 1000.0 / (1000 - correctionFactor);
  unsigned int           ns = static_cast<unsigned int>(picoseconds / 1000);
  constexpr unsigned int maxNs = 65535;

  while (ns < maxNs && TimeToTicksDDR5(ns * 1000, minCycleTime) < ticks) {
    ns++;
  }
  while (ns > 0 && TimeToTicksDDR5((ns - 1) * 1000, minCycleTime) >= ticks) {
    ns--;
  }
  return static_cast<unsigned short>(ns);
}

void SetCLSupportedDDR5(ddr5_structs::CAS& clSupported, unsigned short cl, bool supported) {
  // All valid CAS latencies are even numbers between 20 and 98
  if ((cl < ddr5_structs::minCASLatency) || (cl > ddr5_structs::maxCASLatency) || (cl % 2 != 0)) {
    return;
  }

  unsigned int mask[] = {1, 2, 4, 8, 16, 32, 64, 128};

  const int offset = ddr5_structs::minCASLatency;
  int       bit = (cl - offset) / 2;

  if (cl >= 20 && cl <= 34) {
    int index = bit;
    if (supported) {
      clSupported.byte1 |= mask[index];
    } else {
      clSupported.byte1 &= ~mask[index];
    }
  } else if (cl >= 36 && cl <= 50) {
    int index = bit - 8;
    if (supported) {
      clSupported.byte2 |= mask[index];
    } else {
      clSupported.byte2 &= ~mask[index];
    }
  } else if (cl >= 52 && cl <= 66) {
    int index = bit - 16;
    if (supported) {
      clSupported.byte3 |= mask[index];
    } else {
      clSupported.byte3 &= ~mask[index];
    }
  } else if (cl >= 68 && cl <= 82) {
    int index = bit - 24;
    if (supported) {
      clSupported.byte4 |= mask[index];
    } else {
      clSupported.byte4 &= ~mask[index];
    }
  } else if (cl >= 84 && cl <= 98) {
    int index = bit - 32;
    if (supported) {
      clSupported.byte5 |= mask[index];
    } else {
      clSupported.byte5 &= ~mask[index];
    }
  }
}

bool IsCLSupportedDDR5(const ddr5_structs::CAS& clSupported, unsigned short cl) {
  unsigned int mask[] = {1, 2, 4, 8, 16, 32, 64, 128};

  // All valid CAS latencies are even numbers between 20 and 98
  if (cl < ddr5_structs::minCASLatency || cl > ddr5_structs::maxCASLatency || (cl % 2 != 0)) {
    return false;
  }

  const int offset = ddr5_structs::minCASLatency;
  int       bit = (cl - offset) / 2;

  if (cl >= 20 && cl <= 34) {
    int index = bit;
    return (clSupported.byte1 & mask[index]) == mask[index];
  } else if (cl >= 36 && cl <= 50) {
    int index = bit - 8;
    return (clSupported.byte2 & mask[index]) == mask[index];
  } else if (cl >= 52 && cl <= 66) {
    int index = bit - 16;
    return (clSupported.byte3 & mask[index]) == mask[index];
  } else if (cl >= 68 && cl <= 82) {
    int index = bit - 24;
    return (clSupported.byte4 & mask[index]) == mask[index];
  } else if (cl >= 84 && cl <= 98) {
    int index = bit - 32;
    return (clSupported.byte5 & mask[index]) == mask[index];
  }

  // Should never reach this point
  return false;
}

unsigned char CheckedByte(const unsigned short value, const char* field) {
  if (value > 0xFF) {
    throw std::out_of_range(std::string(field) + " must fit in one byte (0-255), got " + std::to_string(value));
  }
  return static_cast<unsigned char>(value);
}

unsigned short ConvertByteToVoltageDDR5(const unsigned char val) {
  unsigned short ones = (val >> 5);
  unsigned short hundredths = (val & 0x1F);

  return (ones * 100 + hundredths * 5);
}

unsigned char ConvertVoltageToByteDDR5(const unsigned short voltage) {
  if (voltage > maxVoltageDDR5) {
    throw std::out_of_range("A DDR5 voltage can be at most " + std::to_string(maxVoltageDDR5) + " (hundredths of a volt), got " + std::to_string(voltage));
  }
  // Bits 7-5 are whole volts, bits 4-0 the rest in 0.05 V steps (0-19).
  const unsigned short steps = (voltage + 2) / 5;
  return static_cast<unsigned char>(((steps / 20) << 5) | (steps % 20));
}

void SetBit(unsigned char& bits, const unsigned short bitNumber, const bool value) {
  if (value) {
    bits |= (1 << bitNumber);
  } else {
    bits &= (0xFF ^ (1 << bitNumber));
  }
}

bool GetBit(unsigned char bits, unsigned short bitNumber) {
  return ((bits & (1 << bitNumber)) != 0);
}

std::string GetCString(const char* source, const size_t maxLength) {
  return std::string(source, std::find(source, source + maxLength, '\0'));
}

void SetCString(const std::string value, const size_t maxLength, char* destination) {
  std::string str = value.substr(0, std::min(maxLength, value.size()));

  for (size_t index = 0; index < str.size(); ++index) {
    destination[index] = str[index];
  }
  for (size_t index = str.size(); index < maxLength; ++index) {
    destination[index] = 0;
  }
}

// Manufacturing dates are BCD: 0x24 is year (or week) 24.
unsigned short convert_date_byte(const unsigned char byte) {
  const unsigned int tens = byte >> 4;
  const unsigned int ones = byte & 0xF;
  if (tens > 9 || ones > 9) {
    return 0;  // not a valid BCD byte
  }
  return tens * 10 + ones;
}

unsigned char convert_to_date_byte(const unsigned short value) {
  const unsigned int clamped = std::min<unsigned int>(value, 99);
  return static_cast<unsigned char>(((clamped / 10) << 4) | (clamped % 10));
}

unsigned int CycleTimeToFrequencyDDR5(const unsigned int minCycleTime) {
  if (minCycleTime == 0) {
    return 0;
  }
  constexpr unsigned int picosecondsPerMicrosecond = 1000000;
  constexpr unsigned int step = 100;
  return (picosecondsPerMicrosecond + step / 2 * minCycleTime) / (step * minCycleTime) * step;
}

}  // namespace utilities
