#pragma once

#include <cstdint>

// Vietnamese lunar calendar (time zone +7), after Ho Ngoc Duc's published
// algorithm: https://www.informatik.uni-leipzig.de/~duc/amlich/
namespace lunar {

struct Date {
  uint8_t day = 0;  // 1..30, 0 = none
  uint8_t month = 0;
  int year = 0;
  bool leap = false;
};

Date fromSolar(int day, int month, int year);

// "Bính Ngọ" is stem(2026) + " " + branch(2026).
const char* yearStem(int lunarYear);
const char* yearBranch(int lunarYear);

}  // namespace lunar
