// Prints every day of the requested years; checks known Vietnamese dates.
#include <LunarCalendar.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

int main(int argc, char** argv) {
  struct Known {
    int d, m, y, ld, lm, ly;
    bool leap;
  };
  static constexpr Known known[] = {
      {10, 2, 2024, 1, 1, 2024, false}, {29, 1, 2025, 1, 1, 2025, false}, {25, 7, 2025, 1, 6, 2025, true},
      {17, 2, 2026, 1, 1, 2026, false}, {25, 9, 2026, 15, 8, 2026, false}, {25, 12, 2026, 17, 11, 2026, false},
      {6, 2, 2027, 1, 1, 2027, false},  {26, 1, 2028, 1, 1, 2028, false},  {22, 3, 2023, 1, 2, 2023, true},
  };
  int failed = 0;
  for (const auto& k : known) {
    const auto got = lunar::fromSolar(k.d, k.m, k.y);
    if (got.day != k.ld || got.month != k.lm || got.year != k.ly || got.leap != k.leap) {
      printf("FAIL %d/%d/%d -> %d/%d/%d leap=%d\n", k.d, k.m, k.y, got.day, got.month, got.year, got.leap);
      ++failed;
    }
  }
  if (strcmp(lunar::yearStem(2026), "Bính") != 0 || strcmp(lunar::yearBranch(2026), "Ngọ") != 0) ++failed;
  if (argc == 3) {
    static constexpr int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (int y = atoi(argv[1]); y <= atoi(argv[2]); ++y)
      for (int m = 1; m <= 12; ++m)
        for (int d = 1; d <= days[m - 1] + (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)); ++d) {
          const auto l = lunar::fromSolar(d, m, y);
          printf("%d-%d-%d %d %d %d %d\n", y, m, d, l.day, l.month, l.year, l.leap);
        }
    return failed;
  }
  puts(failed ? "FAILED" : "lunar calendar: all known dates match");
  return failed != 0;
}
