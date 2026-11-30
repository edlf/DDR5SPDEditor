#ifndef UTILITIES_H
#define UTILITIES_H

#include <string>

#include "ddr5spd_structs.h"

namespace utilities {

// 0.30% per the rounding algorithm per JESD400-5B
constexpr unsigned int correctionFactor = 3;

constexpr double S10E6 = 1000000.0;

unsigned short Crc16(const unsigned char bytes[], unsigned int length);

// Clock cycles of a time in picoseconds, saturating at 65535.
unsigned short TimeToTicksDDR5(const unsigned int picoseconds, const unsigned int minCycleTime);

unsigned short TicksToTimeDDR5(const unsigned int ticks, const unsigned int minCycleTime);

// Inverse of TimeToTicksDDR5(ns * 1000, minCycleTime) for timings stored in
// whole nanoseconds (tRFC*): the smallest ns that is at least
// `ticks` clock cycles. At 1 ns resolution not every tick count exists, so
// the result can round up to the next one.
unsigned short TicksToNanosecondsDDR5(const unsigned int ticks, const unsigned int minCycleTime);

void SetCLSupportedDDR5(ddr5_structs::CAS&, unsigned short cl, bool supported);

bool IsCLSupportedDDR5(const ddr5_structs::CAS&, unsigned short cl);

unsigned short ConvertByteToVoltageDDR5(const unsigned char val);

// value as one SPD byte; throws std::out_of_range, naming the field, above 255.
unsigned char CheckedByte(const unsigned short value, const char* field);

// Voltages are in hundredths of a volt, stored in 0.05 V steps: rounds to the
// nearest step and throws std::out_of_range above maxVoltageDDR5 (7.95 V).
constexpr unsigned short maxVoltageDDR5 = 795;
unsigned char            ConvertVoltageToByteDDR5(const unsigned short voltage);

void SetBit(unsigned char& bits, const unsigned short bitNumber, const bool value);

bool GetBit(unsigned char bits, unsigned short bitNumber);

// Fixed-size text fields: NUL-terminated only when shorter than maxLength.
std::string GetCString(const char* source, const size_t maxLength);
void        SetCString(const std::string value, const size_t maxLength, char* destination);

unsigned short convert_date_byte(const unsigned char);

unsigned char convert_to_date_byte(const unsigned short);

// Clock frequency in MHz for a cycle time in ps, rounded to the nearest
// 100 MHz: cycle times are stored rounded, e.g. 278 ps for DDR5-7200 (3600 MHz).
// 0 ps (no cycle time) gives 0.
unsigned int CycleTimeToFrequencyDDR5(const unsigned int minCycleTime);

}  // namespace utilities

#endif  // UTILITIES_H
