#ifndef TIMINGTICKS_H
#define TIMINGTICKS_H

// Timings as clock cycles (ticks). DDR5SPD, XMP3_Profile and EXPO_Profile
// store each timing as a time; its tick count follows from the owner's
// minimum cycle time by the JEDEC rounding algorithm.

#include "utilities.h"

// The refresh timings (tRFC*) are stored in whole nanoseconds, all others in
// picoseconds.
enum class TimeUnit { Picoseconds, Nanoseconds };

// The stored-time accessors of one timing of an Owner, e.g.
// {&DDR5SPD::gettAA, &DDR5SPD::settAA}.
template <class Owner>
struct TimingField {
  unsigned short (Owner::*get)() const;
  void (Owner::*set)(const unsigned short);
  TimeUnit unit = TimeUnit::Picoseconds;
};

template <class Owner>
unsigned short ticksOf(const Owner &owner, const TimingField<Owner> &timing) {
  const unsigned int time = (owner.*timing.get)();
  const unsigned int picoseconds = timing.unit == TimeUnit::Nanoseconds ? time * 1000 : time;
  return utilities::TimeToTicksDDR5(picoseconds, owner.getMinCycleTime());
}

// Stores the shortest time that is at least `ticks` cycles. Nanosecond
// timings can't hit every count, so their ticks can come out one higher.
template <class Owner>
void setTicksOf(Owner &owner, const TimingField<Owner> &timing, const unsigned short ticks) {
  const unsigned int minCycleTime = owner.getMinCycleTime();
  const unsigned short time = timing.unit == TimeUnit::Nanoseconds ? utilities::TicksToNanosecondsDDR5(ticks, minCycleTime)
                                                                   : utilities::TicksToTimeDDR5(ticks, minCycleTime);
  (owner.*timing.set)(time);
}

#endif  // TIMINGTICKS_H
