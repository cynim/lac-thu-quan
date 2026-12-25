#include "LunarCalendar.h"

#include <cmath>

namespace lunar {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRad = kPi / 180.0;
constexpr double kTimeZone = 7.0;
constexpr double kMonth = 29.530588853;

long floorToLong(const double x) { return static_cast<long>(std::floor(x)); }

long julianDay(const int d, const int m, const int y) {
  const int a = (14 - m) / 12;
  const long yy = y + 4800L - a;
  const int mm = m + 12 * a - 3;
  return d + (153 * mm + 2) / 5 + 365 * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
}

// Day of the k-th new moon since 1900-01-01.
long newMoonDay(const long k) {
  const double t = static_cast<double>(k) / 1236.85;
  const double t2 = t * t;
  const double t3 = t2 * t;
  const double mean = 2415020.75933 + 29.53058868 * k + 0.0001178 * t2 - 0.000000155 * t3 +
                      0.00033 * std::sin((166.56 + 132.87 * t - 0.009173 * t2) * kRad);
  const double m = (359.2242 + 29.10535608 * k - 0.0000333 * t2 - 0.00000347 * t3) * kRad;
  const double mp = (306.0253 + 385.81691806 * k + 0.0107306 * t2 + 0.00001236 * t3) * kRad;
  const double f = (21.2964 + 390.67050646 * k - 0.0016528 * t2 - 0.00000239 * t3) * kRad;
  double c = (0.1734 - 0.000393 * t) * std::sin(m) + 0.0021 * std::sin(2 * m);
  c += -0.4068 * std::sin(mp) + 0.0161 * std::sin(2 * mp) - 0.0004 * std::sin(3 * mp);
  c += 0.0104 * std::sin(2 * f) - 0.0051 * std::sin(m + mp) - 0.0074 * std::sin(m - mp);
  c += 0.0004 * std::sin(2 * f + m) - 0.0004 * std::sin(2 * f - m) - 0.0006 * std::sin(2 * f + mp);
  c += 0.0010 * std::sin(2 * f - mp) + 0.0005 * std::sin(2 * mp + m);
  const double delta = -0.000278 + 0.000265 * t + 0.000262 * t2;  // valid from the year 1000 on
  return floorToLong(mean + c - delta + 0.5 + kTimeZone / 24.0);
}

// Which of twelve 30-degree sectors the sun is in at local midnight.
int sunSector(const long day) {
  const double t = (static_cast<double>(day) - 2451545.5 - kTimeZone / 24.0) / 36525.0;
  const double t2 = t * t;
  const double m = (357.52910 + 35999.05030 * t - 0.0001559 * t2 - 0.00000048 * t * t2) * kRad;
  const double l0 = 280.46645 + 36000.76983 * t + 0.0003032 * t2;
  const double dl = (1.914600 - 0.004817 * t - 0.000014 * t2) * std::sin(m) +
                    (0.019993 - 0.000101 * t) * std::sin(2 * m) + 0.000290 * std::sin(3 * m);
  double l = (l0 + dl) * kRad;
  l -= 2 * kPi * std::floor(l / (2 * kPi));
  return static_cast<int>(l / kPi * 6);
}

// First day of the lunar month that holds the winter solstice of year y.
long month11Start(const int y) {
  const long k = floorToLong((julianDay(31, 12, y) - 2415021) / kMonth);
  const long start = newMoonDay(k);
  return sunSector(start) >= 9 ? newMoonDay(k - 1) : start;
}

int leapMonthOffset(const long a11) {
  const long k = floorToLong((a11 - 2415021.076998695) / kMonth + 0.5);
  int i = 1;
  int arc = sunSector(newMoonDay(k + i));
  int last;
  do {
    last = arc;
    ++i;
    arc = sunSector(newMoonDay(k + i));
  } while (arc != last && i < 14);
  return i - 1;
}
}  // namespace

Date fromSolar(const int day, const int month, const int year) {
  const long number = julianDay(day, month, year);
  const long k = floorToLong((number - 2415021.076998695) / kMonth);
  long start = newMoonDay(k + 1);
  if (start > number) start = newMoonDay(k);

  long a11 = month11Start(year);
  long b11 = a11;
  Date out;
  if (a11 >= start) {
    out.year = year;
    a11 = month11Start(year - 1);
  } else {
    out.year = year + 1;
    b11 = month11Start(year + 1);
  }
  out.day = static_cast<uint8_t>(number - start + 1);
  const int diff = static_cast<int>((start - a11) / 29);
  int lunarMonth = diff + 11;
  if (b11 - a11 > 365) {
    const int leapOffset = leapMonthOffset(a11);
    if (diff >= leapOffset) {
      lunarMonth = diff + 10;
      out.leap = diff == leapOffset;
    }
  }
  if (lunarMonth > 12) lunarMonth -= 12;
  if (lunarMonth >= 11 && diff < 4) --out.year;
  out.month = static_cast<uint8_t>(lunarMonth);
  return out;
}

const char* yearStem(const int lunarYear) {
  static constexpr const char* kStems[] = {"Giáp", "Ất", "Bính", "Đinh", "Mậu", "Kỷ", "Canh", "Tân", "Nhâm", "Quý"};
  return kStems[(lunarYear + 6) % 10];
}

const char* yearBranch(const int lunarYear) {
  static constexpr const char* kBranches[] = {"Tý",  "Sửu", "Dần",  "Mão", "Thìn", "Tỵ",
                                              "Ngọ", "Mùi", "Thân", "Dậu", "Tuất", "Hợi"};
  return kBranches[(lunarYear + 8) % 12];
}

}  // namespace lunar
