#pragma once

#include <cstddef>
#include <cstdint>

// Charge estimate for boards that only measure the cell voltage (Xteink X4).
// Same anchors as the SDK's 10% notches, read in between them: the notches alone
// flip between 80 and 90 whenever the voltage rests near 4.02 V.
namespace battery_curve {

// Tenths of a percent, 0..1000. 0 mV is a failed read and never reads as full.
constexpr int tenthsFromMillivolts(const int millivolts) {
  constexpr int MV[] = {3450, 3680, 3740, 3770, 3790, 3820, 3870, 3920, 3980, 4060, 4200};
  constexpr int LAST = sizeof(MV) / sizeof(MV[0]) - 1;
  if (millivolts <= MV[0]) return 0;
  if (millivolts >= MV[LAST]) return 1000;
  int i = 1;
  while (millivolts >= MV[i]) ++i;
  return (i - 1) * 100 + (millivolts - MV[i - 1]) * 100 / (MV[i] - MV[i - 1]);
}

// The percentage to show: whole numbers that ignore a wobble under 2%, which is
// what one page refresh or a short rest does to the voltage.
constexpr int shownPercent(const int tenths, const int shown) {
  const int difference = tenths - shown * 10;
  if (difference > -20 && difference < 20 && tenths > 0 && tenths < 1000) return shown;
  return (tenths + 5) / 10;
}

}  // namespace battery_curve
