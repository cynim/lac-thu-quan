#include "HalClock.h"

#include <DateFormatting.h>
#include <Logging.h>
#include <TrustedTime.h>
#include <WiFi.h>
#include <strings.h>
#include <time.h>

#include <cassert>
#include <cstdio>
#include <cstring>

HalClock halClock;  // Singleton instance

namespace {
constexpr uint16_t kBaseYear = 2000;

bool isLeapYear(const uint16_t year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }

uint8_t daysInMonth(const uint16_t year, const uint8_t month) {
  static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12) return 0;
  if (month == 2 && isLeapYear(year)) return 29;
  return days[month - 1];
}

bool isValidDate(const uint16_t year, const uint8_t month, const uint8_t day) {
  if (year < kBaseYear || year > 2099) return false;
  const uint8_t monthDays = daysInMonth(year, month);
  return monthDays > 0 && day >= 1 && day <= monthDays;
}

void adjustDateByDays(uint16_t& year, uint8_t& month, uint8_t& day, const int dayDelta) {
  if (dayDelta > 0) {
    const uint8_t monthDays = daysInMonth(year, month);
    if (day < monthDays) {
      day++;
    } else {
      day = 1;
      if (month < 12) {
        month++;
      } else {
        month = 1;
        year++;
      }
    }
  } else if (dayDelta < 0) {
    if (day > 1) {
      day--;
    } else {
      if (month > 1) {
        month--;
      } else {
        month = 12;
        year--;
      }
      day = daysInMonth(year, month);
    }
  }
}
// The Date header of a plain HTTP answer. Some networks drop NTP (UDP 123) or
// answer it late; one that serves web pages always gets here.
bool readHttpTime(const char* host, int64_t& epoch) {
  WiFiClient client;
  client.setTimeout(3000);
  if (!client.connect(host, 80, 3000)) return false;
  client.printf("HEAD / HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", host);
  const unsigned long started = millis();
  char line[96];
  bool found = false;
  while (!found && millis() - started < 4000) {
    const size_t length = client.readBytesUntil('\n', line, sizeof(line) - 1);
    if (length <= 1) break;  // the blank line after the headers, or no answer
    line[length] = '\0';
    if (strncasecmp(line, "Date:", 5) != 0) continue;
    // Date: Mon, 28 Dec 2026 11:20:05 GMT
    static constexpr char kMonths[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char month[4] = {};
    unsigned day = 0, year = 0, hour = 0, minute = 0, second = 0;
    if (sscanf(line + 5, " %*3s, %2u %3s %4u %2u:%2u:%2u", &day, month, &year, &hour, &minute, &second) != 6) break;
    const char* at = strstr(kMonths, month);
    if (strlen(month) != 3 || !at || (at - kMonths) % 3 != 0) break;
    const unsigned monthNumber = static_cast<unsigned>(at - kMonths) / 3 + 1;
    if (!isValidDate(year, monthNumber, day) || hour > 23 || minute > 59 || second > 59) break;
    const int y = static_cast<int>(year) - (monthNumber <= 2);
    const unsigned yearOfEra = static_cast<unsigned>(y % 400);
    const unsigned dayOfYear = (153 * (monthNumber + (monthNumber > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const int64_t days =
        (y / 400) * 146097LL + yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear - 719468;
    epoch = days * 86400 + hour * 3600 + minute * 60 + second;
    found = true;
  }
  client.stop();
  return found;
}
}  // namespace

void HalClock::begin() {
  // The first clock read allocates ESP-IDF's time locks for good. Do it before
  // the heap fills up, not in the middle of opening a book (CrossPoint #4954).
  (void)time(nullptr);
  _available = _sdkRtc.begin();
  LOG_INF("CLK", _available ? "SDK RTC found" : "RTC not found");
}

bool HalClock::getTime(uint8_t& hour, uint8_t& minute) const {
  if (!_available) return false;

  const unsigned long now = millis();
  if (_lastPollMs != 0 && (now - _lastPollMs) < CLOCK_POLL_MS) {
    hour = _cachedHour;
    minute = _cachedMinute;
    return true;
  }

  Rtc::DateTime dt;
  if (!_sdkRtc.now(dt)) {
    if (!_hasCachedTime) return false;
    _lastPollMs = now;
    hour = _cachedHour;
    minute = _cachedMinute;
    return true;
  }

  _cachedHour = dt.hour;
  _cachedMinute = dt.minute;
  _cachedYear = dt.year;
  _cachedMonth = dt.month;
  _cachedDay = dt.day;
  _lastPollMs = now;
  _hasCachedTime = true;
  _hasCachedDate = isValidDate(_cachedYear, _cachedMonth, _cachedDay);

  hour = _cachedHour;
  minute = _cachedMinute;
  return true;
}

bool HalClock::formatTime(char* buf, size_t bufSize, uint8_t utcOffsetQuarterHoursBiased, bool use12Hour) const {
  if (bufSize < (use12Hour ? 9u : 6u)) return false;
  uint8_t h, m;
  if (!getTime(h, m)) return false;

  // Apply UTC offset: convert biased value to signed quarter-hours.
  // Clamp against corrupted persisted values so display time can't drift outside [-12:00, +14:00].
  if (utcOffsetQuarterHoursBiased > 104) utcOffsetQuarterHoursBiased = 104;
  int offsetQuarterHours = static_cast<int>(utcOffsetQuarterHoursBiased) - 48;
  int totalMinutes = static_cast<int>(h) * 60 + static_cast<int>(m) + offsetQuarterHours * 15;

  totalMinutes = ((totalMinutes % 1440) + 1440) % 1440;

  const int hour24 = totalMinutes / 60;
  const int min = totalMinutes % 60;
  if (use12Hour) {
    const bool pm = hour24 >= 12;
    int hour12 = hour24 % 12;
    if (hour12 == 0) hour12 = 12;
    snprintf(buf, bufSize, "%d:%02d %s", hour12, min, pm ? "PM" : "AM");
  } else {
    snprintf(buf, bufSize, "%02d:%02d", hour24, min);
  }
  return true;
}

bool HalClock::getDate(uint16_t& year, uint8_t& month, uint8_t& day, uint8_t& hour, uint8_t& minute) const {
  if (!_available) return false;

  const unsigned long now = millis();
  if (_lastPollMs != 0 && (now - _lastPollMs) < CLOCK_POLL_MS && _hasCachedDate) {
    year = _cachedYear;
    month = _cachedMonth;
    day = _cachedDay;
    hour = _cachedHour;
    minute = _cachedMinute;
    return true;
  }

  Rtc::DateTime dt;
  if (!_sdkRtc.now(dt)) {
    if (!_hasCachedDate) return false;
    _lastPollMs = now;
    year = _cachedYear;
    month = _cachedMonth;
    day = _cachedDay;
    hour = _cachedHour;
    minute = _cachedMinute;
    return true;
  }

  _cachedYear = dt.year;
  _cachedMonth = dt.month;
  _cachedDay = dt.day;
  _cachedHour = dt.hour;
  _cachedMinute = dt.minute;
  _lastPollMs = now;
  _hasCachedTime = true;
  _hasCachedDate = isValidDate(_cachedYear, _cachedMonth, _cachedDay);
  if (!_hasCachedDate) return false;

  year = _cachedYear;
  month = _cachedMonth;
  day = _cachedDay;
  hour = _cachedHour;
  minute = _cachedMinute;
  return true;
}

bool HalClock::formatDate(char* buf, size_t bufSize, uint8_t utcOffsetQuarterHoursBiased, const DateFormat dateFormat,
                          const char numericSeparator) const {
  if (bufSize < 13u) return false;

  uint16_t year;
  uint8_t month, day, hour, minute;
  if (!getDate(year, month, day, hour, minute)) return false;

  if (utcOffsetQuarterHoursBiased > 104) utcOffsetQuarterHoursBiased = 104;
  const int offsetQuarterHours = static_cast<int>(utcOffsetQuarterHoursBiased) - 48;
  const int localMinutes = static_cast<int>(hour) * 60 + static_cast<int>(minute) + offsetQuarterHours * 15;
  const int dayDelta = localMinutes < 0 ? -1 : (localMinutes >= 1440 ? 1 : 0);
  adjustDateByDays(year, month, day, dayDelta);
  if (!isValidDate(year, month, day)) return false;

  return formatDateParts(buf, bufSize, year, month, day, dateFormat, numericSeparator);
}

bool HalClock::writeDateTimeToRTC(uint16_t year, uint8_t month, uint8_t day, uint8_t weekday, uint8_t hour,
                                  uint8_t minute, uint8_t second) {
  assert(hour < 24);
  assert(minute < 60);
  assert(second < 60);
  assert(isValidDate(year, month, day));
  assert(weekday >= 1 && weekday <= 7);

  Rtc::DateTime dt;
  dt.year = year;
  dt.month = month;
  dt.day = day;
  dt.weekday = weekday;
  dt.hour = hour;
  dt.minute = minute;
  dt.second = second;
  if (!_sdkRtc.set(dt)) {
    LOG_ERR("CLK", "Failed to write date/time to SDK RTC");
    return false;
  }

  _lastPollMs = 0;
  _cachedHour = hour;
  _cachedMinute = minute;
  _cachedYear = year;
  _cachedMonth = month;
  _cachedDay = day;
  _hasCachedTime = true;
  _hasCachedDate = true;
  return true;
}

bool HalClock::syncFromNTP() {
  _rtcWriteFailed = false;
  if (!_available) return false;

  if (!syncSystemTimeFromNTP()) return false;

  time_t now = time(nullptr);
  struct tm timeinfo;
  gmtime_r(&now, &timeinfo);

  const uint16_t year = static_cast<uint16_t>(timeinfo.tm_year + 1900);
  const uint8_t month = static_cast<uint8_t>(timeinfo.tm_mon + 1);
  const uint8_t day = static_cast<uint8_t>(timeinfo.tm_mday);
  const uint8_t weekday = static_cast<uint8_t>(timeinfo.tm_wday + 1);
  bool written = writeDateTimeToRTC(year, month, day, weekday, timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
#if FREEINK_DEVICE_METALIO_EINK4_PLUS
  // Retries: on the Metalio Plus the shared I2C bus has NACKed this write
  // while WiFi was busy.
  for (int attempt = 0; !written && attempt < 5; ++attempt) {
    delay(40);
    now = time(nullptr);
    gmtime_r(&now, &timeinfo);
    written = writeDateTimeToRTC(year, month, day, weekday, timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
  }
#endif
  if (!written) {
    _rtcWriteFailed = true;
    return false;
  }

  LOG_INF("CLK", "RTC set to %04d-%02d-%02d %02d:%02d:%02d UTC", year, month, day, timeinfo.tm_hour, timeinfo.tm_min,
          timeinfo.tm_sec);
  return true;
}

bool HalClock::syncSystemTimeFromNTP() {
  if (WiFi.status() != WL_CONNECTED) {
    LOG_ERR("CLK", "WiFi not connected, cannot sync NTP");
    return false;
  }

  LOG_INF("CLK", "Starting NTP sync...");
  if (trustedtime::syncNow(5000)) return true;
  for (const char* host : {"www.google.com", "www.cloudflare.com"}) {
    int64_t epoch = 0;
    if (readHttpTime(host, epoch) && trustedtime::setFromNetwork(epoch)) {
      LOG_INF("CLK", "NTP did not answer; time taken from %s", host);
      return true;
    }
  }
  LOG_ERR("CLK", "No time from NTP or HTTP");
  return false;
}

bool HalClock::getReadingDateTime(uint16_t& year, uint8_t& month, uint8_t& day, uint8_t& hour, uint8_t& minute,
                                  uint8_t& second) const {
  if (_available) {
    Rtc::DateTime dt;
    if (!_sdkRtc.now(dt)) return false;
    year = dt.year;
    month = dt.month;
    day = dt.day;
    hour = dt.hour;
    minute = dt.minute;
    second = dt.second;
  } else {
    const time_t now = time(nullptr);
    if (now < 946684800) return false;
    struct tm utc;
    if (!gmtime_r(&now, &utc)) return false;
    year = utc.tm_year + 1900;
    month = utc.tm_mon + 1;
    day = utc.tm_mday;
    hour = utc.tm_hour;
    minute = utc.tm_min;
    second = utc.tm_sec;
  }
  return isValidDate(year, month, day) && hour < 24 && minute < 60 && second < 60;
}
